// Prefix-sharing tree search from the race start to the QT Roll on the upper area.
// usage: tree_search MESH BASE_TSV PREFIX_ID [--trace PARAMS...]
//   search: prints "count ID leaves", then the top results as "key qt_frame h lead | params".
//   --trace: replays one parameter vector and prints frame,x,y,z,vx,vy,vz,facing,state,qt.
// Every edit is applied to the base timeline (results/air133-rock666-tj668.tsv).
#include "motion.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

using namespace kfr;
using Pad = input::Pad;
using TL = input::Timeline;

static double polar(const Pad& p){return std::atan2((double)p.ly,(double)p.lx)*180./M_PI;}
static void angle(Pad& p,double deg){if(std::fabs(std::remainder(deg-polar(p),360.))<1e-9) return;input::set_polar(p,std::min(1.,p.strength()),std::fmod(deg+720.,360.));}

struct Params {
    int prefix=0;            // start-roll variant
    double ar=0;             // F412.. roll angle offset
    int dt=0,jb=0;           // DT frame offset, jump-press offset
    double a438=0,a439=0,a440=0,a441=0;
    double afj=0; int usj=0; // FJ air angle offset, SJ press insert(+1)/delete(-1)
    double asj=0; int utj=0; // SJ air angle offset, TJ press offset
    double atj=0,a173=0;     // TJ air angle offsets
};

static const int SH[7]={315,332,350,370,390,398,411};
static TL B;  // base timeline

static void startRoll(TL& t,int v){
    int sh[7]; double an[8]={0,0,0,0,0,0,0,0};
    for(int i=0;i<7;++i) sh[i]=SH[i];
    if(v==1){sh[0]=316;an[1]=-.15;an[4]=3.;an[5]=-3.;}
    else if(v>1){std::mt19937 g(v);std::uniform_int_distribution<int> d(-1,1);std::uniform_real_distribution<double> a(-1.5,1.5);
        for(int i=0;i<7;++i) sh[i]+=d(g); for(int i=0;i<8;++i) an[i]=a(g);}
    std::sort(sh,sh+7);
    const Pad roll=B[300], shake=B[315]; const double a0=polar(roll);
    int seg=0;
    for(int f=300;f<=411;++f){
        while(seg<7 && f>sh[seg]) ++seg;
        bool s=std::find(sh,sh+7,f)!=sh+7;
        t[f]= s?shake:roll; angle(t[f],a0+an[s?seg:seg]);
    }
}

// Build the full timeline for a parameter vector.
static TL build(const Params& P){
    TL t=B;
    startRoll(t,P.prefix);
    Pad r=B[412]; angle(r,polar(r)+P.ar);
    const int dt=P.dt,jb=P.jb,s=dt+jb;
    for(int f=412;f<437+dt;++f) t[f]=r;
    auto put=[&](int f,int src,double off){t[f]=B[src];angle(t[f],polar(B[src])+off);};
    t[437+dt]=B[437];
    put(438+dt,438,P.a438); put(439+dt,439,P.a439); put(440+dt,440,P.a440);
    for(int f=441+dt;f<442+dt+jb;++f) put(f,441,P.a441);
    put(442+dt+jb,442,P.a441);
    for(int f=443+s;f<=446+s;++f) put(f,443,P.a441);
    // downstream from base F447 with angle edits and press shifts
    std::vector<Pad> D(B.begin()+447,B.end());
    auto blk=[&](int a,int b,double off){for(int f=a;f<=b;++f) angle(D[f-447],polar(D[f-447])+off);};
    blk(447,464,P.afj); blk(474,478,P.asj); blk(481,504,P.atj); blk(505,520,P.a173);
    // TJ press edit first (later index), then SJ press edit.
    if(P.utj>0) D.insert(D.begin()+(479-447),D[479-447]); else if(P.utj<0) D.erase(D.begin()+(478-447));
    if(P.usj>0) D.insert(D.begin()+(472-447),D[472-447]); else if(P.usj<0) D.erase(D.begin()+(471-447));
    t.resize(447+s); t.insert(t.end(),D.begin(),D.end());
    return t;
}

static kfrgeo::Mesh* M; static motion::Profile PR;
static void sim(motion::State& st,const TL& t,int to){
    for(int f=st.frame+1;f<=to;++f){motion::step(st,*M,t[f],t[f-1],PR);}
}

struct Res{double key; int qf; double h, lead; Params p;};
static motion::State BASE535; static double UX,UZ;
static std::vector<Res> top[9];
static long leaves=0;
static int cls(const Params& p){return (p.usj+1)*3+(p.utj+1);}
static void keep(const Res& r){
    auto& T=top[cls(r.p)]; T.push_back(r);
    if(T.size()>200){std::sort(T.begin(),T.end(),[](auto&a,auto&b){return a.key>b.key;});T.resize(60);}
}
static const int END=540;
// returns qt frame (or -1); state advanced to END
static bool finish(motion::State st,const TL& t,Res& r){
    int qf=-1; double h=0;
    for(int f=st.frame+1;f<=END;++f){motion::step(st,*M,t[f],t[f-1],PR);
        if(st.qt && qf<0){qf=f;h=std::hypot(st.v.x,st.v.z);}}
    if(qf<0||st.p.y<990.) return false;
    r.qf=qf;r.h=h;r.lead=(st.p.x-BASE535.p.x)*UX+(st.p.z-BASE535.p.z)*UZ;
    r.key=r.lead; return true;
}

static void printParams(const Params& p){
    std::printf("%d %.2f %d %d %.2f %.2f %.2f %.2f %.2f %d %.2f %d %.2f %.2f",p.prefix,p.ar,p.dt,p.jb,p.a438,p.a439,p.a440,p.a441,p.afj,p.usj,p.asj,p.utj,p.atj,p.a173);
}

int main(int argc,char**argv) try{
    if(argc<4) throw std::runtime_error("usage: tree_search MESH BASE_TSV PREFIX [--trace p...]");
    static auto mesh=kfrgeo::Mesh::load(argv[1]); M=&mesh;
    B=input::parse_file(argv[2]); if(B.size()<=END) B.resize(END+1,B.back());
    B.resize(END+40,B.back());
    {auto st=motion::initial(PR); sim(st,B,END); BASE535=st; double h=std::hypot(st.v.x,st.v.z); UX=st.v.x/h; UZ=st.v.z/h;}
    if(std::string(argv[3])=="--trace"){
        Params p; double*d[]={&p.ar,&p.a438,&p.a439,&p.a440,&p.a441,&p.afj,&p.asj,&p.atj,&p.a173};
        if(argc!=18) throw std::runtime_error("trace needs 14 params");
        p.prefix=std::stoi(argv[4]);p.ar=std::stod(argv[5]);p.dt=std::stoi(argv[6]);p.jb=std::stoi(argv[7]);
        p.a438=std::stod(argv[8]);p.a439=std::stod(argv[9]);p.a440=std::stod(argv[10]);p.a441=std::stod(argv[11]);
        p.afj=std::stod(argv[12]);p.usj=std::stoi(argv[13]);p.asj=std::stod(argv[14]);p.utj=std::stoi(argv[15]);
        p.atj=std::stod(argv[16]);p.a173=std::stod(argv[17]);(void)d;
        TL t=build(p); auto st=motion::initial(PR);
        std::printf("frame,x,y,z,vx,vy,vz,facing,state,qt,lx,ly,b,shake\n");
        for(int f=st.frame+1;f<=END;++f){motion::step(st,mesh,t[f],t[f-1],PR);
            std::printf("%d,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%s,%d,%d,%d,%d,%d\n",f,st.p.x,st.p.y,st.p.z,st.v.x,st.v.y,st.v.z,st.facing,motion::state_name(st),st.qt,t[f].lx,t[f].ly,t[f].b,t[f].shake);}
        return 0;
    }
    const int id=std::stoi(argv[3]);
    const int prefix=id/5; const double AR[5]={-2,-1,0,1,2};
    Params p; p.prefix=prefix; p.ar=AR[id%5];
    TL t0=build(p); auto s0=motion::initial(PR); sim(s0,t0,433);
    const double A438[7]={-4,-2,0,2,4,6,8},A439[7]={-20,-16,-13,-10,-7,-5,0},A440[3]={-3,0,3},A441[5]={-3,-1.5,0,1.5,3};
    const double AFJ[7]={-3,-2,-1,0,1,2,3},ASJ[5]={-4,-2,0,2,4},ATJ[3]={-3,0,3},A173[3]={-4,0,4};
    for(int dt=-1;dt<=1;++dt)for(int jb=-1;jb<=1;++jb)for(double a438:A438)for(double a439:A439)for(double a440:A440)for(double a441:A441){
        p.dt=dt;p.jb=jb;p.a438=a438;p.a439=a439;p.a440=a440;p.a441=a441;
        p.afj=0;p.usj=0;p.asj=0;p.utj=0;p.atj=0;p.a173=0;
        const int s=dt+jb;
        TL t=build(p); auto s3=s0; sim(s3,t,447+s);
        if(s3.phase!=motion::Phase::Jump || s3.v.y<16.) continue;
        for(double afj:AFJ)for(int usj=-1;usj<=1;++usj){
            p.afj=afj;p.usj=usj;p.asj=0;p.utj=0;p.atj=0;p.a173=0;
            TL ta=build(p); auto sa=s3; const int sj=474+s+usj; sim(sa,ta,sj);
            if(sa.phase!=motion::Phase::Jump || sa.v.y<20.) continue;
            for(double asj:ASJ)for(int utj=-1;utj<=1;++utj){
                p.asj=asj;p.utj=utj;p.atj=0;p.a173=0;
                TL tb=build(p); auto sb=sa; const int tj=481+s+usj+utj; sim(sb,tb,tj);
                if(sb.phase!=motion::Phase::Jump || sb.v.y<24.) continue;
                for(double atj:ATJ)for(double a173:A173){
                    p.atj=atj;p.a173=a173; TL tc=build(p); Res r; ++leaves;
                    if(finish(sb,tc,r)){r.p=p;keep(r);}
                }
            }
        }
    }
    std::printf("count %d %ld\n",id,leaves);
    for(auto& T:top){std::sort(T.begin(),T.end(),[](auto&a,auto&b){return a.key>b.key;}); if(T.size()>60) T.resize(60);
        for(auto&r:T){std::printf("%.3f %d %.3f %.3f | ",r.key,r.qf,r.h,r.lead);printParams(r.p);std::printf("\n");}}
} catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
