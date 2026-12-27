#pragma once
// Private, local KFRCascade5 KCL cache (geometry_export.py); geometry only.
// KCollisionServer::checkArrow / checkPointByArrow, OdysseyDecomp PR #1404,
// are RE references (not a bit-for-bit claim). All positions and lengths are
// world units. No draw mesh, emulator, network or trace is used.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <numeric>
#include <optional>
#include <stdexcept>
#include <utility>
#include <vector>
#ifdef SMO_OPENCL
#include "../../../../tools/collision_grid.hpp"
#endif

namespace kfrgeo {
struct Vec3 { double x=0,y=0,z=0; };
inline Vec3 operator+(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec3 operator-(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec3 operator-(Vec3 a){return {-a.x,-a.y,-a.z};}
inline Vec3 operator*(Vec3 a,double b){return {a.x*b,a.y*b,a.z*b};}
inline Vec3 operator*(double b,Vec3 a){return a*b;}
inline Vec3 operator/(Vec3 a,double b){return a*(1.0/b);}
inline double dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double length(Vec3 a){return std::sqrt(dot(a,a));}
inline bool finite(Vec3 a){return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z);}
inline double coord(Vec3 a,int i){return i==0?a.x:i==1?a.y:a.z;}
struct Hit { Vec3 point, normal; double distance; uint32_t face,object,material; float arrow_fraction; };
struct Triangle { Vec3 a,b,c,normal; uint32_t face=0,object=0,material=0; };

namespace detail {
struct Box {
    Vec3 lo{INFINITY,INFINITY,INFINITY},hi{-INFINITY,-INFINITY,-INFINITY};
    void include(Vec3 p){
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    void include(const Box& b){include(b.lo);include(b.hi);}
    bool hits(Vec3 origin,Vec3 delta,double max_t) const{
        double entry=0,exit=max_t;
        for (int axis=0;axis<3;++axis){
            const double o=coord(origin,axis), d=coord(delta,axis), l=coord(lo,axis),h=coord(hi,axis);
            if (!d){if(o<l||o>h)return false;continue;}
            auto a=(l-o)/d,b=(h-o)/d;if(a>b)std::swap(a,b);
            entry=std::max(entry,a);exit=std::min(exit,b);
            if(entry>exit)return false;
        }
        return true;
    }
    bool near(Vec3 p,double r)const{
        const double a=p.x-std::clamp(p.x,lo.x,hi.x), b=p.y-std::clamp(p.y,lo.y,hi.y), c=p.z-std::clamp(p.z,lo.z,hi.z);
        return a*a+b*b+c*c<=r*r;
    }
};
struct F3 { float x,y,z; };
inline F3 f3(Vec3 v){return {float(v.x),float(v.y),float(v.z)};}
inline Vec3 v3(F3 v){return {v.x,v.y,v.z};}
inline float fdot(F3 a,F3 b){return a.x*b.x+(a.y*b.y+a.z*b.z);}
inline F3 sub(F3 a,F3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
struct Transform{
    F3 offset; float r[9]; // row-major 3x3 orthogonal rotation matrix (local -> world)
    static Transform from_yaw(F3 off, float c, float s){
        return {off, {c,0.f,s, 0.f,1.f,0.f, -s,0.f,c}};
    }
    F3 local_dir(F3 d)const{
        return {r[0]*d.x+r[3]*d.y+r[6]*d.z, r[1]*d.x+r[4]*d.y+r[7]*d.z, r[2]*d.x+r[5]*d.y+r[8]*d.z};
    }
    F3 local_pos(F3 p)const{return local_dir(sub(p,offset));}
    Vec3 world_dir(Vec3 d)const{
        return {r[0]*d.x+r[1]*d.y+r[2]*d.z, r[3]*d.x+r[4]*d.y+r[5]*d.z, r[6]*d.x+r[7]*d.y+r[8]*d.z};
    }
    Vec3 world_pos(Vec3 p)const{return world_dir(p)+v3(offset);}
};
struct Prism{
    F3 base,n,e1,e2,e3;float len;uint32_t face,mat,obj;
};
struct Node{Box box;uint32_t first,last,left=0,right=0;};
inline uint32_t u32(std::istream& in){
    uint8_t b[4];if(!in.read(reinterpret_cast<char*>(b),4))throw std::runtime_error("truncated KFRKCL1 cache");
    return uint32_t(b[0])|uint32_t(b[1])<<8|uint32_t(b[2])<<16|uint32_t(b[3])<<24;
}
inline float f32(std::istream& in){
    static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559,"IEEE binary32 required");
    uint32_t v=u32(in);float f;std::memcpy(&f,&v,4);
    if(!std::isfinite(f)) throw std::runtime_error("non-finite KFRKCL1 number");
    return f;
}
inline F3 read3(std::istream& in){return {f32(in),f32(in),f32(in)};}
} // namespace detail

// 球の判定は kcol.hpp（ゲームの移植）に置き換えたので、この区別はもう結果に効かない。呼び出し側の互換のため残す。
enum class MiniFloor { SteepOnly, AllInclines };
class Mesh {
    std::vector<detail::Transform> transforms_;
    std::vector<detail::Prism> prisms_;
    std::vector<Triangle> triangles_;
    std::vector<detail::Box> bounds_;
    std::vector<uint32_t> order_;
    std::vector<detail::Node> nodes_;
#ifdef SMO_OPENCL
    CollisionGrid grid_;
#endif
    static Vec3 plane_pair(Vec3 n,Vec3 a,double ar,Vec3 b,double br){
        const double det=dot(n,cross(a,b));
        if(std::abs(det)<1e-12)throw std::runtime_error("degenerate KCL prism");
        return (ar*cross(b,n)+br*cross(n,a))/det;
    }
    void add(detail::Prism p){
        const auto& x=transforms_.at(p.obj);
        auto n=detail::v3(p.n),a=detail::v3(p.e1),b=detail::v3(p.e2),c=detail::v3(p.e3),v=detail::v3(p.base);
        if(!(p.len>0) || !(length(n)>0.99 && length(n)<1.01))throw std::runtime_error("invalid KCL plane");
        if(std::abs(dot(n,cross(b,c)))<1e-6||std::abs(dot(n,cross(a,c)))<1e-6)return; // Lost: 面積ゼロは読み飛ばす
        const Vec3 u=x.world_pos(v), v1=x.world_pos(v+plane_pair(n,b,0,c,p.len)), v2=x.world_pos(v+plane_pair(n,a,0,c,p.len));
        Triangle t{u,v1,v2,x.world_dir(n),p.face,p.obj,p.mat};
        if(length(cross(v1-u,v2-u))<1e-6)return;
        detail::Box box;box.include(u);box.include(v1);box.include(v2);
        // The KCL edge inequalities admit 0.01u beyond each side. A fixed
        // 0.01u box pad can lose corner hits on skinny triangles. Bound the
        // intersections of all three shifted edge planes explicitly.
        constexpr double eps=0.011;
        box.include(x.world_pos(v+plane_pair(n,a,eps,b,eps)));
        box.include(x.world_pos(v+plane_pair(n,b,eps,c,p.len+eps)));
        box.include(x.world_pos(v+plane_pair(n,a,eps,c,p.len+eps)));
        // Conservative for f32 world->object transforms on this fixed course.
        box.lo=box.lo-Vec3{.02,.02,.02};box.hi=box.hi+Vec3{.02,.02,.02};
        if(!finite(box.lo)||!finite(box.hi))throw std::runtime_error("non-finite KCL bounds");
        prisms_.push_back(p);triangles_.push_back(t);bounds_.push_back(box);
    }
    uint32_t build(uint32_t b,uint32_t e){
        detail::Box box;detail::Box centers;
        for(auto i=b;i<e;++i){const auto& a=bounds_[order_[i]];box.include(a);centers.include((a.lo+a.hi)*.5);}
        auto ni=static_cast<uint32_t>(nodes_.size());
        nodes_.push_back({box,b,e,0,0});
        if(e-b<=8)return ni;
        auto ext=centers.hi-centers.lo;int axis=ext.x>=ext.y&&ext.x>=ext.z?0:ext.y>=ext.z?1:2;
        auto mid=b+(e-b)/2;
        std::nth_element(order_.begin()+b,order_.begin()+mid,order_.begin()+e,[&](auto i,auto j){
            const auto& ai=bounds_[i];const auto& aj=bounds_[j];
            double vi=coord(ai.lo,axis)+coord(ai.hi,axis),vj=coord(aj.lo,axis)+coord(aj.hi,axis);
            return vi!=vj?vi<vj:i<j;});
        auto left=build(b,mid);auto right=build(mid,e);
        nodes_[ni].left=left;nodes_[ni].right=right;return ni;
    }
    template<class Accept,class Visit> void walk(uint32_t i,Accept& accept,Visit& visit)const{
        const auto& n=nodes_[i];if(!accept(n.box))return;
        if(n.left){walk(n.left,accept,visit);walk(n.right,accept,visit);return;}
        for(auto j=n.first;j<n.last;++j){auto pi=order_[j];if(accept(bounds_[pi]))visit(pi);}
    }
    // Direction here is the complete segment, not a unit vector. Calculating
    // from reconstructed world vertices in double can change a bucket at the
    // 20u arrow-depth threshold. Use source-local prism fields in binary32.
    bool arrow_rate(uint32_t idx,detail::F3 start,detail::F3 direction,float& rate)const{
        auto& p=prisms_[idx];auto& t=transforms_[p.obj];auto off=detail::sub(t.local_pos(start),p.base);
        auto d=t.local_dir(direction);
        float pos=detail::fdot(p.n,off),dir=detail::fdot(p.n,d);
        if(pos<=0.f||pos+dir>0.f||dir>=0.f)return false;
        rate=pos/(-dir);
        detail::F3 h{off.x+rate*d.x,off.y+rate*d.y,off.z+rate*d.z};
        return detail::fdot(h,p.e1)<=.01f&&detail::fdot(h,p.e2)<=.01f&&detail::fdot(h,p.e3)<=p.len+.01f;
    }
    static bool before(const Hit& a,const Hit& b){
        if(a.arrow_fraction!=b.arrow_fraction)return a.arrow_fraction<b.arrow_fraction;
        return (a.object!=b.object)?a.object<b.object:a.face<b.face;
    }
public:
    Mesh()=default;
    static Mesh load(const std::filesystem::path& path, MiniFloor={}){
        std::ifstream in(path,std::ios::binary);char magic[8];
        if(!in.read(magic,8))throw std::runtime_error("not a KFRKCL cache");
        int ver = std::memcmp(magic,"KFRKCL1",8)==0 ? 1 : (std::memcmp(magic,"KFRKCL2",8)==0 ? 2 : 0);
        if(!ver)throw std::runtime_error("not a KFRKCL1/2 mesh; run geometry_export.py");
        Mesh m;
        uint32_t objects=detail::u32(in);if(!objects||objects>65536)throw std::runtime_error("bad KFRKCL object count");
        for(uint32_t oi=0;oi<objects;++oi){
            auto id=detail::u32(in),num=detail::u32(in);
            if(id!=oi||!num||num>2000000||m.prisms_.size()+num>2000000)throw std::runtime_error("bad KFRKCL object");
            detail::Transform t;
            if(ver==1){
                auto off=detail::read3(in);float c=detail::f32(in),s=detail::f32(in);
                if(std::abs(c*c+s*s-1)>1e-5)throw std::runtime_error("bad KFRKCL1 transform");
                t=detail::Transform::from_yaw(off,c,s);
            }else{
                t.offset=detail::read3(in);
                for(int k=0;k<9;++k)t.r[k]=detail::f32(in);
            }
            m.transforms_.push_back(t);
            for(uint32_t i=0;i<num;++i){detail::Prism p{detail::read3(in),detail::read3(in),detail::read3(in),detail::read3(in),detail::read3(in),detail::f32(in),detail::u32(in),detail::u32(in),id};m.add(p);}
        }
        if(in.peek()!=std::char_traits<char>::eof())throw std::runtime_error("trailing KFRKCL data");
        m.order_.resize(m.prisms_.size());std::iota(m.order_.begin(),m.order_.end(),0u);
        m.build(0,static_cast<uint32_t>(m.order_.size()));
#ifdef SMO_OPENCL
        m.grid_.build(m.nodes_, {0,-4,32}, 186);
#endif
        return m;
    }
    std::size_t size()const{return triangles_.size();}
    std::size_t objects()const{return transforms_.size();}
    const std::vector<Triangle>& triangles()const{return triangles_;}
    std::optional<Hit> arrow(Vec3 origin,Vec3 delta)const{
        if(!finite(origin)||!finite(delta)||nodes_.empty())return {};
        const auto fo=detail::f3(origin),fd=detail::f3(delta);
        auto o=detail::v3(fo),d=detail::v3(fd);double len=length(d);
        if(!(len>0))return {};
        std::optional<Hit> best;
        auto accept=[&](const detail::Box& b){return b.hits(o,d,best?std::min(1.0,static_cast<double>(best->arrow_fraction)+1e-5):1.0);};
        auto visit=[&](auto i){float f;if(!arrow_rate(i,fo,fd,f))return;const auto& t=triangles_[i];
            Hit hit{o+d*f,t.normal,len*f,t.face,t.object,t.material,f};
            if(!best||before(hit,*best))best=hit;};
        walk(0,accept,visit);return best;
    }
    std::optional<Hit> ray(Vec3 origin,Vec3 direction,double max_distance)const{
        double len=length(direction);if(!(len>0)||!std::isfinite(len)||!(max_distance>0)||!std::isfinite(max_distance))return {};
        return arrow(origin,direction*(max_distance/len));
    }
    std::optional<Hit> vertical(double x,double z,double y_top,double y_bottom)const{
        if(!(y_top>y_bottom))return {};
        return arrow({x,y_top,z},{0,y_bottom-y_top,0});
    }
    // 箱 [lo,hi] に重なる prism を全部集める（kcol.hpp の判定用）。
    void collect(Vec3 lo,Vec3 hi,std::vector<uint32_t>& out)const{
        out.clear();if(nodes_.empty())return;
        auto accept=[&](const detail::Box& b){return b.lo.x<=hi.x&&b.hi.x>=lo.x&&b.lo.y<=hi.y&&b.hi.y>=lo.y&&b.lo.z<=hi.z&&b.hi.z>=lo.z;};
        auto visit=[&](auto i){out.push_back(i);};
#ifdef SMO_OPENCL
        const Vec3 mid = (lo+hi)*.5;
        auto inside = [](double a, double b, double c){return a<=b && c-a<=186 && b-c<=186;};
        if (inside(lo.x,hi.x,mid.x) && inside(lo.y,hi.y,mid.y) && inside(lo.z,hi.z,mid.z)
            && grid_.query(mid, [&](auto i){walk(i,accept,visit);})) return;
#endif
        walk(0,accept,visit);
    }
    const detail::Prism& prism(uint32_t i)const{return prisms_[i];}
    const detail::Transform& transform(uint32_t i)const{return transforms_[prisms_[i].obj];}
    const detail::Box& bounds(uint32_t i)const{return bounds_[i];}
    const Triangle& triangle(uint32_t i)const{return triangles_[i];}
};
} // namespace kfrgeo

