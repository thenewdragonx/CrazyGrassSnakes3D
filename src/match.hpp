#pragma once
#include "world.hpp"
namespace cg {
// Два участника Hot Seat. Состояние мира общее, позиции сохраняются между ходами.
struct Fighter {float x=0,y=0,z=0,yaw=0,vy=0,phase=0; int hp=100; bool grounded=true;};
struct Match {
 World world; std::array<Fighter,2> players{}; int active=0,winner=-1; float remaining=30; bool fired=false; unsigned seen=0;
 explicit Match(int theme=0):world(theme){players[0].z=-5;players[1].z=5;players[1].yaw=3.14159265f;for(auto &p:players)p.y=world.ground.surface(p.x,p.z)+.32f;load();}
 void save(){auto &p=players[active];p.x=world.x;p.y=world.y;p.z=world.z;p.yaw=world.yaw;p.vy=world.vy;p.phase=world.phase;p.grounded=world.grounded;}
 void load(){auto &p=players[active];world.x=p.x;world.y=p.y;world.z=p.z;world.yaw=p.yaw;world.vy=p.vy;world.phase=p.phase;world.grounded=p.grounded;}
 void fire(bool alternate=false){if(fired||winner!=-1||world.weapon<0||world.weapon>=int(weapons.size()))return;world.fire();if(alternate&&!world.shots.empty())world.shots.back().v.y+=5;fired=true;}
 void jump(){if(!fired&&winner==-1)world.jump();}
 void next(){save();active=1-active;remaining=30;fired=false;load();}
 void step(float dt,float f,float t){if(winner!=-1||!std::isfinite(dt)||dt<=0)return;dt=std::min(dt,.1f);auto &enemy=players[1-active];world.targets={{{enemy.x,enemy.y+.35f,enemy.z},.65f}};world.step(dt,fired?0:f,fired?0:t);save();enemy.vy-=9.81f*dt;enemy.y+=enemy.vy*dt;float floor=world.ground.surface(enemy.x,enemy.z)+.32f;if(enemy.y<=floor){enemy.y=floor;enemy.vy=0;enemy.grounded=true;}else enemy.grounded=false;if(seen!=world.impactSerial){seen=world.impactSerial;for(auto &p:players){float x=p.x-world.impact.x,y=p.y-world.impact.y,z=p.z-world.impact.z;float d=std::sqrt(x*x+y*y+z*z);if(d<world.impactRadius)p.hp=std::max(0,p.hp-int(90*(1-d/world.impactRadius)));}}for(auto &p:players)if(p.hp==0){winner=players[0].hp==players[1].hp?2:(players[0].hp==0?1:0);return;}remaining=std::max(0.f,remaining-dt);if(world.shots.empty()&&(fired||remaining<=0))next();}
};
}
