#include "aster/ParticleRenderer.hpp"
#include <algorithm>
#include <cmath>
namespace aster {
namespace {
GLuint Compile(GLenum type,const char* source){
    GLuint shader=glCreateShader(type); glShaderSource(shader,1,&source,nullptr); glCompileShader(shader);
    GLint ok=GL_FALSE; glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if(ok!=GL_TRUE){glDeleteShader(shader);return 0;} return shader;
}
GLuint MakeProgram(){
    static const char* vs=R"(#version 300 es
    layout(location=0) in vec3 aPosition;
    layout(location=1) in vec4 aColor;
    layout(location=2) in float aSize;
    uniform mat4 uViewProjection;
    out vec4 vColor;
    void main(){gl_Position=uViewProjection*vec4(aPosition,1.0);gl_PointSize=clamp(aSize,2.0,24.0);vColor=aColor;})";
    static const char* fs=R"(#version 300 es
    precision mediump float;
    in vec4 vColor;out vec4 outColor;
    void main(){vec2 p=gl_PointCoord*2.0-1.0;float d=dot(p,p);if(d>1.0)discard;float alpha=(1.0-smoothstep(0.55,1.0,d))*vColor.a;outColor=vec4(vColor.rgb,alpha);})";
    GLuint v=Compile(GL_VERTEX_SHADER,vs),f=Compile(GL_FRAGMENT_SHADER,fs);
    if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return 0;}
    GLuint p=glCreateProgram();glAttachShader(p,v);glAttachShader(p,f);glLinkProgram(p);glDeleteShader(v);glDeleteShader(f);
    GLint ok=GL_FALSE;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(ok!=GL_TRUE){glDeleteProgram(p);return 0;}return p;
}
}
ParticleRenderer::~ParticleRenderer(){Shutdown();}
bool ParticleRenderer::Initialize(){
    if(program_)return true;
    program_=MakeProgram();if(!program_)return false;
    vpLocation_=glGetUniformLocation(program_,"uViewProjection");
    glGenVertexArrays(1,&vao_);glGenBuffers(1,&vbo_);
    glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferData(GL_ARRAY_BUFFER,1024*sizeof(Vertex),nullptr,GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
    glEnableVertexAttribArray(1);glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(3*sizeof(float)));
    glEnableVertexAttribArray(2);glVertexAttribPointer(2,1,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(7*sizeof(float)));
    glBindVertexArray(0);particles_.reserve(1024);vertices_.reserve(1024);return true;
}
std::uint32_t ParticleRenderer::Random(){randomState_=randomState_*1664525u+1013904223u;return randomState_;}
void ParticleRenderer::SetEffect(int effect){effect_=std::clamp(effect,0,3);spawnAccumulator_=0;if(effect_==0)particles_.clear();}
void ParticleRenderer::Spawn(Vec3 o){
    if(particles_.size()>=1024)return;
    const auto unit=[this](){return static_cast<float>(Random()&0x00ffffffu)/16777215.0f;};
    Particle p;
    if(effect_==1){p.position=o+Vec3{(unit()-.5f)*3.0f,.15f+unit()*.8f,(unit()-.5f)*3.0f};p.velocity={(unit()-.5f)*.35f,.25f+unit()*.55f,(unit()-.5f)*.35f};p.life=p.maxLife=1.2f+unit()*.9f;p.size=5+unit()*5;p.r=.72f;p.g=.68f;p.b=.58f;p.a=.5f;}
    else if(effect_==2){p.position=o+Vec3{(unit()-.5f)*.45f,.5f+unit()*.8f,(unit()-.5f)*.45f};p.velocity={(unit()-.5f)*2.0f,1.0f+unit()*3.0f,(unit()-.5f)*2.0f};p.life=p.maxLife=.25f+unit()*.55f;p.size=4+unit()*4;p.r=1.0f;p.g=.42f+unit()*.45f;p.b=.08f;p.a=1.0f;}
    else if(effect_==3){p.position=o+Vec3{(unit()-.5f)*14.0f,7.0f+unit()*4.0f,(unit()-.5f)*14.0f};p.velocity={(unit()-.5f)*.25f,-7.0f-unit()*4.0f,(unit()-.5f)*.25f};p.life=p.maxLife=1.4f;p.size=3.0f;p.r=.62f;p.g=.78f;p.b=.96f;p.a=.65f;}
    particles_.push_back(p);
}
void ParticleRenderer::UpdateAndRender(float dt,const Mat4& vp,Vec3 origin){
    if(!program_||effect_==0)return;
    dt=std::clamp(std::isfinite(dt)?dt:0.0f,0.0f,.05f);
    const float rate=effect_==1?48.0f:(effect_==2?90.0f:150.0f);
    spawnAccumulator_+=dt*rate;
    int spawnCount=std::min(64,static_cast<int>(spawnAccumulator_));spawnAccumulator_-=static_cast<float>(spawnCount);
    for(int i=0;i<spawnCount;++i)Spawn(origin);
    vertices_.clear();
    for(auto& p:particles_){
        p.life-=dt;if(p.life<=0)continue;
        if(effect_==1)p.velocity.y+=.18f*dt;
        else if(effect_==2)p.velocity.y-=5.5f*dt;
        p.position+=p.velocity*dt;
        const float fade=std::clamp(p.life/p.maxLife,0.0f,1.0f);
        vertices_.push_back({p.position.x,p.position.y,p.position.z,p.r,p.g,p.b,p.a*fade,p.size});
    }
    particles_.erase(std::remove_if(particles_.begin(),particles_.end(),[](const Particle&p){return p.life<=0;}),particles_.end());
    if(vertices_.empty())return;
    glUseProgram(program_);glUniformMatrix4fv(vpLocation_,1,GL_FALSE,vp.m);
    glBindVertexArray(vao_);glBindBuffer(GL_ARRAY_BUFFER,vbo_);
    glBufferSubData(GL_ARRAY_BUFFER,0,static_cast<GLsizeiptr>(vertices_.size()*sizeof(Vertex)),vertices_.data());
    glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);glDepthMask(GL_FALSE);
    glDrawArrays(GL_POINTS,0,static_cast<GLsizei>(vertices_.size()));
    glDepthMask(GL_TRUE);glDisable(GL_BLEND);glBindVertexArray(0);
}
void ParticleRenderer::Shutdown(){
    if(vbo_)glDeleteBuffers(1,&vbo_);if(vao_)glDeleteVertexArrays(1,&vao_);if(program_)glDeleteProgram(program_);
    vbo_=vao_=program_=0;particles_.clear();vertices_.clear();effect_=0;
}
} // namespace aster
