#include "../src/match.hpp"
#include <iostream>
#define CHECK(x) do{if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){cg::Match m;CHECK(m.active==0);m.fire();m.fire();CHECK(m.world.shots.size()==1);for(int i=0;i<700&&m.active==0;++i)m.step(.01f,0,0);CHECK(m.active==1);CHECK(!m.fired);for(int i=0;i<3100&&m.active==1;++i)m.step(.01f,0,0);CHECK(m.active==0);m.world.impact={m.players[1].x,m.players[1].y,m.players[1].z};m.world.impactRadius=3;++m.world.impactSerial;m.step(.01f,0,0);CHECK(m.players[1].hp==10);++m.world.impactSerial;m.step(.01f,0,0);CHECK(m.winner==0);cg::Match a;a.fire(true);CHECK(a.world.shots[0].v.y==7);}
