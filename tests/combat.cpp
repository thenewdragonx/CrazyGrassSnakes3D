#include "../src/match.hpp"
#include <iostream>
#include <limits>
#define CHECK(x) do {if(!(x)){std::cerr<<#x<<" line "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 // Различные темы воспроизводимы и действительно меняют геометрию.
 for(int i=0;i<4;++i){cg::Ground a(i),b(i);CHECK(a.cells==b.cells);if(i)CHECK(a.cells!=cg::Ground().cells);}
 cg::Ground g;CHECK(g.surface(std::numeric_limits<float>::infinity(),0)==-6);
 // Прямое попадание в цель над поверхностью.
 cg::World w;w.weapon=1;w.targets={{{0,1.1f,3},.7f}};w.fire();for(int i=0;i<40&& !w.shots.empty();++i)w.step(.01f,0,0);CHECK(w.impactSerial==1);CHECK(w.impact.z<4);
 // Рикошет от поверхности сохраняет снаряд.
 cg::World r;r.shots.push_back({{0,.1f,0},{0,-4,0},0,4});r.step(.1f,0,0);CHECK(!r.shots.empty());CHECK(r.shots[0].bounces>0);
 // Неактивный игрок падает после разрушения опоры.
 cg::Match m;auto &p=m.players[1];float y=p.y;m.world.ground.blast({p.x,p.y-.5f,p.z},3);for(int i=0;i<50;++i)m.step(.02f,0,0);CHECK(p.y<y);
}
