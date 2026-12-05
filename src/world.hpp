#pragma once
#include <cmath>
#include <algorithm>
#include <array>
#include <vector>
namespace cg {
struct Vec {float x,y,z;};
inline float terrain(float x,float z){return .65f*std::sin(x*.23f)*std::cos(z*.31f)+.25f*std::sin(z*.7f);}
// Объёмная сетка: одна ячейка равна половине игровой единицы.
struct Ground {
 static constexpr int N=88,H=24; std::vector<unsigned char> cells;
 explicit Ground(int theme=0):cells(N*N*H){for(int x=0;x<N;++x)for(int z=0;z<N;++z)for(int y=0;y<H;++y) cells[index(x,y,z)]=(-6.f+(y+.5f)*.5f<=height(theme,-22+(x+.5f)*.5f,-22+(z+.5f)*.5f));}
 static float height(int theme,float x,float z){switch(theme){case 1:return 1.8f*std::sin(x*.15f)*std::cos(z*.18f);case 2:return 2.5f*std::exp(-(x*x+z*z)/90.f)-.5f;case 3:return .8f*std::cos(x*.5f)+.6f*std::sin(z*.4f);default:return terrain(x,z);}}
 static int index(int x,int y,int z){return (x*N+z)*H+y;}
 bool solid(int x,int y,int z)const{return x>=0&&x<N&&z>=0&&z<N&&y>=0&&y<H&&cells[index(x,y,z)];}
 bool solid(Vec p)const{if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)||p.x< -22||p.x>=22||p.z< -22||p.z>=22||p.y< -6||p.y>=6)return false;return solid(int((p.x+22)*2),int((p.y+6)*2),int((p.z+22)*2));}
 float surface(float x,float z)const{if(!std::isfinite(x)||!std::isfinite(z)||x< -22||x>=22||z< -22||z>=22)return -6;int a=int((x+22)*2),b=int((z+22)*2);for(int y=H-1;y>=0;--y)if(solid(a,y,b))return -6+(y+1)*.5f;return -6;}
 int blast(Vec p,float r){if(!std::isfinite(r)||r<=0)return 0;int n=0;for(int x=0;x<N;++x)for(int z=0;z<N;++z)for(int y=0;y<H;++y){float a=-22+(x+.5f)*.5f-p.x,b=-6+(y+.5f)*.5f-p.y,c=-22+(z+.5f)*.5f-p.z;auto &v=cells[index(x,y,z)];if(v&&a*a+b*b+c*c<=r*r){v=0;++n;}}return n;}
};
struct Weapon {const char* name;float speed,gravity,radius;};
inline constexpr std::array<Weapon,20> weapons{{{"Comet",18,3,2.4f},{"Ion",30,0,1.1f},{"Arc",12,9,2},{"Nova",14,1,3.5f},{"Shard",24,4,1.3f},{"Pulse",35,0,.8f},{"Spore",10,7,2.7f},{"Meteor",20,5,4},{"Needle",42,0,.5f},{"Cyclone",22,2,1.8f},{"Echo",32,0,1.5f},{"Fang",26,3,1.2f},{"Quasar",16,1,4.5f},{"Mantis",15,8,2.2f},{"Volt",38,0,.7f},{"Pebble",13,10,1.6f},{"Helix",28,2,1.4f},{"Frost",19,4,2.5f},{"Solar",25,1,3},{"Vortex",11,6,3.8f}}};
struct Target {Vec p; float radius;};
struct Shot {Vec p,v;float age=0;int type=0; int bounces=0;};
struct World {Ground ground;float x=0,z=0,yaw=0,phase=0,y=.32f,vy=0;int weapon=0,revision=0; Vec impact{}; float impactRadius=0; unsigned impactSerial=0;bool grounded=true;std::vector<Shot> shots; std::vector<Target> targets;
 explicit World(int theme=0):ground(theme){}
 void jump(){if(grounded){vy=5;grounded=false;}}
 void fire(){if(shots.size()>=32||weapon<0||weapon>=int(weapons.size()))return;auto w=weapons[weapon];shots.push_back({{x+std::sin(yaw)*.7f,y+.5f,z+std::cos(yaw)*.7f},{std::sin(yaw)*w.speed,2,std::cos(yaw)*w.speed},0,weapon});}
 void step(float dt,float forward,float turn){if(!std::isfinite(dt)||!std::isfinite(forward)||!std::isfinite(turn))return;dt=std::clamp(dt,0.f,.1f);forward=std::clamp(forward,-1.f,1.f);turn=std::clamp(turn,-1.f,1.f);yaw=std::remainder(yaw+turn*dt*2,6.2831853f);x=std::clamp(x+std::sin(yaw)*forward*dt*4,-18.f,18.f);z=std::clamp(z+std::cos(yaw)*forward*dt*4,-18.f,18.f);phase=std::remainder(phase+std::abs(forward)*dt*8,6.2831853f);float floor=ground.surface(x,z)+.32f;vy-=9.81f*dt;y+=vy*dt;grounded=y<=floor;if(grounded){y=floor;vy=0;}for(auto it=shots.begin();it!=shots.end();){auto &s=*it;bool hit=false;int steps=std::max(1,int(std::ceil(dt*120)));float h=dt/steps;for(int i=0;i<steps;++i){s.v.y-=weapons[s.type].gravity*h;s.p.x+=s.v.x*h;s.p.y+=s.v.y*h;s.p.z+=s.v.z*h;for(const auto &target:targets){float a=s.p.x-target.p.x,b=s.p.y-target.p.y,c=s.p.z-target.p.z;if(a*a+b*b+c*c<=target.radius*target.radius){hit=true;break;}}if(hit)break;if(ground.solid(s.p)){if((s.type==4||s.type==15)&&s.bounces<2){s.p.x-=s.v.x*h;s.p.y-=s.v.y*h;s.p.z-=s.v.z*h;s.v.y=std::abs(s.v.y)*.8f+1;s.v.x*=.8f;s.v.z*=.8f;++s.bounces;}else{hit=true;break;}}}s.age+=dt;if(hit){impact=s.p;impactRadius=weapons[s.type].radius;++impactSerial;if(ground.blast(s.p,weapons[s.type].radius))++revision;}if(hit||s.age>5||std::abs(s.p.x)>22||std::abs(s.p.z)>22||s.p.y< -6)it=shots.erase(it);else ++it;}}
 Vec segment(int i)const{float d=i*.23f,w=.17f*std::sin(phase-i*.55f)*std::min(i,3);float a=x-std::sin(yaw)*d+std::cos(yaw)*w,b=z-std::cos(yaw)*d-std::sin(yaw)*w;return {a,ground.surface(a,b)+.32f+std::max(0.f,y-ground.surface(x,z)-.32f),b};}
};}
