#include "aster/OpenGLES3Renderer.hpp"
#include <GLES3/gl3.h>
#include <GLES3/gl3.h>
#include <algorithm>
#include <array>
#include <cstddef>
#include <cmath>
#include <limits>
#include <vector>
#include <fstream>
#include "stb_image.h"
namespace aster { namespace {
GLuint CompileShader(GLenum type,const char*source){
 GLuint shader=glCreateShader(type);glShaderSource(shader,1,&source,nullptr);glCompileShader(shader);
 GLint ok=GL_FALSE;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
 if(ok!=GL_TRUE){glDeleteShader(shader);return 0;}return shader;
}
GLuint LinkProgram(const char*vs,const char*fs){
 GLuint v=CompileShader(GL_VERTEX_SHADER,vs),f=CompileShader(GL_FRAGMENT_SHADER,fs);
 if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return 0;}
 GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);
 glDeleteShader(v);glDeleteShader(f);GLint ok=GL_FALSE;glGetProgramiv(p,GL_LINK_STATUS,&ok);
 if(ok!=GL_TRUE){glDeleteProgram(p);return 0;}return p;
}
const char* meshVertex=R"(#version 300 es
layout(location=0) in vec3 aPosition;layout(location=1) in vec3 aNormal;layout(location=2) in vec2 aUv;
uniform mat4 uMvp;uniform mat4 uModel;out vec3 vNormal;out vec2 vUv;out vec3 vWorldPosition;
void main(){vec4 world=uModel*vec4(aPosition,1.0);gl_Position=uMvp*vec4(aPosition,1.0);vWorldPosition=world.xyz;vNormal=transpose(inverse(mat3(uModel)))*aNormal;vUv=aUv;})";
const char* meshFragment=R"(#version 300 es
precision highp float;
in vec3 vNormal;in vec2 vUv;in vec3 vWorldPosition;out vec4 outColor;
uniform vec4 uBaseColor;uniform sampler2D uBaseTexture,uNormalTexture,uRoughTexture,uAoTexture,uHeightTexture;
uniform int uHasTexture,uHasNormal,uHasRough,uHasAo,uHasHeight;uniform float uMetallic,uRoughness,uTiling;uniform int uSelected;uniform int uIsGround;
uniform vec3 uFogColor;uniform float uFogDensity;uniform vec3 uCameraPosition;uniform vec3 uLightDirection;uniform vec3 uLightColor;uniform float uLightIntensity;uniform vec3 uAmbientColor;uniform float uAmbientIntensity;
vec3 mappedNormal(vec3 n,vec2 uv){
 if(uHasNormal==0)return normalize(n);
 vec3 m=texture(uNormalTexture,uv).xyz*2.0-1.0;
 vec3 dp1=dFdx(vWorldPosition),dp2=dFdy(vWorldPosition);vec2 du1=dFdx(uv),du2=dFdy(uv);
 vec3 t=dp1*du2.y-dp2*du1.y;vec3 b=-dp1*du2.x+dp2*du1.x;
 float inv=max(inversesqrt(max(dot(t,t),dot(b,b))),1e-5);
 return normalize(mat3(t*inv,b*inv,n)*m);
}
vec3 filmic(vec3 x){
 x=max(vec3(0.0),x);
 const float a=2.51,b=0.03,c=2.43,d=0.59,e=0.14;
 return clamp((x*(a*x+b))/(x*(c*x+d)+e),0.0,1.0);
}
void main(){
 bool ground=uIsGround==1;
 vec2 uv=ground?(vWorldPosition.xz/28.0)*uTiling:vUv*uTiling;
 vec3 l=normalize(uLightDirection),v=normalize(uCameraPosition-vWorldPosition),h=normalize(l+v);
 vec2 sampleUv=uv;
 if(uHasHeight==1){float heightSample=texture(uHeightTexture,uv).r;sampleUv+=vec2(v.x,-v.z)*(heightSample-0.5)*0.045;}
 vec3 n=mappedNormal(normalize(vNormal),sampleUv);
 vec4 base=uBaseColor;
 if(ground){
  float slope=1.0-clamp(normalize(vNormal).y,0.0,1.0);
  float noise=0.5+0.5*sin(vWorldPosition.x*1.73+sin(vWorldPosition.z*1.21))*sin(vWorldPosition.z*1.57);
  float rockW=smoothstep(0.34,0.76,slope);
  float gravelW=(1.0-rockW)*smoothstep(0.56,0.84,noise);
  float soilW=(1.0-rockW)*(1.0-gravelW)*smoothstep(0.36,0.72,0.58+0.24*noise-slope*0.2);
  float grassW=max(0.0,1.0-rockW-gravelW-soilW);
  vec3 grass=uHasTexture==1?texture(uBaseTexture,sampleUv).rgb:vec3(0.19,0.34,0.12);
  vec3 soil=vec3(0.34,0.22,0.12)*(0.88+0.16*noise);
  vec3 gravel=vec3(0.39,0.38,0.34)*(0.90+0.18*noise);
  vec3 rock=vec3(0.31,0.32,0.33)*(0.92+0.14*noise);
  float total=max(grassW+soilW+gravelW+rockW,0.001);
  base.rgb=(grass*grassW+soil*soilW+gravel*gravelW+rock*rockW)/total;
 }else if(uHasTexture==1){base*=texture(uBaseTexture,sampleUv);}
 float sampledRough=uHasRough==1?texture(uRoughTexture,sampleUv).r:uRoughness;
 float rough=clamp(sampledRough,ground?0.52:0.055,1.0);
 float metal=ground?0.0:clamp(uMetallic,0.0,1.0);
 float ao=uHasAo==1?texture(uAoTexture,sampleUv).r:1.0;
 float nl=max(dot(n,l),0.0),nv=max(dot(n,v),0.001),nh=max(dot(n,h),0.0),vh=max(dot(v,h),0.0);
 float a=rough*rough,a2=a*a,d=nh*nh*(a2-1.0)+1.0;
 float D=a2/max(3.14159265*d*d,0.0001);
 float k=(rough+1.0)*(rough+1.0)/8.0;
 float G=(nv/(nv*(1.0-k)+k))*(nl/(nl*(1.0-k)+k));
 vec3 f0=mix(vec3(0.04),base.rgb,metal);
 vec3 F=f0+(1.0-f0)*pow(1.0-vh,5.0);
 vec3 spec=D*G*F/max(4.0*nv*max(nl,0.001),0.001);
 vec3 kd=(1.0-F)*(1.0-metal);
 spec=min(spec,ground?vec3(0.035):vec3(0.35));
 float aoFactor=mix(ground?0.86:0.78,1.0,ao);
 float hemi=0.5+0.5*max(n.y,0.0);
 vec3 ambient=base.rgb*uAmbientColor*mix(0.72,1.0,hemi)*uAmbientIntensity*aoFactor;
 vec3 direct=kd*base.rgb*uLightColor*nl*uLightIntensity*(ground?0.92:0.78);
 float rim=pow(1.0-nv,3.0)*(ground?0.035:0.11);
 vec3 color=ambient+direct+spec*nl+uLightColor*rim;
 color=filmic(color*1.12);
 color=(color-0.5)*1.035+0.5;
 color=clamp(color,0.0,1.0);
 float distanceToCamera=length(uCameraPosition-vWorldPosition);
 float fogAmount=1.0-exp(-uFogDensity*uFogDensity*distanceToCamera*distanceToCamera);
 float heightFog=clamp(exp(-max(vWorldPosition.y,0.0)*0.018),0.35,1.0);
 fogAmount=clamp(fogAmount*mix(0.72,1.0,heightFog),0.0,0.96);
 color=mix(color,uFogColor,fogAmount);
 color=pow(max(color,vec3(0.0)),vec3(1.0/2.2));
 if(uSelected==1)color=mix(color,vec3(0.18,0.72,1.0),0.12);
 outColor=vec4(color,base.a);
}
)";
const char* lineVertex=R"(#version 300 es
layout(location=0) in vec3 aPosition;layout(location=1) in vec3 aColor;
uniform mat4 uMvp;out vec3 vColor;void main(){gl_Position=uMvp*vec4(aPosition,1.0);vColor=aColor;})";
const char* lineFragment=R"(#version 300 es
precision mediump float;in vec3 vColor;out vec4 outColor;void main(){outColor=vec4(vColor,1.0);})";
std::vector<float> BuildCubeVertices(){
 // Position + normal + UV. Independent face vertices keep normals flat and UVs continuous.
 struct Face{Vec3 a,b,c,d,n;};
 const Face faces[]={
  {{-1,-1, 1},{ 1,-1, 1},{ 1, 1, 1},{-1, 1, 1},{ 0, 0, 1}},
  {{ 1,-1,-1},{-1,-1,-1},{-1, 1,-1},{ 1, 1,-1},{ 0, 0,-1}},
  {{ 1,-1, 1},{ 1,-1,-1},{ 1, 1,-1},{ 1, 1, 1},{ 1, 0, 0}},
  {{-1,-1,-1},{-1,-1, 1},{-1, 1, 1},{-1, 1,-1},{-1, 0, 0}},
  {{-1, 1, 1},{ 1, 1, 1},{ 1, 1,-1},{-1, 1,-1},{ 0, 1, 0}},
  {{-1,-1,-1},{ 1,-1,-1},{ 1,-1, 1},{-1,-1, 1},{ 0,-1, 0}}
 };
 constexpr int indices[6]={0,1,2,0,2,3};
 constexpr float uv[4][2]={{0,0},{1,0},{1,1},{0,1}};
 std::vector<float> out;out.reserve(36*8);
 for(const Face& face:faces){
  const Vec3 corners[4]={face.a,face.b,face.c,face.d};
  for(int index:indices){const Vec3 p=corners[index];out.insert(out.end(),{p.x,p.y,p.z,face.n.x,face.n.y,face.n.z,uv[index][0],uv[index][1]});}
 }
 return out;
}
bool ProjectPoint(const Mat4& m,Vec3 p,int width,int height,float&sx,float&sy){
 const float x=m.m[0]*p.x+m.m[4]*p.y+m.m[8]*p.z+m.m[12];
 const float y=m.m[1]*p.x+m.m[5]*p.y+m.m[9]*p.z+m.m[13];
 const float w=m.m[3]*p.x+m.m[7]*p.y+m.m[11]*p.z+m.m[15];
 if(w<=1e-5f)return false;const float nx=x/w,ny=y/w;
 sx=(nx*.5f+.5f)*width;sy=(.5f-ny*.5f)*height;
 return std::isfinite(sx)&&std::isfinite(sy);
}
float SegmentDistanceSquared(float px,float py,float ax,float ay,float bx,float by,float& t){
 const float dx=bx-ax,dy=by-ay,len=dx*dx+dy*dy;
 t=len>1e-5f?std::clamp(((px-ax)*dx+(py-ay)*dy)/len,0.0f,1.0f):0.0f;
 const float ex=px-(ax+t*dx),ey=py-(ay+t*dy);return ex*ex+ey*ey;
}
}}
namespace aster{
Mat4 OpenGLES3Renderer::ViewProjection()const{
 Mat4 projection=Mat4::Perspective(.82f,float(width_)/float(std::max(1,height_)),.1f,100.0f);
 Mat4 view=Mat4::LookAt(engine_->CameraPosition(),engine_->CameraTarget(),{0,1,0});
 return projection*view;
}
void OpenGLES3Renderer::Initialize(){
 program_=LinkProgram(meshVertex,meshFragment);lineProgram_=LinkProgram(lineVertex,lineFragment);
 if(!program_||!lineProgram_)return;
 normalTexture_=glGetUniformLocation(program_,"uNormalTexture");roughTexture_=glGetUniformLocation(program_,"uRoughTexture");aoTexture_=glGetUniformLocation(program_,"uAoTexture");heightTexture_=glGetUniformLocation(program_,"uHeightTexture");hasHeight_=glGetUniformLocation(program_,"uHasHeight");hasNormal_=glGetUniformLocation(program_,"uHasNormal");hasRough_=glGetUniformLocation(program_,"uHasRough");hasAo_=glGetUniformLocation(program_,"uHasAo");tiling_=glGetUniformLocation(program_,"uTiling");mvp_=glGetUniformLocation(program_,"uMvp");model_=glGetUniformLocation(program_,"uModel");baseColor_=glGetUniformLocation(program_,"uBaseColor");baseTexture_=glGetUniformLocation(program_,"uBaseTexture");hasTexture_=glGetUniformLocation(program_,"uHasTexture");metallic_=glGetUniformLocation(program_,"uMetallic");roughness_=glGetUniformLocation(program_,"uRoughness");selected_=glGetUniformLocation(program_,"uSelected");glUniform1i(baseTexture_,0);glUniform1i(normalTexture_,1);glUniform1i(roughTexture_,2);glUniform1i(aoTexture_,3);glUniform1i(heightTexture_,4);glUniform1f(tiling_,1.0f);glUniform4f(baseColor_,.16f,.48f,.68f,1);glUniform1i(hasTexture_,0);glUniform1f(metallic_,0.0f);glUniform1f(roughness_,0.88f);glUniform1i(selected_,0);glUniform1i(glGetUniformLocation(program_,"uIsGround"),0);
 lineMvp_=glGetUniformLocation(lineProgram_,"uMvp");lightDirection_=glGetUniformLocation(program_,"uLightDirection");lightColor_=glGetUniformLocation(program_,"uLightColor");lightIntensity_=glGetUniformLocation(program_,"uLightIntensity");ambientColor_=glGetUniformLocation(program_,"uAmbientColor");ambientIntensity_=glGetUniformLocation(program_,"uAmbientIntensity");
 const std::vector<float> vertices=BuildCubeVertices();
 glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);
 glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
 glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(float)),vertices.data(),GL_STATIC_DRAW);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),reinterpret_cast<void*>(3*sizeof(float)));
 glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),reinterpret_cast<void*>(6*sizeof(float)));
 glBindVertexArray(0);
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);
 glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
 glClearDepthf(1.0f);
}
void OpenGLES3Renderer::Resize(int width,int height){
 width_=width>0?width:1;height_=height>0?height:1;glViewport(0,0,width_,height_);
}
int OpenGLES3Renderer::PickGizmoAxis(float x,float y)const{
 if(!scene_||!engine_||!engine_->Selected())return 0;
 const Entity*entity=scene_->Find(engine_->Selected());if(!entity)return 0;
 const Mat4 vp=ViewProjection();const Vec3 origin=entity->transform.position;
 const float extent=std::clamp(std::max({std::fabs(entity->transform.scale.x),std::fabs(entity->transform.scale.y),std::fabs(entity->transform.scale.z)}),.25f,8.0f);
 const Vec3 axes[3]={{1,0,0},{0,1,0},{0,0,1}};
 float best=20.0f*20.0f;int selectedAxis=0;
 // Scale handles occupy the end caps; rotation rings use a wider hit band.
 for(int i=0;i<3;++i){float cx,cy,hx,hy;
  if(ProjectPoint(vp,origin,width_,height_,cx,cy)&&ProjectPoint(vp,origin+axes[i]*(extent*1.65f),width_,height_,hx,hy)){
   const float d=(x-hx)*(x-hx)+(y-hy)*(y-hy);
   if(d<best){best=d;selectedAxis=7+i;}
  }
 }
 if(best<=20.0f*20.0f)return selectedAxis;
 float ox,oy;if(!ProjectPoint(vp,origin,width_,height_,ox,oy))return 0;
 const float radius=std::max(30.0f,extent*23.0f);
 const float radial=std::fabs(std::hypot(x-ox,y-oy)-radius);
 if(radial<11.0f){
  const float dx=x-ox,dy=y-oy;
  int axis=(std::fabs(dx)>std::fabs(dy))?2:1;
  return 3+axis; // 4/5 are screen-space rotation rings.
 }
 for(int i=0;i<3;++i){float x0,y0,x1,y1;
  if(!ProjectPoint(vp,origin,width_,height_,x0,y0)||!ProjectPoint(vp,origin+axes[i]*(extent*1.5f),width_,height_,x1,y1))continue;
  float t=0;const float d=SegmentDistanceSquared(x,y,x0,y0,x1,y1,t);
  if(t>=0.08f&&d<best){best=d;selectedAxis=i+1;}
 }
 return selectedAxis;
}
int OpenGLES3Renderer::PickEntity(float x,float y)const{
 if(!scene_||!engine_)return 0;
 const Mat4 vp=ViewProjection();float best=std::numeric_limits<float>::max();int picked=0;
 for(const Entity& e:scene_->Entities()){
  if(!e.visible)continue;
  float sx=0,sy=0,edgeX=0,edgeY=0;
  const float worldRadius=std::max({std::fabs(e.transform.scale.x),std::fabs(e.transform.scale.y),std::fabs(e.transform.scale.z)});
  if(!ProjectPoint(vp,e.transform.position,width_,height_,sx,sy)||
     !ProjectPoint(vp,e.transform.position+Vec3{worldRadius,0,0},width_,height_,edgeX,edgeY))continue;
  const float radius=std::max(22.0f,std::hypot(edgeX-sx,edgeY-sy)+10.0f);
  const float dx=x-sx,dy=y-sy,d=dx*dx+dy*dy;
  if(d<=radius*radius&&d<best){best=d;picked=static_cast<int>(e.id);}
 }
 return picked;
}
void OpenGLES3Renderer::DragGizmoAxis(int handle,float dx,float dy){
 if(handle<1||handle>9||!scene_||!engine_)return;
 Entity* entity=const_cast<Scene*>(scene_)->Find(engine_->Selected());if(!entity)return;
 if(handle>=4&&handle<=6){
  const int component=handle-4;
  const float delta=(dx-dy)*.009f;
  if(component==0)entity->transform.rotation.x+=delta;
  else if(component==1)entity->transform.rotation.y+=delta;
  else entity->transform.rotation.z+=delta;
  return;
 }
 if(handle>=7){
  const int axis=handle-6;const float delta=(dx-dy)*.008f;
  Vec3 s=entity->transform.scale;
  if(axis==1)s.x=std::copysign(std::max(.01f,std::fabs(s.x)*(1.0f+delta)),s.x);
  else if(axis==2)s.y=std::copysign(std::max(.01f,std::fabs(s.y)*(1.0f+delta)),s.y);
  else s.z=std::copysign(std::max(.01f,std::fabs(s.z)*(1.0f+delta)),s.z);
  engine_->SetScale(entity->id,s);return;
 }
 const Vec3 origin=entity->transform.position;
 const Vec3 direction=handle==1?Vec3{1,0,0}:handle==2?Vec3{0,1,0}:Vec3{0,0,1};
 float x0,y0,x1,y1;const Mat4 vp=ViewProjection();
 if(!ProjectPoint(vp,origin,width_,height_,x0,y0)||!ProjectPoint(vp,origin+direction*1.5f,width_,height_,x1,y1))return;
 const float vx=x1-x0,vy=y1-y0,pixels=std::sqrt(vx*vx+vy*vy);if(pixels<2.0f)return;
 engine_->DragSelectedAxis(handle,(dx*vx+dy*vy)/(pixels*pixels)*1.5f);
}
void OpenGLES3Renderer::DrawLines(const Mat4&vp){
 std::vector<float> gridData,overlayData;
 auto appendLine=[](std::vector<float>&data,Vec3 a,Vec3 b,Vec3 c){for(Vec3 p:{a,b})data.insert(data.end(),{p.x,p.y,p.z,c.x,c.y,c.z});};
 const bool hasWorldGround=std::any_of(scene_->Entities().begin(),scene_->Entities().end(),[](const Entity&e){
  if(!e.visible||e.kind==EntityKind::Light||e.kind==EntityKind::Camera)return false;
  const float sx=std::fabs(e.transform.scale.x),sy=std::fabs(e.transform.scale.y),sz=std::fabs(e.transform.scale.z);
  return std::max(sx,sz)>=4.0f&&sy>0.0f&&std::max(sx,sz)>=sy*4.0f;
 });
 const bool texturedScene=std::any_of(pbr_.begin(),pbr_.end(),[](const auto&item){return item.second.albedo!=0;});
 // The editor grid is only a fallback when no actual world floor exists.
 // It is depth-tested so it can never be drawn over a floor's material.
 if(!hasWorldGround&&!texturedScene){
  for(int i=-20;i<=20;++i){const float q=static_cast<float>(i);const Vec3 c=i==0?Vec3{.3f,.4f,.5f}:Vec3{.15f,.21f,.28f};
   appendLine(gridData,{q,.012f,-20},{q,.012f,20},c);
   appendLine(gridData,{-20,.012f,q},{20,.012f,q},c);
  }
 }
 const Entity*e=scene_->Find(engine_->Selected());const Vec3 o=e?e->transform.position:Vec3{};
 if(e&&e->visible){
  const Vec3 half{std::max(.08f,std::fabs(e->transform.scale.x)*1.08f),std::max(.08f,std::fabs(e->transform.scale.y)*1.08f),std::max(.08f,std::fabs(e->transform.scale.z)*1.08f)};
  Vec3 corners[8];for(int i=0;i<8;++i){Vec3 p{(i&1)?half.x:-half.x,(i&2)?half.y:-half.y,(i&4)?half.z:-half.z};
   const float cx=std::cos(e->transform.rotation.x),sx=std::sin(e->transform.rotation.x),cy=std::cos(e->transform.rotation.y),sy=std::sin(e->transform.rotation.y),cz=std::cos(e->transform.rotation.z),sz=std::sin(e->transform.rotation.z);
   Vec3 q{p.x,p.y*cx-p.z*sx,p.y*sx+p.z*cx};q={q.x*cy+q.z*sy,q.y,-q.x*sy+q.z*cy};q={q.x*cz-q.y*sz,q.x*sz+q.y*cz,q.z};corners[i]=o+q;
  }
  for(int i=0;i<8;++i)for(int bit:{1,2,4})if((i&bit)==0)appendLine(overlayData,corners[i],corners[i|bit],{.15f,.82f,1.0f});
  const Vec3 axis[3]={{1,0,0},{0,1,0},{0,0,1}};const Vec3 colors[3]={{1,.18f,.16f},{.18f,1,.28f},{.18f,.48f,1}};
  for(int i=0;i<3;++i){const Vec3 end=o+axis[i]*(std::max({half.x,half.y,half.z})*1.65f);appendLine(overlayData,o,end,colors[i]);const Vec3 side=axis[i==0?1:0]*.12f;appendLine(overlayData,end-side,end+side,colors[i]);}
  constexpr int ringSegments=48;const float ringRadius=std::max({half.x,half.y,half.z})*1.32f;
  for(int plane=0;plane<3;++plane)for(int i=0;i<ringSegments;++i){const float a0=6.2831853f*i/ringSegments,a1=6.2831853f*(i+1)/ringSegments;
   Vec3 p0,p1;if(plane==0){p0={0,std::cos(a0),std::sin(a0)};p1={0,std::cos(a1),std::sin(a1)};}else if(plane==1){p0={std::cos(a0),0,std::sin(a0)};p1={std::cos(a1),0,std::sin(a1)};}else{p0={std::cos(a0),std::sin(a0),0};p1={std::cos(a1),std::sin(a1),0};}
   appendLine(overlayData,o+p0*ringRadius,o+p1*ringRadius,colors[plane]);
  }
 }
 if(brushVisible_){
  const Vec3 color=brushRaise_?Vec3{.18f,1.0f,.28f}:Vec3{1.0f,.18f,.12f};
  constexpr int segments=64;
  for(int i=0;i<segments;++i){
   const float a0=6.28318530718f*static_cast<float>(i)/segments;
   const float a1=6.28318530718f*static_cast<float>(i+1)/segments;
   const Vec3 p0{brushPosition_.x+std::cos(a0)*brushRadius_,brushPosition_.y+0.035f,brushPosition_.z+std::sin(a0)*brushRadius_};
   const Vec3 p1{brushPosition_.x+std::cos(a1)*brushRadius_,brushPosition_.y+0.035f,brushPosition_.z+std::sin(a1)*brushRadius_};
   appendLine(overlayData,p0,p1,color);
  }
 }
 // Removed the legacy floating light-marker lines; lighting is not a mesh.
 GLuint va=0,vb=0;glGenVertexArrays(1,&va);glGenBuffers(1,&vb);glBindVertexArray(va);glBindBuffer(GL_ARRAY_BUFFER,vb);
 glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),nullptr);
 glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),reinterpret_cast<void*>(3*sizeof(float)));
 glUseProgram(lineProgram_);glUniformMatrix4fv(lineMvp_,1,GL_FALSE,vp.m);
 if(!gridData.empty()){
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(gridData.size()*sizeof(float)),gridData.data(),GL_STREAM_DRAW);
  glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glDepthMask(GL_FALSE);
  glDrawArrays(GL_LINES,0,static_cast<GLsizei>(gridData.size()/6));
 }
 if(!overlayData.empty()){
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(overlayData.size()*sizeof(float)),overlayData.data(),GL_STREAM_DRAW);
  glDisable(GL_DEPTH_TEST);glDepthMask(GL_FALSE);
  glDrawArrays(GL_LINES,0,static_cast<GLsizei>(overlayData.size()/6));
 }
 glDepthMask(GL_TRUE);glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);
 glBindVertexArray(0);glDeleteBuffers(1,&vb);glDeleteVertexArrays(1,&va);
}
void OpenGLES3Renderer::RenderFrame(){
 glClearColor(skyColor_.x,skyColor_.y,skyColor_.z,1.0f);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
 if(!scene_||!engine_||!program_)return;
 glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LESS);glDepthMask(GL_TRUE);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
 const Mat4 vp=ViewProjection();glUseProgram(program_);const DirectionalLight& light=scene_->Directional();const Vec3 lightDirection=light.directionToLight.Normalized();glUniform3f(lightDirection_,lightDirection.x,lightDirection.y,lightDirection.z);glUniform3f(lightColor_,std::clamp(light.color.x,0.0f,4.0f),std::clamp(light.color.y,0.0f,4.0f),std::clamp(light.color.z,0.0f,4.0f));glUniform1f(lightIntensity_,std::clamp(light.intensity,0.0f,4.0f));glUniform3f(ambientColor_,std::clamp(light.ambientColor.x,0.0f,2.0f),std::clamp(light.ambientColor.y,0.0f,2.0f),std::clamp(light.ambientColor.z,0.0f,2.0f));glUniform1f(ambientIntensity_,std::clamp(light.ambientIntensity,0.0f,1.5f));const GLint cameraLoc=glGetUniformLocation(program_,"uCameraPosition");const Vec3 camera=engine_->CameraPosition();glUniform3f(cameraLoc,camera.x,camera.y,camera.z);const GLint fogColorLoc=glGetUniformLocation(program_,"uFogColor"),fogDensityLoc=glGetUniformLocation(program_,"uFogDensity");glUniform3f(fogColorLoc,skyColor_.x,skyColor_.y,skyColor_.z);glUniform1f(fogDensityLoc,fogDensity_);glBindVertexArray(vao_);
 // Upload the full-resolution heightfield only when its CPU revision changes.
 const TerrainHeightfield& terrain=scene_->Terrain();
 const Entity* floorEntity=worldGroundEntity_?scene_->Find(worldGroundEntity_):nullptr;
 if(floorEntity&&!floorEntity->visible)floorEntity=nullptr;
 if(!floorEntity){
  worldGroundEntity_=0;
  for(const Entity& candidate:scene_->Entities()){
   if(!candidate.visible||candidate.kind==EntityKind::Light||candidate.kind==EntityKind::Camera)continue;
   const float sx=std::fabs(candidate.transform.scale.x),sy=std::fabs(candidate.transform.scale.y),sz=std::fabs(candidate.transform.scale.z);
   const float extent=std::max(sx,sz);
   if(extent>=4.0f&&sy>0.0f&&extent>=sy*4.0f){floorEntity=&candidate;worldGroundEntity_=candidate.id;break;}
  }
 }
 if(floorEntity){
  auto& editableTerrain=const_cast<TerrainHeightfield&>(terrain);
  editableTerrain.SetSize(std::max(0.1f,2.0f*std::fabs(floorEntity->transform.scale.x)),
                          std::max(0.1f,2.0f*std::fabs(floorEntity->transform.scale.z)));
 }
 if(terrainRevision_!=terrain.Revision()){
  std::vector<TerrainVertex> vertices;std::vector<std::uint32_t> indices;
  terrain.BuildMesh(vertices,indices);
  if(!terrainVao_)glGenVertexArrays(1,&terrainVao_);
  if(!terrainVbo_)glGenBuffers(1,&terrainVbo_);
  if(!terrainEbo_)glGenBuffers(1,&terrainEbo_);
  glBindVertexArray(terrainVao_);
  glBindBuffer(GL_ARRAY_BUFFER,terrainVbo_);
  glBufferData(GL_ARRAY_BUFFER,static_cast<GLsizeiptr>(vertices.size()*sizeof(TerrainVertex)),vertices.data(),GL_DYNAMIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,terrainEbo_);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,static_cast<GLsizeiptr>(indices.size()*sizeof(std::uint32_t)),indices.data(),GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(TerrainVertex),reinterpret_cast<void*>(offsetof(TerrainVertex,position)));
  glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,sizeof(TerrainVertex),reinterpret_cast<void*>(offsetof(TerrainVertex,normal)));
  glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,sizeof(TerrainVertex),reinterpret_cast<void*>(offsetof(TerrainVertex,u)));
  terrainIndexCount_=static_cast<int>(indices.size());terrainRevision_=terrain.Revision();
 }
 if(terrainVao_&&terrainIndexCount_>0){
  glUseProgram(program_);glBindVertexArray(terrainVao_);
  const Mat4 identity=Mat4::Identity();glUniformMatrix4fv(mvp_,1,GL_FALSE,vp.m);glUniformMatrix4fv(model_,1,GL_FALSE,identity.m);
  glUniform1i(selected_,0);glUniform1i(glGetUniformLocation(program_,"uIsGround"),1);
  const auto floorPbr=floorEntity?pbr_.find(floorEntity->id):pbr_.end();
  const PbrSet* floorMaterial=floorPbr!=pbr_.end()?&floorPbr->second:nullptr;
  glUniform1i(hasTexture_,floorMaterial&&floorMaterial->albedo?1:0);
  glUniform1i(hasNormal_,floorMaterial&&floorMaterial->normal?1:0);
  glUniform1i(hasRough_,floorMaterial&&floorMaterial->roughness?1:0);
  glUniform1i(hasAo_,floorMaterial&&floorMaterial->ao?1:0);glUniform1i(hasHeight_,floorMaterial&&floorMaterial->height?1:0);
  glUniform1f(tiling_,floorMaterial?floorMaterial->tiling:1.0f);
  glUniform1f(metallic_,0.0f);glUniform1f(roughness_,0.92f);
  glUniform4f(baseColor_,0.396f,0.482f,0.514f,1.0f);
  glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,floorMaterial?floorMaterial->albedo:0);
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,floorMaterial?floorMaterial->normal:0);
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,floorMaterial?floorMaterial->roughness:0);
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,floorMaterial?floorMaterial->ao:0);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,floorMaterial?floorMaterial->height:0);
  glDrawElements(GL_TRIANGLES,terrainIndexCount_,GL_UNSIGNED_INT,nullptr);
  glBindVertexArray(vao_);
  glUniform1i(glGetUniformLocation(program_,"uIsGround"),0);
 }
 for(const Entity&e:scene_->Entities()){
  if(!e.visible||e.kind==EntityKind::Light||e.kind==EntityKind::Camera)continue;
  const Mat4 model=Mat4::Translation(e.transform.position)*Mat4::RotationZ(e.transform.rotation.z)*Mat4::RotationY(e.transform.rotation.y)*Mat4::RotationX(e.transform.rotation.x)*Mat4::Scale(e.transform.scale);
  const Mat4 mvp=vp*model;glUniformMatrix4fv(mvp_,1,GL_FALSE,mvp.m);glUniformMatrix4fv(model_,1,GL_FALSE,model.m);
  glUniform1i(selected_,e.id==engine_->Selected()?1:0);const Vec3 absScale{std::fabs(e.transform.scale.x),std::fabs(e.transform.scale.y),std::fabs(e.transform.scale.z)};const float horizontalExtent=std::max(absScale.x,absScale.z);const bool isWorldGround=e.id==worldGroundEntity_;if(isWorldGround)continue;const bool hasImportedModel=std::any_of(imported_.begin(),imported_.end(),[&](const auto& imported){return imported->entityId==e.id;});if(hasImportedModel)continue;glUniform1i(glGetUniformLocation(program_,"uIsGround"),isWorldGround?1:0);glUniform1f(metallic_,0.0f);glUniform1f(roughness_,isWorldGround?0.92f:0.72f);if(isWorldGround)glUniform4f(baseColor_,0.396f,0.482f,0.514f,1.0f);else glUniform4f(baseColor_,.16f,.48f,.68f,1.0f);auto it=pbr_.find(e.id);const PbrSet* pm=it==pbr_.end()?nullptr:&it->second;glUniform1i(hasTexture_,pm&&pm->albedo);glUniform1i(hasNormal_,pm&&pm->normal);glUniform1i(hasRough_,pm&&pm->roughness);glUniform1i(hasAo_,pm&&pm->ao);glUniform1i(hasHeight_,pm&&pm->height);glUniform1f(tiling_,pm?pm->tiling:1.0f);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,pm?pm->albedo:0);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,pm?pm->normal:0);glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,pm?pm->roughness:0);glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,pm?pm->ao:0);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,pm?pm->height:0);glDrawArrays(GL_TRIANGLES,0,36);
 }
 glBindVertexArray(0);
 for(const auto& model:imported_){const Entity* owner=scene_->Find(model->entityId);if(!owner||!owner->visible)continue;const Mat4 transform=Mat4::Translation(owner->transform.position)*Mat4::RotationZ(owner->transform.rotation.z)*Mat4::RotationY(owner->transform.rotation.y)*Mat4::RotationX(owner->transform.rotation.x)*Mat4::Scale(owner->transform.scale);const Mat4 modelMvp=vp*transform;for(const auto& primitive:model->primitives){glUseProgram(program_);glBindVertexArray(primitive.vao);glUniformMatrix4fv(mvp_,1,GL_FALSE,modelMvp.m);glUniformMatrix4fv(model_,1,GL_FALSE,transform.m);
  ImportedMaterial mat;if(primitive.materialIndex>=0&&static_cast<size_t>(primitive.materialIndex)<model->materials.size())mat=model->materials[primitive.materialIndex];
  const auto pbrIt=pbr_.find(owner->id);const PbrSet* overridePbr=pbrIt==pbr_.end()?nullptr:&pbrIt->second;
  glUniform4fv(baseColor_,1,mat.baseColor);glUniform1f(metallic_,mat.metallic);glUniform1f(roughness_,mat.roughness);
  glUniform1f(tiling_,overridePbr?overridePbr->tiling:1.0f);
  glUniform1i(hasTexture_,overridePbr&&overridePbr->albedo?1:(mat.baseColorTexture>=0?1:0));
  glUniform1i(hasNormal_,overridePbr&&overridePbr->normal?1:0);glUniform1i(hasRough_,overridePbr&&overridePbr->roughness?1:0);glUniform1i(hasAo_,overridePbr&&overridePbr->ao?1:0);glUniform1i(hasHeight_,overridePbr&&overridePbr->height?1:0);
  glActiveTexture(GL_TEXTURE0);if(overridePbr&&overridePbr->albedo)glBindTexture(GL_TEXTURE_2D,overridePbr->albedo);else model->assets.BindBaseColor(mat,0);
  glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,overridePbr?overridePbr->normal:0);
  glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,overridePbr?overridePbr->roughness:0);
  glActiveTexture(GL_TEXTURE3);glBindTexture(GL_TEXTURE_2D,overridePbr?overridePbr->ao:0);glActiveTexture(GL_TEXTURE4);glBindTexture(GL_TEXTURE_2D,overridePbr?overridePbr->height:0);
  glUniform1i(selected_,owner->id==engine_->Selected()?1:0);glDrawElements(GL_TRIANGLES,primitive.indexCount,GL_UNSIGNED_INT,nullptr);
  }
 }
 glBindVertexArray(0);DrawLines(vp);
}
bool OpenGLES3Renderer::ScreenToTerrain(float screenX,float screenY,Vec3& hit)const{
 if(!scene_||!engine_||width_<=0||height_<=0||!std::isfinite(screenX)||!std::isfinite(screenY))return false;
 const float nx=(2.0f*screenX/static_cast<float>(width_))-1.0f;
 const float ny=1.0f-(2.0f*screenY/static_cast<float>(height_));
 const Vec3 origin=engine_->CameraPosition();
 const Vec3 forward=(engine_->CameraTarget()-origin).Normalized();
 const Vec3 right=Vec3::Cross(forward,{0,1,0}).Normalized();
 const Vec3 up=Vec3::Cross(right,forward).Normalized();
 const float tangent=std::tan(0.82f*0.5f);
 const float aspect=static_cast<float>(width_)/static_cast<float>(std::max(1,height_));
 const Vec3 direction=(forward+right*(nx*tangent*aspect)+up*(ny*tangent)).Normalized();
 if(direction.y>=-1.0e-5f)return false;
 const TerrainHeightfield& terrain=scene_->Terrain();
 float previousT=0.0f,previousDelta=0.0f;
 bool havePrevious=false;
 for(float t=0.05f;t<=160.0f;t+=0.12f){
  const Vec3 p=origin+direction*t;float ground=0.0f;
  if(!terrain.SampleHeight(p.x,p.z,ground)){havePrevious=false;continue;}
  const float delta=p.y-ground;
  if(delta<=0.0f&&(!havePrevious||previousDelta>0.0f)){
   float lo=havePrevious?previousT:std::max(0.0f,t-0.12f),hi=t;
   for(int n=0;n<12;++n){const float mid=(lo+hi)*0.5f;const Vec3 q=origin+direction*mid;float h=0.0f;
    if(!terrain.SampleHeight(q.x,q.z,h)||q.y>h)lo=mid;else hi=mid;
   }
   const float distance=(lo+hi)*0.5f;hit=origin+direction*distance;
   if(terrain.SampleHeight(hit.x,hit.z,ground))hit.y=ground;
   return true;
  }
  previousT=t;previousDelta=delta;havePrevious=true;
 }
 return false;
}
void OpenGLES3Renderer::SetBrushPreview(float screenX,float screenY,float radius,bool raise){
 brushRadius_=std::clamp(radius,0.15f,12.0f);brushRaise_=raise;
 Vec3 point;if(ScreenToTerrain(screenX,screenY,point)){brushPosition_=point;brushVisible_=true;}
 else brushVisible_=false;
}
bool OpenGLES3Renderer::UpdateBrush(float screenX,float screenY,float radius,bool raise){
 if(!scene_||!engine_||!std::isfinite(radius)||radius<=0.0f){brushVisible_=false;return false;}
 SetBrushPreview(screenX,screenY,radius,raise);
 return brushVisible_;
}
bool OpenGLES3Renderer::SculptAtScreen(float screenX,float screenY,float strength){
 if(!scene_||!std::isfinite(strength)||std::fabs(strength)<1.0e-6f)return false;
 Vec3 point;if(!ScreenToTerrain(screenX,screenY,point))return false;
 const bool changed=const_cast<Scene*>(scene_)->Terrain().Sculpt(point.x,point.z,brushRadius_,strength);
 if(changed){brushPosition_=point;float h=0.0f;if(scene_->Terrain().SampleHeight(point.x,point.z,h))brushPosition_.y=h;brushVisible_=true;terrainRevision_=0;}
 return changed;
}
bool OpenGLES3Renderer::SculptTerrain(float screenX,float screenY,float strength){
 if(!scene_||!std::isfinite(strength))return false;
 return SculptAtScreen(screenX,screenY,strength);
}
bool OpenGLES3Renderer::SmoothTerrainAtScreen(float screenX,float screenY,float strength){
 if(!scene_||!std::isfinite(strength)||strength<=0.0f)return false;
 Vec3 point;if(!ScreenToTerrain(screenX,screenY,point))return false;
 const bool changed=const_cast<Scene*>(scene_)->Terrain().Smooth(point.x,point.z,brushRadius_,strength);
 if(changed){brushPosition_=point;float h=0.0f;if(scene_->Terrain().SampleHeight(point.x,point.z,h))brushPosition_.y=h;brushVisible_=true;terrainRevision_=0;}
 return changed;
}
bool OpenGLES3Renderer::FlattenTerrainAtScreen(float screenX,float screenY,float strength){
 if(!scene_||!std::isfinite(strength)||strength<=0.0f)return false;
 Vec3 point;if(!ScreenToTerrain(screenX,screenY,point))return false;
 const bool changed=const_cast<Scene*>(scene_)->Terrain().Flatten(point.x,point.z,brushRadius_,strength);
 if(changed){brushPosition_=point;float h=0.0f;if(scene_->Terrain().SampleHeight(point.x,point.z,h))brushPosition_.y=h;brushVisible_=true;terrainRevision_=0;}
 return changed;
}
bool OpenGLES3Renderer::SetMaterialTextures(EntityId id,const std::string& a,const std::string& n,const std::string& r,const std::string& ao,const std::string& height,std::string& error){if(!scene_||!scene_->Find(id)){error="العنصر المحدد غير موجود";return false;}auto load=[](const std::string& path)->GLuint{if(path.empty())return 0;std::ifstream f(path,std::ios::binary);if(!f)return 0;f.seekg(0,std::ios::end);auto z=f.tellg();if(z<=0||z>static_cast<std::streamoff>(256*1024*1024))return 0;std::vector<unsigned char>b(static_cast<size_t>(z));f.seekg(0);if(!f.read(reinterpret_cast<char*>(b.data()),z))return 0;int w=0,h=0,c=0;stbi_uc*p=stbi_load_from_memory(b.data(),(int)b.size(),&w,&h,&c,4);if(!p||w<=0||h<=0){if(p)stbi_image_free(p);return 0;}GLuint t=0;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glPixelStorei(GL_UNPACK_ALIGNMENT,1);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,p);glGenerateMipmap(GL_TEXTURE_2D);stbi_image_free(p);return t;};PbrSet q;q.albedo=load(a);q.normal=load(n);q.roughness=load(r);q.ao=load(ao);q.height=load(height);if((!a.empty()&&!q.albedo)||(!n.empty()&&!q.normal)||(!r.empty()&&!q.roughness)||(!ao.empty()&&!q.ao)||(!height.empty()&&!q.height)){for(GLuint t:{q.albedo,q.normal,q.roughness,q.ao,q.height})if(t)glDeleteTextures(1,&t);error="تعذر قراءة الخرائط؛ استخدم PNG أو JPG";return false;}auto old=pbr_.find(id);if(old!=pbr_.end()){q.tiling=old->second.tiling;for(GLuint t:{old->second.albedo,old->second.normal,old->second.roughness,old->second.ao,old->second.height})if(t)glDeleteTextures(1,&t);}pbr_[id]=q;error.clear();return true;}
void OpenGLES3Renderer::SetMaterialTiling(EntityId id,float v){if(std::isfinite(v))pbr_[id].tiling=std::clamp(v,.1f,64.0f);}
void OpenGLES3Renderer::SetAtmosphere(Vec3 sky,float density){if(std::isfinite(sky.x)&&std::isfinite(sky.y)&&std::isfinite(sky.z))skyColor_={std::clamp(sky.x,0.0f,1.0f),std::clamp(sky.y,0.0f,1.0f),std::clamp(sky.z,0.0f,1.0f)};if(std::isfinite(density))fogDensity_=std::clamp(density,0.0f,0.12f);}
bool OpenGLES3Renderer::ImportModel(const std::string& path,EntityId entityId,bool autoScale,std::string& error){
 ImportResult parsed=GltfImporter::Load(path);if(!parsed){error=parsed.error;return false;}
 if(autoScale&&engine_){
  float minX=std::numeric_limits<float>::max(),minY=minX,minZ=minX;
  float maxX=std::numeric_limits<float>::lowest(),maxY=maxX,maxZ=maxX;
  for(const auto& mesh:parsed.model.meshes)for(const auto& primitive:mesh.primitives)for(const auto& vertex:primitive.vertices){
   minX=std::min(minX,vertex.position[0]);minY=std::min(minY,vertex.position[1]);minZ=std::min(minZ,vertex.position[2]);
   maxX=std::max(maxX,vertex.position[0]);maxY=std::max(maxY,vertex.position[1]);maxZ=std::max(maxZ,vertex.position[2]);
  }
  const float extent=std::max({maxX-minX,maxY-minY,maxZ-minZ});
  if(std::isfinite(extent)&&extent>1e-5f)if(Entity* target=engine_->GetScene().Find(entityId)){
   const float currentMax=std::max({std::fabs(target->transform.scale.x),std::fabs(target->transform.scale.y),std::fabs(target->transform.scale.z)});
   if(std::fabs(currentMax-1.0f)<1e-5f){const float factor=std::clamp(2.0f/extent,0.001f,1000.0f);engine_->SetScale(entityId,{factor,factor,factor});}
  }
 }
 auto gpu=std::make_unique<GpuModel>();gpu->entityId=entityId;gpu->materials=parsed.model.materials;
 if(!gpu->assets.Upload(parsed.model)){error="تعذر رفع خامات النموذج";return false;}
 for(const auto& mesh:parsed.model.meshes)for(const auto& src:mesh.primitives){
  if(src.vertices.empty()||src.indices.empty())continue;
  std::vector<float> v;v.reserve(src.vertices.size()*8);
  for(const auto& x:src.vertices)v.insert(v.end(),{x.position[0],x.position[1],x.position[2],x.normal[0],x.normal[1],x.normal[2],x.uv[0],x.uv[1]});
  GpuPrimitive p;p.indexCount=static_cast<int>(src.indices.size());p.materialIndex=src.materialIndex;
  glGenVertexArrays(1,&p.vao);glGenBuffers(1,&p.vbo);glGenBuffers(1,&p.ebo);glBindVertexArray(p.vao);
  glBindBuffer(GL_ARRAY_BUFFER,p.vbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,p.ebo);glBufferData(GL_ELEMENT_ARRAY_BUFFER,src.indices.size()*sizeof(uint32_t),src.indices.data(),GL_STATIC_DRAW);
  glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);
  glEnableVertexAttribArray(1);glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),reinterpret_cast<void*>(3*sizeof(float)));
  glEnableVertexAttribArray(2);glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),reinterpret_cast<void*>(6*sizeof(float)));
  glBindVertexArray(0);gpu->primitives.push_back(p);
 }
 if(gpu->primitives.empty()){error="لا يحتوي الملف على مجسمات مثلثية";return false;}
 for(auto it=imported_.begin();it!=imported_.end();){
  if((*it)->entityId==entityId){
   for(auto& old: (*it)->primitives){
    if(old.ebo)glDeleteBuffers(1,&old.ebo);
    if(old.vbo)glDeleteBuffers(1,&old.vbo);
    if(old.vao)glDeleteVertexArrays(1,&old.vao);
   }
   it=imported_.erase(it);
  }else ++it;
 }
 imported_.push_back(std::move(gpu));error.clear();return true;
}
void OpenGLES3Renderer::Shutdown(){
 for(auto& e:pbr_)for(GLuint t:{e.second.albedo,e.second.normal,e.second.roughness,e.second.ao,e.second.height})if(t)glDeleteTextures(1,&t);pbr_.clear();for(auto& m:imported_)for(auto& p:m->primitives){if(p.ebo)glDeleteBuffers(1,&p.ebo);if(p.vbo)glDeleteBuffers(1,&p.vbo);if(p.vao)glDeleteVertexArrays(1,&p.vao);}imported_.clear();if(vbo_)glDeleteBuffers(1,&vbo_);if(vao_)glDeleteVertexArrays(1,&vao_);
 if(sphereVbo_)glDeleteBuffers(1,&sphereVbo_);if(sphereVao_)glDeleteVertexArrays(1,&sphereVao_);
 if(program_)glDeleteProgram(program_);if(lineProgram_)glDeleteProgram(lineProgram_);
 vbo_=vao_=sphereVbo_=sphereVao_=program_=lineProgram_=0;sphereVertexCount_=0;
 if(terrainEbo_)glDeleteBuffers(1,&terrainEbo_);if(terrainVbo_)glDeleteBuffers(1,&terrainVbo_);if(terrainVao_)glDeleteVertexArrays(1,&terrainVao_);terrainEbo_=terrainVbo_=terrainVao_=0;terrainIndexCount_=0;terrainRevision_=0;
}
}
