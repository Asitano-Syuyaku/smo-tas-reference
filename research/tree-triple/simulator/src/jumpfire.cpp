#include "jumpfire.hpp"
#include "kcol.hpp"
#include "gmath.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <vector>

namespace kfrjump {
namespace {
constexpr double pi=3.14159265358979323846;
inline double dp(Vec a,Vec b) {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline double mag(Vec v){return std::sqrt(dp(v,v));}
inline Vec qf(Vec v){return {float(v.x),float(v.y),float(v.z)};}
inline Vec mul(Vec a,double s){return {a.x*s,a.y*s,a.z*s};}
inline Vec add(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec prod(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec norm(Vec v){double d=mag(v); return d>1e-12?mul(v,1/d):Vec{};}
Orientation normalQ(Orientation a){double inv=1/std::sqrt(a.w*a.w+a.x*a.x+a.y*a.y+a.z*a.z);return {a.w*inv,a.x*inv,a.y*inv,a.z*inv};}
Orientation qinterp(Orientation a,Orientation b,double t){
    double d=a.w*b.w+a.x*b.x+a.y*b.y+a.z*b.z;
    if(d<0){d=-d; b={-b.w,-b.x,-b.y,-b.z};}
    double x=1-t,y=t;
    if(d<0.9995){double theta=std::acos(std::clamp(d,0.0,1.0)), denom=std::sin(theta);
        x=std::sin(x*theta)/denom;y=std::sin(y*theta)/denom;}
    return normalQ({x*a.w+y*b.w,x*a.x+y*b.x,x*a.y+y*b.y,x*a.z+y*b.z});
}
Vec rotate(Orientation q,Vec v){
    Vec a{q.x,q.y,q.z}, u=mul(prod(a,v),2.);
    return qf(add(v,add(mul(u,q.w),prod(a,u))));
}
namespace kc=kfrgeo::kc;
using F=kc::V;
// PlayerCollider（1.0.0 0x4300E0〜0x433D98）の移植。静止した部品だけなので、
// 動く部品（movingReaction・movePower）と Press（押しつぶし）の分岐は省く。
// 重力は (0,-1,0) 固定。分類角 70°（PlayerCollider ctor の既定値）。
constexpr float kCosFloor=.34202015f, kArrowMargin=20.f, kGroundSupport=25.f; // 25: keeper +0x58
constexpr float kSupportRadius=14.5f, kRadius=55.f;
enum : unsigned { SphereFloorFace=1,SphereWallFace=2,SphereCeilFace=4,ArrowFloor=0x40,
                  PushXp=0x80,PushXm=0x100,PushYp=0x200,PushYm=0x400,PushZp=0x800,PushZm=0x1000 };
inline F f3(Vec v){return {float(v.x),float(v.y),float(v.z)};}
inline float len(F v){return std::sqrt(kc::sq(v));}
inline bool nearZero(F v,float tol){return kc::sq(v)<tol*tol;}
inline bool nearZero(float v,float tol){return std::fabs(v)<tol;}
inline F normalizeF(F v){return gm::normalize(v);}
inline F normOrZero(F v){return nearZero(v,.001f)?F{}:normalizeF(v);}
inline F horizontal(F v){return {v.x,0.f,v.z};}           // al::verticalizeVec(重力)
inline F verticalize(F v,F n){return kc::sb(v,kc::sc(n,kc::dt(v,n)));}
inline bool isFloor(F n){return n.y>0.f&&n.y>=kCosFloor;}
inline bool isWall(F n){return std::fabs(n.y)<kCosFloor;}
bool nearDirection(F a,F b){ // al::isNearDirection(…, 0.01)
    if(kc::dt(a,b)<0.f)return false;
    const F c=kc::cr(a,b);
    return !(std::fabs(c.x)>.01f)&&!(std::fabs(c.y)>.01f)&&!(std::fabs(c.z)>.01f);
}
struct Mtx{
    gm::M r;F t;
    Mtx(gm::Q q,F p):r(gm::toMtx(q)),t(p){}
    F dir(F v)const{const auto& m=r.m;return {v.x*m[0][0]+v.y*m[0][1]+v.z*m[0][2],v.x*m[1][0]+v.y*m[1][1]+v.z*m[1][2],v.x*m[2][0]+v.y*m[2][1]+v.z*m[2][2]};}
    F pos(F v)const{const F d=dir(v);return {t.x+d.x,t.y+d.y,t.z+d.z};}
};
struct ArrowHit{int leg;F normal,pos;float depth;std::uint32_t prism;};
struct SphereHit{bool body;F normal,pos,center;float depth;int loc;std::uint32_t prism;};
// 形の組の境界球の半径（CollisionShapeKeeper::updateShape の計算結果。[実行log 1.3.0] でも同じ値）
inline float shapeSize(Form f){return f==Form::Mini?82.9120483f:107.837227f;}
// 1回の collide の間だけ持つ状態。this+0x70（地面）、+0x108（印）、+0x168〜（矢印の枠）、+0x198/+0x1a4。
struct Collider{
    const kfrgeo::Mesh& mesh;Form form;Diagnostics& diag;
    std::vector<std::uint32_t> cand;Vec lo{},hi{};bool have=false;
    std::vector<ArrowHit> arrows,supports;std::vector<SphereHit> spheres;
    unsigned flags=0;bool lateral=false;
    float slotDepth[3]={-1e5f,-1e5f,-1e5f};F slotNormal[3]{},slotPos[3]{};
    float groundDepth=-1e5f;F groundFace{},groundHit{};std::uint32_t groundPrism=0;
    F avgPos{},avgNormal{};
    F arrowDir{};
    Collider(const kfrgeo::Mesh& m,Form f,Diagnostics& d):mesh(m),form(f),diag(d){}

    // al::Triangle::fillData: 行列で回してから正規化した面法線
    static F faceNormal(const kfrgeo::detail::Transform& t,const kfrgeo::detail::Prism& p){return normalizeF(f3(t.world_dir(v3(p.n))));}
    static F world(const kfrgeo::detail::Transform& t,F v){return f3(t.world_pos(v3(v)));}
    // CollisionMultiShape::check。通常の当たり（余裕以上の矢印・球）があれば true。
    bool check(F pos,gm::Q pose,float scale){
        ++diag.samples;
        arrows.clear();supports.clear();spheres.clear();
        const Vec p=v3(pos);
        // 形は原点から半径 165 以内（Mini は 115 以内）。候補の prism は箱でまとめて集めておき、箱を出たときだけ集め直す。
        const double need=form==Form::Mini?115.:165.;
        if(!have||p.x-need<lo.x||p.y-need<lo.y||p.z-need<lo.z||p.x+need>hi.x||p.y+need>hi.y||p.z+need>hi.z){
            const Vec e{need+20.,need+20.,need+20.};lo=sub(p,e);hi=add(p,e);have=true;mesh.collect(lo,hi,cand);
        }
        const Mtx m(pose,pos);
        // LegFront, LegLeft, LegRight（PlayerColliderHakoniwa::init の 0x43657c）
        static constexpr F legs[3]={{0,40,30},{25.980762f,40,-15},{-25.980762f,40,-15}};
        F start[3];for(int i=0;i<3;++i)start[i]=m.pos(kc::sc(legs[i],scale));
        arrowDir=m.dir({0,-60.f*scale,0});const float radius=kRadius*scale;supportRadius=kSupportRadius*scale;
        const float arrowLen=len(arrowDir);
        const int nsphere=form==Form::Mini?1:2;
        F center[2]={m.pos({0,(form==Form::Mini?55.f:65.f)*scale,0}),m.pos({0,105.f*scale,0})};
        for(auto i:cand){
            const auto& pr=mesh.prism(i);const auto& tr=mesh.transform(i);const auto& bb=mesh.bounds(i);
            for(int k=0;k<3;++k){
                const F a=start[k];const float bx=a.x+arrowDir.x,by=a.y+arrowDir.y,bz=a.z+arrowDir.z;
                if(std::max(a.x,bx)<bb.lo.x||std::min(a.x,bx)>bb.hi.x||std::max(a.z,bz)<bb.lo.z||std::min(a.z,bz)>bb.hi.z||
                   std::max(a.y,by)<bb.lo.y||std::min(a.y,by)>bb.hi.y)continue;
                const F la=tr.local_pos(a),ld=tr.local_dir(arrowDir);float rate;
                if(!kc::hitArrow(pr,la,ld,rate))continue;
                ArrowHit h{k,faceNormal(tr,pr),world(tr,kc::ad(la,kc::sc(ld,rate))),(1.f-rate)*arrowLen,i};
                // ゲームのコードには無い補正（元のモデルから残したもの）。Normal の姿勢は倍精度の近似で、深さに
                // 1e-3 弱の誤差が残る。接地中の足は押し戻しで深さがちょうど 20 になっているので、次のFの
                // 開始点で 20 をわずかに下回ったら 20 とみなす。Mini（転がり）は姿勢も単精度で合うので使わない。
                if(form==Form::Normal&&skin&&diag.samples==1&&h.depth>kArrowMargin-.001f&&isFloor(h.normal))
                    h.depth=std::max(h.depth,kArrowMargin);
                diag.max_arrow_depth=std::max(diag.max_arrow_depth,double(h.depth));
                if(h.depth<kArrowMargin){++diag.support_legs;supports.push_back(h);}
                else{++diag.regular_legs;arrows.push_back(h);}
            }
            for(int k=0;k<nsphere;++k){
                if(!bb.near(v3(center[k]),radius))continue;
                const F lc=tr.local_pos(center[k]);float depth;
                const int loc=kc::hitSphere(pr,lc,radius,depth);if(!loc)continue;
                ++diag.sphere_contacts;
                spheres.push_back({k==0,faceNormal(tr,pr),world(tr,kc::sphereHitPos(pr,lc,loc)),center[k],depth,loc,i});
            }
        }
        return !arrows.empty()||!spheres.empty();
    }
    void slot(const ArrowHit& h){ // 0x433D98
        if(!isFloor(h.normal)||!(slotDepth[h.leg]<h.depth))return;
        slotDepth[h.leg]=h.depth;slotNormal[h.leg]=h.normal;slotPos[h.leg]=h.pos;
    }
    void pushFlags(F v,F alt){ // 0x4338F0
        if(!nearZero(v,.001f)){
            const float l=len(v);
            v={nearZero(v.x/l,.05f)?0.f:v.x,nearZero(v.y/l,.05f)?0.f:v.y,nearZero(v.z/l,.05f)?0.f:v.z};
        }else{
            v=alt;
            v={nearZero(v.x,.05f)?0.f:v.x,nearZero(v.y,.05f)?0.f:v.y,nearZero(v.z,.05f)?0.f:v.z};
            v=normalizeF(v);
        }
        if(!nearZero(v.x,.001f))flags|=v.x>0.f?PushXp:PushXm;
        if(!nearZero(v.y,.001f))flags|=v.y>0.f?PushYp:PushYm;
        if(!nearZero(v.z,.001f))flags|=v.z>0.f?PushZp:PushZm;
    }
    static void merge(F v,F& mn,F& mx){
        mn={std::min(mn.x,v.x),std::min(mn.y,v.y),std::min(mn.z,v.z)};
        mx={std::max(mx.x,v.x),std::max(mx.y,v.y),std::max(mx.z,v.z)};
    }
    void ground(F n,F pos,float depth,std::uint32_t prism){
        if(groundDepth<depth){groundDepth=depth;groundFace=n;groundHit=pos;groundPrism=prism;}
    }
    // rs::calcExistCollisionBorder: 当たり位置のすぐ裏（±1）に逆向きの面があるか。
    bool existBorder(F pos,F n)const{
        const auto h=mesh.arrow(v3(kc::sb(pos,n)),v3(kc::sc(n,2.f)));
        if(!h)return false;
        const F a=f3(h->normal);if(kc::dt(a,n)>=0.f)return false;
        const F c=kc::cr(a,n);
        return !(std::fabs(c.x)>.01f)&&!(std::fabs(c.y)>.01f)&&!(std::fabs(c.z)>.01f);
    }
    void sphereVec(const SphereHit& h,F& mn,F& mx){ // calcResultVecSphere
        const F normalFix=kc::sc(h.normal,h.depth); // SphereHitInfo::calcFixVectorNormal
        F fix=normalFix,dir=h.normal;
        auto fixVector=[&]{                          // SphereHitInfo::calcFixVector
            if(h.loc==1)return;
            const F d=normOrZero(kc::sb(h.center,h.pos));
            fix=kc::sc(d,kc::dt(d,normalFix));dir=kc::sc(d,kc::dt(d,h.normal));
        };
        bool record=true;
        if(isFloor(h.normal)){
            bool support=false;
            if(h.body){ // setSupportGround された球だけ
                const F off=verticalize(kc::sb(h.pos,h.center),bodyUp);
                support=len(off)<supportRadius;
                if(!support&&(flags&ArrowFloor)){
                    const float g=kGroundSupport-(h.pos.y-avgPos.y);
                    support=g>=0.f||nearZero(g,.001f);
                }
            }
            if(!support){
                // 床の縁: 水平成分だけ押す。地面としては記録しない。
                if((flags&ArrowFloor)&&kc::dt(kc::sb(h.pos,avgPos),avgNormal)<2.5f)return;
                F d=kc::sb(h.center,h.pos);if(nearZero(d,.001f))return;
                d=normalizeF(d);
                fix=horizontal(kc::sc(d,kc::dt(fix,d)));
                if(nearZero(fix,.001f))return;
                dir=normalizeF(fix);record=false;lateral=true;
            }
        }else if(isWall(h.normal)){
            // 壁の縁チェックは NoFace（Normal・Mini の組）
            if(h.loc!=1&&existBorder(h.pos,h.normal))return;
            if(!(flags&SphereWallFace)){
                fixVector();
                if(h.loc!=1){fix=horizontal(fix);dir=normOrZero(fix);}
            }
            lateral=true;
        }else if(!(flags&SphereCeilFace))fixVector();
        merge(fix,mn,mx);
        pushFlags(fix,dir);
        if(record&&isFloor(h.normal))ground(h.normal,h.pos,h.depth,h.prism);
    }
    F bodyUp{0,1,0};float supportRadius=kSupportRadius;bool skin=false,resting=false;
    // calcResultVec。fix = 押し出し、raw = 上限を掛ける前の押し出し、carry = 前回の押し出しの持ち越し。
    void result(F& fix,F& raw,F carry){
        const unsigned old=flags;flags=0;
        for(const auto& h:arrows)if(isFloor(h.normal))flags|=ArrowFloor;
        for(const auto& h:spheres)if(h.loc==1)
            flags|=isFloor(h.normal)?SphereFloorFace:isWall(h.normal)?SphereWallFace:SphereCeilFace;
        // calcGroundArrowAverage
        for(const auto& h:arrows)slot(h);
        for(const auto& h:supports)slot(h);
        F n{},p{};int nn=0,np=0;
        for(int i=0;i<3;++i)if(slotDepth[i]>=0.f){
            if(slotDepth[i]>=kArrowMargin){++np;p=kc::ad(p,slotPos[i]);}
            bool dup=false;
            for(int j=0;j<i;++j)if(slotDepth[j]>=0.f)dup|=nearDirection(slotNormal[i],slotNormal[j]);
            if(!dup){++nn;n=kc::ad(n,slotNormal[i]);}
        }
        avgPos=np?kc::sc(p,1.f/float(np)):F{};
        avgNormal=nn?normalizeF(kc::sc(n,1.f/float(nn))):F{};
        F mn{},mx{};
        const F ad=normOrZero(arrowDir);
        // 形の並びは矢印3本、体、頭。結果は最大・最小なので部品内の prism の順には（同じ深さの地面以外）よらない。
        if(flags&ArrowFloor)for(const auto& h:arrows){
            if(!isFloor(h.normal))continue;
            const float d=std::max(0.f,h.depth-kArrowMargin);
            const float amount=ad.x*-d*avgNormal.x-ad.y*d*avgNormal.y-ad.z*d*avgNormal.z;
            const F v=kc::sc(avgNormal,amount);
            merge(v,mn,mx);pushFlags(v,avgNormal);
            ground(h.normal,h.pos,h.depth,h.prism);
        }
        for(const auto& h:spheres)sphereVec(h,mn,mx);
        if(groundDepth>=0.f){if(!np)avgPos=groundHit;if(!nn)avgNormal=groundFace;}
        raw=fix=kc::ad(mn,mx);
        // 掃引し直しの2回目以降: 前回と逆向きの押し出しに上限を掛ける。
        auto cap=[&](float& v,float c,unsigned plus,unsigned minus){
            if(!(old&minus)){
                if((old&plus)&&v<0.f&&v<c&&(c<=0.f||nearZero(c,.001f)))v=flags&minus?(v+c)*.5f:c;
            }else if(v>0.f&&c<v&&(c>=0.f||nearZero(c,.001f)))v=flags&plus?(v+c)*.5f:c;
        };
        cap(fix.x,carry.x,PushXp,PushXm);cap(fix.y,carry.y,PushYp,PushYm);cap(fix.z,carry.z,PushZp,PushZm);
    }
};
// al::SpherePoseInterpolator
struct Interp{
    F from,move;gm::Q a,b;float s0,s1,step,cur=0,prev=0;
    Interp(F s,F e,gm::Q qa,gm::Q qb,float sizeA,float sizeB,float stride):from(s),move(kc::sb(e,s)),a(qa),b(qb),s0(sizeA),s1(sizeB){
        const float d=len(move)+s1-s0;step=d<=0.f?1.f:stride/d;
    }
    void next(){prev=cur;cur=std::min(cur+step,1.f);}
    F pos()const{return {move.x*cur+from.x,move.y*cur+from.y,move.z*cur+from.z};}
    gm::Q pose()const{return gm::normalizeQ(gm::slerpQuat(a,b,cur));}
    float size()const{return s0+(s1-s0)*cur;}
    float scale()const{return std::clamp(size()/s1,0.f,1.f);} // calcRadiusBaseScale
    F remain()const{return kc::sc(move,1.f-cur);}
    bool done()const{return cur==1.f&&prev==1.f;}
};
bool findCollidePos(Collider& c,Interp& it){
    while(!it.done()){
        const auto q=it.pose();
        if(c.check(it.pos(),q,it.scale())){c.bodyUp=Mtx(q,{}).dir({0,1,0});return true;}
        it.next();
    }
    return false;
}
// PlayerCollider::moveCollide。pos と pose を更新する。
void moveCollide(Collider& c,F& pos,gm::Q& pose,F target,gm::Q goal,float& size,float sizeEnd,F velocity,float stride,bool skipFirst){
    Interp it(pos,target,pose,goal,size,sizeEnd,stride);
    if(skipFirst)it.next();
    F carry{},prevDir{};
    if(!findCollidePos(c,it)){pos=it.pos();pose=it.pose();size=it.size();return;}
    for(int n=0;;++n){
        pos=it.pos();pose=it.pose();size=it.size();F remain=it.remain(),fix{},raw{};
        c.result(fix,raw,carry);
        pos=kc::ad(pos,fix);
        if(it.cur>=1.f)return;
        F dir{};
        // これもゲームのコードには無い補正（元のモデルから残したもの）: 上の skin で深さ 20 とみなした足は
        // 押し戻しが 0 になるが、ゲームではわずかに押されて残りの移動が面に沿う。それを代わりに行う。
        // 上向きの速度で接地が続くF（JumpFire）だけに限る。走りにも使うと実測との差が増えた。
        if(c.resting&&it.cur==0.f&&c.groundDepth>=0.f&&nearZero(fix,1e-7f)){
            const float d=kc::dt(c.avgNormal,remain);if(d<0.f){++c.diag.projected_moves;remain=kc::sb(remain,kc::sc(c.avgNormal,d));}
        }
        if(!nearZero(fix,1e-7f)){
            const float l=len(fix);
            if(l>0.f){
                dir=kc::sc(fix,1.f/l);
                float d=kc::dt(dir,remain);if(d>=0.f)d=std::min(d,l);
                if(d<0.f)++c.diag.projected_moves;
                remain=kc::sb(remain,kc::sc(dir,d));
            }
        }
        const float back=kc::dt(velocity,remain);
        if((back<0.f&&!nearZero(back,.001f))||(nearZero(remain,.001f)&&kc::dt(prevDir,dir)<0.f))return;
        const F before=kc::sb(pos,fix);
        it=Interp(before,kc::ad(pos,remain),pose,goal,size,sizeEnd,stride);it.next();
        // 次の押し出しの上限に使う値: 1刻みで進む分を今回の押し出しから引いたもの。
        carry=kc::ad(kc::sb(before,it.pos()),raw);
        prevDir=dir;
        if(!findCollidePos(c,it)){pos=it.pos();pose=it.pose();size=it.size();return;}
        if(n>=100){c.diag.iteration_limit=true;return;}
    }
}
}
Orientation yawPose(double yaw){double a=yaw*pi/360.;return {std::cos(a),0,std::sin(a),0};}
Orientation upFacingPose(Vec up,double yaw){
    // Align the upright world plane to up, then apply world-heading yaw in
    // that tilted basis. For authoritative full quaternions use sweep directly.
    up=norm(up);if(mag(up)<.5) return yawPose(yaw);
    Orientation tilt=up.y<-.9999999?Orientation{0,1,0,0}:normalQ({1.+up.y,up.z,0.,-up.x});
    Orientation y=yawPose(yaw);
    return normalQ({tilt.w*y.w-tilt.y*y.y,tilt.x*y.w-tilt.z*y.y,
                    tilt.y*y.w+tilt.w*y.y,tilt.z*y.w+tilt.x*y.y});
}
Vec poseUp(Orientation q){return norm(rotate(normalQ(q),{0,1,0}));}
Vec poseFront(Orientation q){return norm(rotate(normalQ(q),{0,0,1}));}
namespace {
Orientation basis(Vec up,Vec front){
    up=norm(up);front=norm(sub(front,mul(up,dp(front,up))));
    if(mag(front)<.5)front=norm(prod(up,std::abs(up.x)<.9?Vec{1,0,0}:Vec{0,0,1}));
    Vec right=norm(prod(up,front));
    // World-from-body column basis (right, up, front).
    double trace=right.x+up.y+front.z;
    if(trace>0.){double s=std::sqrt(1+trace)*2.;
        return normalQ({s*.25,(up.z-front.y)/s,(front.x-right.z)/s,(right.y-up.x)/s});}
    if(right.x>=up.y&&right.x>=front.z){double s=std::sqrt(1+right.x-up.y-front.z)*2.;
        return normalQ({(up.z-front.y)/s,s*.25,(up.x+right.y)/s,(front.x+right.z)/s});}
    if(up.y>=front.z){double s=std::sqrt(1+up.y-right.x-front.z)*2.;
        return normalQ({(front.x-right.z)/s,(up.x+right.y)/s,s*.25,(front.y+up.z)/s});}
    double s=std::sqrt(1+front.z-right.x-up.y)*2.;
    return normalQ({(right.y-up.x)/s,(right.z+front.x)/s,(up.z+front.y)/s,s*.25});
}
}
Orientation projectedHeadingPose(Vec up,double yaw){
    up=norm(up);if(std::abs(up.y)<1e-8)return upFacingPose(up,yaw);
    Vec f=poseFront(yawPose(yaw));f.y=-(up.x*f.x+up.z*f.z)/up.y;
    return basis(up,f);
}
Orientation airPose(Orientation q,double yaw,double rate){
    Orientation target=yawPose(yaw);
    return basis(poseUp(qinterp(normalQ(q),target,std::clamp(rate,0.,1.))),poseFront(target));
}
bool lands(const ContactState& c,Vec v,bool forceRun){
    if(!c.floor|| (forceRun&&v.y>=0.))return false;
    const float x=float(v.x),y=float(v.y),z=float(v.z);
    const float d2=(x*x+y*y)+z*z;
    // al::tryNormalizeOrZero uses isNearZero(vec, .001f) first.
    if(d2<.001f*.001f)return true;
    const float inv=1.f/std::sqrt(d2);
    const float d=((x*inv)*float(c.normal.x)+(y*inv)*float(c.normal.y))+(z*inv)*float(c.normal.z);
    return d<.001f;
}
Vec oldGroundNormal(const ContactState& c){return c.floor&&c.consecutive>=2?c.normal:Vec{0.,1.,0.};}
Step sweepShifted(const kfrgeo::Mesh& mesh,Vec old,Vec start,Vec req,Orientation a,Orientation b,
                  const ContactState& previous,Form form){
    // PlayerCollider::collide（静止した地形）
    Step out{};Collider c(mesh,form,out.diagnostics);c.skin=previous.consecutive>0;
    c.resting=form==Form::Normal&&previous.consecutive>=2&&req.y>0.&&dp(poseFront(a),poseFront(b))>0.;
    const F p0=f3(old),p1=f3(start),v=f3(req),delta=kc::sb(p1,p0);
    F pos=p0;
    // ゲームは actor の行列（前回と今回）から toQuat で quaternion に戻して補間する
    gm::Q q=gm::toQuat(gm::toMtx(gm::fq(a)));const gm::Q goal=gm::toQuat(gm::toMtx(gm::fq(b)));
    // 形の組が Mini と Normal で切り替わったFは、大きさを変えながらの前処理の掃引が入る。
    const float sizeEnd=shapeSize(form);float size=previous.shape_size>0.f?previous.shape_size:sizeEnd;
    const bool pre=!nearZero(delta,.001f)||!nearZero(size-sizeEnd,.001f);
    if(pre)moveCollide(c,pos,q,p1,goal,size,sizeEnd,delta,30.f*.99f,false);
    out.diagnostics.prepass=pre;
    moveCollide(c,pos,q,kc::ad(pos,v),goal,size,sizeEnd,v,30.f,pre);
    out.position=v3(kc::ad(p1,kc::sb(pos,p1)));
    out.correction=sub(out.position,add(v3(p1),v3(v)));
    out.contact.lateral_block=c.lateral;out.contact.shape_size=sizeEnd;
    out.contact.floor=c.groundDepth>=0.f;
    if(out.contact.floor){
        const auto& t=mesh.triangle(c.groundPrism);
        out.contact.normal=v3(c.avgNormal);out.contact.face=t.face;out.contact.object=t.object;
    }
    out.contact.consecutive=out.contact.floor?std::min(previous.consecutive+1,100000):0;
    return out;
}
Step sweep(const kfrgeo::Mesh& mesh,Vec p,Vec v,Orientation a,Orientation b,const ContactState& c,Form f){
    return sweepShifted(mesh,p,p,v,a,b,c,f);
}
Step sweep(const kfrgeo::Mesh& mesh,Vec p,Vec v,double prev,double now,const ContactState& c,Form form){
    return sweep(mesh,p,v,yawPose(prev),yawPose(now),c,form);
}
} // namespace kfrjump
