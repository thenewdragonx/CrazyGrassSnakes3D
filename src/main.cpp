#include "match.hpp"
#include <QGuiApplication>
#include <QSurfaceFormat>
#include <QDebug>
#include <QFocusEvent>
#include <QOpenGLWindow>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QTimer>
#include <QKeyEvent>
#include <QSet>
#include <QElapsedTimer>
#include <vector>
class Game final: public QOpenGLWindow, protected QOpenGLFunctions {
 cg::Match match; cg::World &world=match.world; QOpenGLShaderProgram shader; QOpenGLBuffer buffer; QOpenGLVertexArrayObject vao; QTimer timer; QElapsedTimer clock; QSet<int> keys; int groundCount=0,sphereCount=0; bool ready=false; float camera=0; int renderedRevision=-1; int theme=0;
 struct V{float x,y,z,r,g,b;}; std::vector<V> vertices;
 void vertex(float x,float y,float z,float r,float g,float b){vertices.push_back({x,y,z,r,g,b});}
 void groundVertex(float x,float z){float h=world.ground.surface(x,z),c=.48f+.12f*std::sin(x*2+z*3);vertex(x,h,z,.16f,c,.12f);}
 void sphereVertex(float a,float b){float x=std::sin(a)*std::cos(b),y=std::cos(a),z=std::sin(a)*std::sin(b);float l=.65f+.35f*y;vertex(x,y,z,l,l,l);}
 void ball(QMatrix4x4 vp,QVector3D p,QVector3D scale,QVector3D color){QMatrix4x4 m;m.translate(p);m.scale(scale);shader.setUniformValue("mvp",vp*m);shader.setUniformValue("tint",color);glDrawArrays(GL_TRIANGLES,groundCount,sphereCount);}
 void makeGround(){for(int x=0;x<88;++x)for(int z=0;z<88;++z)for(int y=0;y<24;++y)if(world.ground.solid(x,y,z)){float a=-22+x*.5f,b=-6+y*.5f,c=-22+z*.5f;const int dirs[6][3]={{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};for(auto &d:dirs){if(world.ground.solid(x+d[0],y+d[1],z+d[2]))continue;int axis=d[0]?0:d[1]?1:2,u=(axis+1)%3,v=(axis+2)%3;for(int k:{0,1,2,2,1,3}){float p[3]={a,b,c};p[axis]+=(d[axis]>0?.5f:0);p[u]+=(k&1)*.5f;p[v]+=(k>>1)*.5f;float l=.65f+.35f*(d[1]>0);const float colors[4][3]={{.22f,.65f,.15f},{.9f,.72f,.35f},{.48f,.48f,.55f},{.75f,.88f,.95f}};vertex(p[0],p[1],p[2],colors[theme][0]*l,colors[theme][1]*l,colors[theme][2]*l);}}}renderedRevision=world.revision;}
public:
 Game(){setTitle("CrazyGrassSnakes3D 0.4.0 — WASD, Q/E, Space jump, F fire, 1–8 weapon");resize(1000,700);connect(&timer,&QTimer::timeout,this,[this]{float dt=clock.restart()/1000.f;match.step(dt,(keys.contains(Qt::Key_W)||keys.contains(Qt::Key_Up))-(keys.contains(Qt::Key_S)||keys.contains(Qt::Key_Down)),(keys.contains(Qt::Key_A)||keys.contains(Qt::Key_Left))-(keys.contains(Qt::Key_D)||keys.contains(Qt::Key_Right)));setTitle(QString("CrazyGrassSnakes3D 0.4.0 | Team %1 | HP %2 / %3 | %4 s | %5 | Winner %6").arg(match.active+1).arg(match.players[0].hp).arg(match.players[1].hp).arg(int(match.remaining)).arg(cg::weapons[world.weapon].name).arg(match.winner));camera+=dt*((keys.contains(Qt::Key_Q))-(keys.contains(Qt::Key_E)));update();});clock.start();timer.start(16);}
 ~Game() override {if(context()){makeCurrent();vao.destroy();buffer.destroy();doneCurrent();}}
 void keyPressEvent(QKeyEvent* e) override {keys.insert(e->key());if(e->key()==Qt::Key_Escape)close();if(!e->isAutoRepeat()){if(e->key()==Qt::Key_T){theme=(theme+1)%4;match=cg::Match(theme);renderedRevision=-1;}if(e->key()==Qt::Key_Space)match.jump();if(e->key()==Qt::Key_F)match.fire();if(e->key()==Qt::Key_G)match.fire(true);if(e->key()==Qt::Key_R)world.weapon=(world.weapon+1)%int(cg::weapons.size());if(e->key()>=Qt::Key_1&&e->key()<=Qt::Key_8)world.weapon=e->key()-Qt::Key_1;}}
 void keyReleaseEvent(QKeyEvent* e) override {if(!e->isAutoRepeat())keys.remove(e->key());}
 void focusOutEvent(QFocusEvent* e) override {keys.clear();QOpenGLWindow::focusOutEvent(e);}
 void initializeGL() override {initializeOpenGLFunctions();glEnable(GL_DEPTH_TEST);const bool es=context()->isOpenGLES(); QByteArray prefix=es?"#version 300 es\nprecision highp float;\n":"#version 330 core\n";
 if(!shader.addShaderFromSourceCode(QOpenGLShader::Vertex,prefix+"layout(location=0) in vec3 pos; layout(location=1) in vec3 col; uniform mat4 mvp; uniform vec3 tint; out vec3 c; void main(){c=col*tint;gl_Position=mvp*vec4(pos,1.0);}")||!shader.addShaderFromSourceCode(QOpenGLShader::Fragment,prefix+"in vec3 c; out vec4 frag; void main(){frag=vec4(c,1.0);}")||!shader.link()){qWarning()<<shader.log();return;}
 makeGround();groundCount=int(vertices.size());
 for(int i=0;i<16;++i)for(int j=0;j<24;++j){float a=i*3.14159265f/16,b=j*6.2831853f/24,d=3.14159265f/16,f=6.2831853f/24;sphereVertex(a,b);sphereVertex(a+d,b);sphereVertex(a,b+f);sphereVertex(a+d,b);sphereVertex(a+d,b+f);sphereVertex(a,b+f);}sphereCount=int(vertices.size())-groundCount;
 if(!vao.create()||!buffer.create())return;vao.bind();buffer.bind();buffer.allocate(vertices.data(),int(vertices.size()*sizeof(V)));shader.bind();shader.enableAttributeArray(0);shader.enableAttributeArray(1);shader.setAttributeBuffer(0,GL_FLOAT,0,3,sizeof(V));shader.setAttributeBuffer(1,GL_FLOAT,3*sizeof(float),3,sizeof(V));vao.release();buffer.release();shader.release();ready=true;}
 void paintGL() override {glClearColor(.48f,.75f,.95f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);if(!ready)return;if(renderedRevision!=world.revision){std::vector<V> sphere(vertices.begin()+groundCount,vertices.end());vertices.clear();makeGround();groundCount=int(vertices.size());vertices.insert(vertices.end(),sphere.begin(),sphere.end());buffer.bind();buffer.allocate(vertices.data(),int(vertices.size()*sizeof(V)));buffer.release();}QMatrix4x4 vp;vp.perspective(50.f,float(width())/std::max(1,height()),.1f,150.f);vp.lookAt({world.x+9*std::sin(camera),7,world.z+9*std::cos(camera)},{world.x,0,world.z},{0,1,0});shader.bind();vao.bind();shader.setUniformValue("mvp",vp);shader.setUniformValue("tint",QVector3D(1,1,1));glDrawArrays(GL_TRIANGLES,0,groundCount);
 for(int i=18;i>=0;--i){auto p=world.segment(i);float s=.30f-i*.009f;ball(vp,{p.x,p.y,p.z},{s,s,s},{.22f,.83f,.18f});}auto p=world.segment(0);ball(vp,{p.x,p.y+.25f,p.z},{.48f,.45f,.48f},{.3f,.9f,.2f});for(float side:{-1.f,1.f}){float x=p.x+side*.26f*std::cos(world.yaw)+.24f*std::sin(world.yaw),z=p.z-side*.26f*std::sin(world.yaw)+.24f*std::cos(world.yaw);ball(vp,{x,p.y+.52f,z},{.25f,.28f,.25f},{1,1,.95f});ball(vp,{x+.19f*std::sin(world.yaw),p.y+.55f,z+.19f*std::cos(world.yaw)},{.12f,.14f,.12f},{.025f,.025f,.025f});}for(float side:{-1.f,1.f}){auto n=world.segment(2);ball(vp,{n.x+side*.22f*std::cos(world.yaw),n.y+.12f,n.z-side*.22f*std::sin(world.yaw)},{.16f,.18f,.16f},{1,.85f,.08f});}auto other=match.players[1-match.active];for(int i=0;i<15;++i){float d=i*.23f;ball(vp,{other.x-std::sin(other.yaw)*d,other.y,other.z-std::cos(other.yaw)*d},{.3f,.3f,.3f},{.8f,.3f,.2f});}for(auto &s:world.shots)ball(vp,{s.p.x,s.p.y,s.p.z},{.13f,.13f,.13f},{1,.4f,.1f});auto w=cg::weapons[world.weapon];ball(vp,{p.x+.48f*std::cos(world.yaw),p.y+.2f,p.z-.48f*std::sin(world.yaw)},{.16f+.02f*world.weapon,.15f,.25f+w.radius*.06f},{.2f+.03f*world.weapon,.35f,.7f});vao.release();shader.release();}
};
int main(int argc,char** argv){QSurfaceFormat f;f.setDepthBufferSize(24);
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS)
 f.setRenderableType(QSurfaceFormat::OpenGLES);f.setVersion(3,0);
#else
 f.setRenderableType(QSurfaceFormat::OpenGL);f.setVersion(3,3);f.setProfile(QSurfaceFormat::CoreProfile);
#endif
 QSurfaceFormat::setDefaultFormat(f);QGuiApplication app(argc,argv);Game game;game.show();return app.exec();}
