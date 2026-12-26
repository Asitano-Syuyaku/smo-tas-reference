// 上の床に着地(Dive) → Roll → Boost → 上投げRC → ジャンプ → スイッチの上に着地 → Spin Jump → Spin Pound。台本は mktail.py と同じスティック
struct TailP{int b1=2,b2=99,t=26,j=8,bd=0;double r1=203.6,r2=217,th=130,h=183;}; // 着地F L からのF: b1,b2=Boost t=RC j=RCから踏切まで bd=触れてからBを待つF
struct TailR{bool ok=false;int press=0,touch=0;double x=0,z=0,dir=0,miss=1e9;};
static input::Pad pt_(double a,bool st=true){input::Pad w{};w.mode=input::StickMode::Absolute;if(st)input::set_polar(w,1.,std::fmod(a-90.+1080.,360.));return w;}
static const double SWX=-4450,SWZ=3900,SWR=157;
static TailR tail(const kfrgeo::Mesh&m,State s,input::Pad pv,const TailP&p,bool show=false){TailR r;const int L=s.frame-297;
 auto F=[&]{return s.frame-297;};auto st=[&](input::Pad w){motion::step(s,m,w,pv,pr);pv=w;if(show)printf("T %d %.1f %.2f %.1f h%.2f vy%.2f 向き%.1f %s\n",F(),s.p.x,s.p.y,s.p.z,std::hypot(s.v.x,s.v.z),s.v.y,s.facing,motion::state_name(s));};
 auto far=[&]{return std::hypot(s.p.x-SWX,s.p.z-SWZ);};const int T=p.t;
 while(F()+1<L+T){const int k=F()+1-L;double a=k<=p.b1+9?p.r1:p.r2;if(k>p.b1+1&&k<T-2&&k!=p.b2&&k!=p.b2-1)a+=(k%3-1)*90;input::Pad w=pt_(a);w.zl=true;w.shake=(k==p.b1||k==p.b2||k==T-1);st(w);if(s.phase!=Phase::Rolling||s.p.y<3100||s.contacts.wall){r.miss=5000+far();return r;}}
 {const double q=std::abs(std::remainder(p.th-std::atan2(s.v.x,s.v.z)*57.29577951,360.));if(q>90){r.miss=4400+q;return r;}} // 進行方向から90度超は曲がり方の計算が実測とずれる(y1)
 {input::Pad w=pt_(p.th);w.b=true;st(w);}if(s.phase!=Phase::SpinCap){r.miss=4500+far();return r;}
 for(int i=1;i<p.j;i++){input::Pad w=pt_(p.th);if(i==p.j-2)w.b=true;else if(i<p.j-2)w.y=true;st(w);if(s.p.y<3100||s.contacts.wall){r.miss=4200+far();return r;}}
 for(int i=0;i<2&&s.phase!=Phase::Jump;i++)st(pt_(p.th)); /* 踏切のFは曲がらない(実測 ta2 610F) */if(s.phase!=Phase::Jump){r.miss=4000+far();return r;}
 // スイッチの上: 外側の縁(高さ3266.6)は地形で当て、内側は実測の形で計算する。内側の床 = 中心から131以内は3252.3、外へ1 uごとに0.5高い。
 // 縁で持ち上げられた後、中心から132以内に入るFに5.8下がる(実測 sp6/x1/x2 で同じ量)
 bool hit=false,lift=false,in=false;for(int i=0;i<40;i++){
  if(!in){const double y0=s.p.y,v0=s.v.y;st(pt_(p.h+((F()+1-L-T-p.j)%3-1)*90));if(s.contacts.wall){r.miss=3000+far();return r;}if(s.p.y-y0>std::max(v0,0.)+3)lift=true;if(s.contacts.floor&&s.p.y>3240&&s.v.y<=0&&far()>140){hit=true;break;}if(far()<148&&s.p.y>3240)in=true;else if(s.phase!=Phase::Jump||s.p.y<3150)break;continue;}
  const double h=std::hypot(s.v.x,s.v.z),k0=std::atan2(s.v.x,s.v.z),r0=far();s.v.y=s.v.y-1.5;s.p.x+=std::sin(k0)*h;s.p.z+=std::cos(k0)*h;s.p.y+=s.v.y;s.frame++;const double r1=far();if(lift&&r0>=132&&r1<132){s.p.y-=5.8;lift=false;}
  if(show)printf("T %d %.1f %.2f %.1f h%.2f vy%.2f 向き0 計算\n",F(),s.p.x,s.p.y,s.p.z,h,s.v.y);
  const double fl=3252.3+std::max(0.,r1-131)*.5;if(r1>165)break;if(s.v.y<=0&&s.p.y<=fl){s.p.y=fl;hit=true;break;}}
 r.touch=F();if(!hit){r.miss=1000+far();return r;}
 // 実測 sp6(630に触れ、632にB、636に命中)、ta2(625、630、634): 触れた後は 24, 22.8, (待つと 21.6, 20.6, 19.5, 18.5)、Bの後は 8, 8 進む
 static const double W[]={0,21.6,42.2,61.7,80.2};const double k=std::atan2(s.v.x,s.v.z),d=62.6+W[std::clamp(p.bd,0,4)];r.x=s.p.x+std::sin(k)*d;r.z=s.p.z+std::cos(k)*d;r.dir=k*57.29577951;r.press=F()+6+p.bd+(std::hypot(r.x-SWX,r.z-SWZ)>148?1:0); /* 縁の近く(実測 y1: 154)は命中が1F遅い */
 r.miss=std::max(0.,std::hypot(r.x-SWX,r.z-SWZ)-SWR);r.ok=r.miss<=0;return r;}
