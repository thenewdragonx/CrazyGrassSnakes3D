#include "../src/world.hpp"
#include <iostream>
#include <limits>
#define CHECK(x) if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}
int main(){cg::World w;for(int i=0;i<10000;++i){w.step(.016f,1,0);CHECK(std::abs(w.z)<=18&&std::isfinite(w.segment(18).y));}CHECK(w.z==18);w.step(.1f,-1,0);CHECK(w.z<18);w.step(.1f,0,1);CHECK(w.yaw>0);float y=w.y;w.jump();w.step(.1f,0,0);CHECK(w.y>y);for(int i=0;i<100;++i)w.step(.016f,0,0);CHECK(w.grounded);cg::Ground g;CHECK(g.solid({0,-1,0}));CHECK(g.blast({0,-1,0},2)>0);CHECK(!g.solid({0,-1,0}));CHECK(g.blast({0,-1,0},2)==0);CHECK(!g.solid({1e30f,0,0}));for(int k=0;k<20;++k){cg::World a;a.weapon=k;a.fire();CHECK(a.shots.size()==1);for(int i=0;i<400;++i)a.step(.016f,0,0);CHECK(a.shots.empty());}cg::World a;a.weapon=2;a.fire();for(int i=0;i<400;++i)a.step(.016f,0,0);CHECK(a.revision>0);a.step(std::numeric_limits<float>::quiet_NaN(),1,1);CHECK(std::isfinite(a.x));std::cout<<"OK\n";}
