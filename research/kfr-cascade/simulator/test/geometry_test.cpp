// Standalone geometry regression driver. No game data required by synthetic mode.
#include "geom.hpp"
#include <iostream>
#include <iomanip>
#include <string>
#include <chrono>
static void require(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(int argc,char** argv)try{
    if(argc!=3){std::cerr<<"usage: geometry_test synthetic|course|probe cache\n";return 2;}
    auto mesh=kfrgeo::Mesh::load(argv[2]);std::string mode=argv[1];
    if(mode=="synthetic"){
        require(mesh.size()==3&&mesh.objects()==2,"inventory");
        auto a=mesh.arrow({2,8,2},{0,-10,0});
        require(a&&a->face==104&&a->object==0&&a->material==7,"nearest floor");
        require(std::abs(a->point.y)<5e-7&&std::abs(a->distance-8)<5e-7,"point/distance");
        require(a->arrow_fraction==.8f,"f32 local fraction");
        auto b=mesh.arrow({2,0,2},{0,-1,0});require(b&&b->face==3&&b->arrow_fraction==1.f,"open start and closed end");
        require(!mesh.arrow({2,-3,2},{0,10,0}),"backface");
        require(!mesh.arrow({2,1,2},{0,0,0}),"zero delta");
        require(mesh.vertical(-.005,2,5,-5).has_value(),"0.01 prism edge tolerance");
        require(!mesh.vertical(-.02,2,5,-5),"outside prism");
        auto c=mesh.vertical(22,-2,8,-2);require(c&&c->face==104&&c->object==1&&std::abs(c->point.y-4)<5e-7,"rotated placement");
        require(std::abs(mesh.sphere({2,.75,2},1).at(0).depth-.25)<1e-10,"face overlap");
        auto h=mesh.sphere({-.6,.6,2},1).at(0);
        require(h.face==104&&h.push.y>0&&h.push.x<0&&std::abs(h.point.x)<1e-10,"edge sphere push");
        const kfrgeo::Triangle floor{{0,0,0},{10,0,0},{0,0,10},{0,1,0}};
        using kfrgeo::detail::playerSphereDepth;
        require(std::abs(playerSphereDepth(floor,{0,0,2},{-.6,.6,0},1)-.2)<1e-10,"edge normal depth");
        require(playerSphereDepth(floor,{0,0,2},{-.6,.5,0},1)==0,"reject oblique edge");
        require(playerSphereDepth(floor,{},{-.4,.5,-.4},1)>0,"corner wider than edge");
        require(playerSphereDepth(floor,{},{-.6,.5,-.6},1)==0,"reject oblique corner");
        require(mesh.sphere({2,1,2},1).empty(),"tangent sphere is not penetrating");
    }else if(mode=="course"){
        require(mesh.size()==43272&&mesh.objects()==17,"supplied course inventory");
        // Saved measured poses serve ONLY as query positions for these geometry
        // checks. This test does not claim to generate either pose from inputs.
        auto a=mesh.vertical(10279.555667813866,2395.1570651703228,537.39373779296875,477.39373779296875);
        require(a&&a->face==42553&&a->object==0,"475F front-leg rock face");
        kfrgeo::Vec3 pp{9449.55078125,999.997802734375,1762.2440185546875};
        bool platform=false;
        for(double plus:{0.,120.,240.}){
            const double rad=(324.32659912109375+plus)*(std::acos(-1.)/180);
            auto h=mesh.vertical(pp.x+30*std::sin(rad),pp.z+30*std::cos(rad),pp.y+40,pp.y-20);
            if(h&&h->object!=0&&std::abs(h->point.y-1000)<.01)platform=true;
        }
        require(platform,"519F landing at least one foot on correctly placed platform");
        std::cout<<std::setprecision(9)<<"face="<<a->face<<" material="<<a->material<<" height="<<a->point.y
                 <<" normal=("<<a->normal.x<<","<<a->normal.y<<","<<a->normal.z<<")\n";
    }else if(mode=="probe"){
        double x,y,z,dx,dy,dz;std::cout<<std::setprecision(17);
        while(std::cin>>x>>y>>z>>dx>>dy>>dz){
            auto h=mesh.arrow({x,y,z},{dx,dy,dz});
            if(h)std::cout<<h->face<<" "<<h->object<<" "<<h->material<<" "<<h->arrow_fraction<<" "<<h->point.y<<"\n";
            else std::cout<<"none\n";
        }return 0;
    }else throw std::runtime_error("unknown mode");
    std::cout<<mode<<": PASS\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}

