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
 const double dq=std::remainder(std::atan2(s.v.x,s.v.z)*57.29577951-p.th,360.); // 進行方向とスティックの差
 for(int i=1;i<p.j;i++){input::Pad w=pt_(p.th);if(i==p.j-2)w.b=true;else if(i<p.j-2)w.y=true;st(w);if(i==1){const double t1=std::clamp((std::abs(dq)-59.1)*.49,0.,5.);s.facing+=(dq>0?1:-1)*(5.-t1);s.pose=kfrjump::yawPose(s.facing);} /* 1F目に曲がる量(実測: 差60度0.3 / 66度3.4 / 72度以上5) */if(s.p.y<3100||s.contacts.wall){r.miss=4200+far();return r;}}
 for(int i=0;i<2&&s.phase!=Phase::Jump;i++)st(pt_(p.th)); /* 踏切のFは曲がらない(実測 ta2 610F) */if(s.phase!=Phase::Jump){r.miss=4000+far();return r;}
 // スイッチの上面(中心から161以内)は、最初に触れてから沈む: 触れたF,+1は3266.63、+2 3260.75、+3 3256.67、+4 3254.11、+5 3252.73、+6以降3252.2 (実測 sp6/ta2/x2/z1/y1)
 static const double SK[]={3266.63,3266.63,3260.75,3256.67,3254.11,3252.73,3252.24};bool hit=false;int t0=0;const double w0=std::hypot(s.v.x,s.v.z);double hx=0,hz=0;
 for(int i=0;i<40;i++){
  if(!t0){const double y0=s.p.y,v0=s.v.y;st(pt_(p.h+((F()+1-L-T-p.j)%3-1)*90));if(s.contacts.wall){r.miss=3000+far();return r;}const bool lift=s.p.y-y0>std::max(v0,0.)+3;if(s.p.y>3240&&(lift||(s.contacts.floor&&s.v.y<=0))){t0=F();if(!lift||s.v.y<=0){hit=true;break;}const double k0=std::atan2(s.v.x,s.v.z),h=std::hypot(s.v.x,s.v.z);hx=std::sin(k0)*h;hz=std::cos(k0)*h;continue;}if(s.phase!=Phase::Jump||s.p.y<3150)break;continue;}
  s.v.y-=1.5;s.p.x+=hx;s.p.z+=hz;s.p.y+=s.v.y;s.frame++;const int a=F()-t0;if(a==2)s.p.y-=5.8;const double fl=SK[std::min(a,6)];if(show)printf("T %d %.1f %.2f %.1f h%.2f vy%.2f 向き0 計算\n",F(),s.p.x,s.p.y,s.p.z,w0,s.v.y);
  if(far()>175)break;if(s.v.y<=0&&s.p.y<=fl){s.p.y=fl;hit=true;break;}}
 r.touch=F();if(!hit){r.miss=1000+far();return r;}
 // 実測 sp6(630に触れ、632にB、636に命中)、ta2(625、630、634): 触れた後は 24, 22.8, (待つと 21.6, 20.6, 19.5, 18.5)、Bの後は 8, 8 進む
 static const double W[]={0,21.6,42.2,61.7,80.2};const double k=std::atan2(s.v.x,s.v.z),d=62.6+W[std::clamp(p.bd,0,4)];r.x=s.p.x+std::sin(k)*d;r.z=s.p.z+std::cos(k)*d;r.dir=k*57.29577951;r.press=F()+6+p.bd+(F()+2+p.bd-t0<=4?1:0); /* 沈みきる前(触れてからBまで3F: y1,z1)は命中が1F遅い。5F以上なら遅れない(ta2,y4,sp6) */
 r.miss=std::max(0.,std::hypot(r.x-SWX,r.z-SWZ)-SWR);r.ok=r.miss<=0;return r;}
