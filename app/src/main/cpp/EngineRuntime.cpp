#include "aster/EngineRuntime.hpp"
#include <utility>
#include <sstream>
#include <cctype>
namespace aster{
Mat4 Mat4::Identity(){Mat4 r{};r.m[0]=r.m[5]=r.m[10]=r.m[15]=1;return r;}
Mat4 Mat4::Perspective(float f,float a,float n,float z){Mat4 r{};float q=1/std::tan(f*.5f);r.m[0]=q/a;r.m[5]=q;r.m[10]=(z+n)/(n-z);r.m[11]=-1;r.m[14]=2*z*n/(n-z);return r;}
Mat4 Mat4::LookAt(Vec3 e,Vec3 c,Vec3 up){Vec3 f=(c-e).Normalized(),s=Vec3::Cross(f,up).Normalized(),u=Vec3::Cross(s,f);Mat4 r=Identity();r.m[0]=s.x;r.m[4]=s.y;r.m[8]=s.z;r.m[1]=u.x;r.m[5]=u.y;r.m[9]=u.z;r.m[2]=-f.x;r.m[6]=-f.y;r.m[10]=-f.z;r.m[12]=-Vec3::Dot(s,e);r.m[13]=-Vec3::Dot(u,e);r.m[14]=Vec3::Dot(f,e);return r;}
Mat4 Mat4::Translation(Vec3 p){Mat4 r=Identity();r.m[12]=p.x;r.m[13]=p.y;r.m[14]=p.z;return r;}
Mat4 Mat4::Scale(Vec3 s){Mat4 r=Identity();r.m[0]=s.x;r.m[5]=s.y;r.m[10]=s.z;return r;}
Mat4 Mat4::RotationX(float a){Mat4 r=Identity();float c=std::cos(a),s=std::sin(a);r.m[5]=c;r.m[6]=s;r.m[9]=-s;r.m[10]=c;return r;}
Mat4 Mat4::RotationY(float a){Mat4 r=Identity();float c=std::cos(a),s=std::sin(a);r.m[0]=c;r.m[2]=-s;r.m[8]=s;r.m[10]=c;return r;}
Mat4 Mat4::RotationZ(float a){Mat4 r=Identity();float c=std::cos(a),s=std::sin(a);r.m[0]=c;r.m[1]=s;r.m[4]=-s;r.m[5]=c;return r;}
Mat4 operator*(const Mat4&a,const Mat4&b){Mat4 r{};for(int c=0;c<4;c++)for(int y=0;y<4;y++)for(int k=0;k<4;k++)r.m[c*4+y]+=a.m[k*4+y]*b.m[c*4+k];return r;}

TerrainHeightfield::TerrainHeightfield(std::uint32_t columns,std::uint32_t rows,float width,float depth)
 :columns_(std::max<std::uint32_t>(2,columns)),rows_(std::max<std::uint32_t>(2,rows)),width_(std::max(0.1f,width)),depth_(std::max(0.1f,depth)),heights_(static_cast<std::size_t>(columns_)*rows_,0.0f),normals_(heights_.size(),Vec3{0,1,0}){}
bool TerrainHeightfield::SetSize(float width,float depth){
 if(!std::isfinite(width)||!std::isfinite(depth))return false;
 width=std::max(0.1f,std::fabs(width));depth=std::max(0.1f,std::fabs(depth));
 if(std::fabs(width-width_)<1e-4f&&std::fabs(depth-depth_)<1e-4f)return false;
 width_=width;depth_=depth;RebuildNormals();++revision_;return true;
}
bool TerrainHeightfield::SetHeights(const std::vector<float>& values){
 if(values.size()!=heights_.size())return false;
 for(float v:values)if(!std::isfinite(v)||std::fabs(v)>10000.0f)return false;
 heights_=values;RebuildNormals();++revision_;return true;
}
bool TerrainHeightfield::SampleHeight(float worldX,float worldZ,float& height)const{
 if(!std::isfinite(worldX)||!std::isfinite(worldZ))return false;
 const float gx=(worldX/width_+0.5f)*static_cast<float>(columns_-1),gz=(worldZ/depth_+0.5f)*static_cast<float>(rows_-1);
 if(gx<0.0f||gz<0.0f||gx>static_cast<float>(columns_-1)||gz>static_cast<float>(rows_-1))return false;
 const auto x0=static_cast<std::uint32_t>(std::floor(gx)),z0=static_cast<std::uint32_t>(std::floor(gz)),x1=std::min(x0+1,columns_-1),z1=std::min(z0+1,rows_-1);
 const float tx=gx-x0,tz=gz-z0,a=heights_[Index(x0,z0)]*(1-tx)+heights_[Index(x1,z0)]*tx,b=heights_[Index(x0,z1)]*(1-tx)+heights_[Index(x1,z1)]*tx;
 height=a*(1-tz)+b*tz;return std::isfinite(height);
}
bool TerrainHeightfield::Sculpt(float worldX,float worldZ,float radius,float strength){
 if(!std::isfinite(worldX)||!std::isfinite(worldZ)||!std::isfinite(radius)||!std::isfinite(strength)||radius<=0||strength==0)return false;
 const float sx=width_/(columns_-1),sz=depth_/(rows_-1);
 const int x0=std::max(0,static_cast<int>(std::floor(((worldX-radius)/width_+0.5f)*(columns_-1)))),x1=std::min(static_cast<int>(columns_)-1,static_cast<int>(std::ceil(((worldX+radius)/width_+0.5f)*(columns_-1))));
 const int z0=std::max(0,static_cast<int>(std::floor(((worldZ-radius)/depth_+0.5f)*(rows_-1)))),z1=std::min(static_cast<int>(rows_)-1,static_cast<int>(std::ceil(((worldZ+radius)/depth_+0.5f)*(rows_-1))));
 bool changed=false;
 for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
  const float px=-width_*0.5f+x*sx,pz=-depth_*0.5f+z*sz,dist=std::sqrt((px-worldX)*(px-worldX)+(pz-worldZ)*(pz-worldZ));
  if(dist>radius)continue;const float t=std::clamp(dist/radius,0.0f,1.0f),falloff=1.0f-t*t*(3.0f-2.0f*t);
  heights_[Index(static_cast<std::uint32_t>(x),static_cast<std::uint32_t>(z))]+=strength*falloff;changed=true;
 }
 if(changed){RebuildNormals();++revision_;}return changed;
}
bool TerrainHeightfield::Smooth(float worldX,float worldZ,float radius,float strength){
 if(!std::isfinite(worldX)||!std::isfinite(worldZ)||!std::isfinite(radius)||!std::isfinite(strength)||radius<=0.0f||strength<=0.0f)return false;
 const auto original=heights_;const float sx=width_/(columns_-1),sz=depth_/(rows_-1);
 const int x0=std::max(0,static_cast<int>(std::floor(((worldX-radius)/width_+0.5f)*(columns_-1)))),x1=std::min(static_cast<int>(columns_)-1,static_cast<int>(std::ceil(((worldX+radius)/width_+0.5f)*(columns_-1))));
 const int z0=std::max(0,static_cast<int>(std::floor(((worldZ-radius)/depth_+0.5f)*(rows_-1)))),z1=std::min(static_cast<int>(rows_)-1,static_cast<int>(std::ceil(((worldZ+radius)/depth_+0.5f)*(rows_-1))));
 const float blend=std::clamp(strength,0.0f,1.0f);bool changed=false;
 for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
  const float px=-width_*0.5f+x*sx,pz=-depth_*0.5f+z*sz,dist=std::sqrt((px-worldX)*(px-worldX)+(pz-worldZ)*(pz-worldZ));
  if(dist>radius)continue;
  float sum=0.0f;int count=0;
  for(int dz=-1;dz<=1;++dz)for(int dx=-1;dx<=1;++dx){const int nx=x+dx,nz=z+dz;if(nx<0||nz<0||nx>=static_cast<int>(columns_)||nz>=static_cast<int>(rows_))continue;sum+=original[Index(static_cast<std::uint32_t>(nx),static_cast<std::uint32_t>(nz))];++count;}
  if(count==0)continue;
  const float t=dist/radius,falloff=1.0f-t*t*(3.0f-2.0f*t);
  const auto index=Index(static_cast<std::uint32_t>(x),static_cast<std::uint32_t>(z));
  const float next=original[index]+(sum/static_cast<float>(count)-original[index])*blend*falloff;
  if(std::fabs(next-heights_[index])>1.0e-6f){heights_[index]=next;changed=true;}
 }
 if(changed){RebuildNormals();++revision_;}return changed;
}
bool TerrainHeightfield::Flatten(float worldX,float worldZ,float radius,float strength){
 if(!std::isfinite(worldX)||!std::isfinite(worldZ)||!std::isfinite(radius)||!std::isfinite(strength)||radius<=0.0f||strength<=0.0f)return false;
 float target=0.0f;if(!SampleHeight(worldX,worldZ,target))return false;
 const float sx=width_/(columns_-1),sz=depth_/(rows_-1),blend=std::clamp(strength,0.0f,1.0f);
 const int x0=std::max(0,static_cast<int>(std::floor(((worldX-radius)/width_+0.5f)*(columns_-1)))),x1=std::min(static_cast<int>(columns_)-1,static_cast<int>(std::ceil(((worldX+radius)/width_+0.5f)*(columns_-1))));
 const int z0=std::max(0,static_cast<int>(std::floor(((worldZ-radius)/depth_+0.5f)*(rows_-1)))),z1=std::min(static_cast<int>(rows_)-1,static_cast<int>(std::ceil(((worldZ+radius)/depth_+0.5f)*(rows_-1))));
 bool changed=false;
 for(int z=z0;z<=z1;++z)for(int x=x0;x<=x1;++x){
  const float px=-width_*0.5f+x*sx,pz=-depth_*0.5f+z*sz,dist=std::sqrt((px-worldX)*(px-worldX)+(pz-worldZ)*(pz-worldZ));
  if(dist>radius)continue;
  const float t=dist/radius,falloff=1.0f-t*t*(3.0f-2.0f*t);
  const auto index=Index(static_cast<std::uint32_t>(x),static_cast<std::uint32_t>(z));
  const float next=heights_[index]+(target-heights_[index])*blend*falloff;
  if(std::fabs(next-heights_[index])>1.0e-6f){heights_[index]=next;changed=true;}
 }
 if(changed){RebuildNormals();++revision_;}return changed;
}
void TerrainHeightfield::RebuildNormals(){
 const float sx=width_/(columns_-1),sz=depth_/(rows_-1);
 for(std::uint32_t z=0;z<rows_;++z)for(std::uint32_t x=0;x<columns_;++x){
  const auto xl=x?x-1:x,xr=std::min(x+1,columns_-1),zd=z?z-1:z,zu=std::min(z+1,rows_-1);
  const float dx=(heights_[Index(xr,z)]-heights_[Index(xl,z)])/((xr-xl)*sx>0?(xr-xl)*sx:sx),dz=(heights_[Index(x,zu)]-heights_[Index(x,zd)])/((zu-zd)*sz>0?(zu-zd)*sz:sz);
  normals_[Index(x,z)]=Vec3{-dx,1,-dz}.Normalized();
 }
}
void TerrainHeightfield::BuildMesh(std::vector<TerrainVertex>&vertices,std::vector<std::uint32_t>&indices)const{
 vertices.clear();indices.clear();vertices.reserve(heights_.size());indices.reserve(static_cast<std::size_t>(columns_-1)*(rows_-1)*6);
 for(std::uint32_t z=0;z<rows_;++z)for(std::uint32_t x=0;x<columns_;++x){const float u=static_cast<float>(x)/(columns_-1),v=static_cast<float>(z)/(rows_-1);vertices.push_back({{-width_*0.5f+u*width_,heights_[Index(x,z)],-depth_*0.5f+v*depth_},normals_[Index(x,z)],u,v});}
 for(std::uint32_t z=0;z<rows_-1;++z)for(std::uint32_t x=0;x<columns_-1;++x){const auto a=static_cast<std::uint32_t>(Index(x,z)),b=static_cast<std::uint32_t>(Index(x+1,z)),c=static_cast<std::uint32_t>(Index(x,z+1)),d=static_cast<std::uint32_t>(Index(x+1,z+1));indices.insert(indices.end(),{a,c,b,b,c,d});}
}
EntityId Scene::Add(EntityKind k,Vec3 p){
 Entity e{};e.id=nextId_++;e.kind=k;e.transform.position=p;
 if(k==EntityKind::Light||k==EntityKind::Camera){e.body.isStatic=true;e.body.useGravity=false;}
 entities_.push_back(e);return e.id;
}
bool Scene::Remove(EntityId id){auto i=std::find_if(entities_.begin(),entities_.end(),[&](const Entity&e){return e.id==id;});if(i==entities_.end())return false;entities_.erase(i);return true;}
Entity* Scene::Find(EntityId id){for(auto& e:entities_)if(e.id==id)return &e;return nullptr;}
const Entity* Scene::Find(EntityId id)const{for(const auto&e:entities_)if(e.id==id)return &e;return nullptr;}
std::uint32_t AssetRegistry::Register(std::string n,std::string t){auto i=records_.find(n);if(i!=records_.end())return i->second.id;auto id=next_++;records_.emplace(n,AssetRecord{id,std::move(n),std::move(t)});return id;}
const AssetRecord* AssetRegistry::Find(const std::string&n)const{auto i=records_.find(n);return i==records_.end()?nullptr:&i->second;}
bool PhysicsWorld::IsBody(const Entity&e){return e.kind==EntityKind::Cube||e.kind==EntityKind::Sphere;}
Vec3 PhysicsWorld::HalfExtents(const Entity&e){
 return {std::max(.025f,std::fabs(e.transform.scale.x)),
         std::max(.025f,std::fabs(e.transform.scale.y)),
         std::max(.025f,std::fabs(e.transform.scale.z))};
}
void PhysicsWorld::ResolveGround(Entity&e,const TerrainHeightfield& terrain){
 if(!IsBody(e))return;
 const Vec3 half=HalfExtents(e);
 float groundHeight=0.0f;
 const bool overTerrain=terrain.SampleHeight(e.transform.position.x,e.transform.position.z,groundHeight);
 const float bottom=e.transform.position.y-half.y;
 if(overTerrain&&bottom<groundHeight){
  e.transform.position.y=groundHeight+half.y;
  if(e.body.velocity.y<0.0f)e.body.velocity.y=-e.body.velocity.y*e.body.restitution;
  if(std::fabs(e.body.velocity.y)<0.12f)e.body.velocity.y=0.0f;
  const float damping=std::clamp(1.0f-e.body.friction*0.08f,0.0f,1.0f);
  e.body.velocity.x*=damping;e.body.velocity.z*=damping;
  e.body.grounded=true;
 }else e.body.grounded=false;
}
void PhysicsWorld::ResolvePair(Entity&a,Entity&b){
 if(!IsBody(a)||!IsBody(b))return;
 const Vec3 ha=HalfExtents(a),hb=HalfExtents(b);
 if(a.kind==EntityKind::Sphere&&b.kind==EntityKind::Sphere){
  const Vec3 delta=b.transform.position-a.transform.position;const float ra=std::max({ha.x,ha.y,ha.z}),rb=std::max({hb.x,hb.y,hb.z});
  const float distance=std::sqrt(Vec3::Dot(delta,delta)),penetration=ra+rb-distance;if(penetration<=0)return;
  const Vec3 normal=distance>1e-6f?delta*(1.0f/distance):Vec3{0,1,0};
  const float ia=a.body.isStatic?0.0f:1.0f/std::max(a.body.mass,.001f),ib=b.body.isStatic?0.0f:1.0f/std::max(b.body.mass,.001f),sum=ia+ib;if(sum<=0)return;
  const Vec3 correction=normal*(std::max(0.0f,penetration-.001f)*.85f/sum);
  if(ia>0)a.transform.position+=correction*(-ia);if(ib>0)b.transform.position+=correction*ib;
  const float vn=Vec3::Dot(b.body.velocity-a.body.velocity,normal);
  if(vn<0){const float j=-(1.0f+std::min(a.body.restitution,b.body.restitution))*vn/sum;const Vec3 impulse=normal*j;if(ia>0)a.body.velocity+=impulse*(-ia);if(ib>0)b.body.velocity+=impulse*ib;}
  return;
 }
 if(a.kind==EntityKind::Sphere||b.kind==EntityKind::Sphere){
  Entity& sphere=a.kind==EntityKind::Sphere?a:b;Entity& box=a.kind==EntityKind::Sphere?b:a;
  const Vec3 hs=HalfExtents(sphere),hb2=HalfExtents(box),center=sphere.transform.position;
  const Vec3 closest={std::clamp(center.x,box.transform.position.x-hb2.x,box.transform.position.x+hb2.x),std::clamp(center.y,box.transform.position.y-hb2.y,box.transform.position.y+hb2.y),std::clamp(center.z,box.transform.position.z-hb2.z,box.transform.position.z+hb2.z)};
  const Vec3 delta=center-closest;const float d2=Vec3::Dot(delta,delta),radius=std::max({hs.x,hs.y,hs.z});if(d2>=radius*radius)return;
  const float distance=std::sqrt(std::max(d2,1e-10f));const Vec3 normal=d2>1e-10f?delta*(1.0f/distance):Vec3{0,1,0};
  const float is=sphere.body.isStatic?0.0f:1.0f/std::max(sphere.body.mass,.001f),ib=box.body.isStatic?0.0f:1.0f/std::max(box.body.mass,.001f),sum=is+ib;if(sum<=0)return;
  const Vec3 correction=normal*(std::max(0.0f,radius-distance-.001f)*.85f/sum);
  if(is>0)sphere.transform.position+=correction*is;if(ib>0)box.transform.position+=correction*(-ib);
  const float vn=Vec3::Dot(sphere.body.velocity-box.body.velocity,normal);
  if(vn<0){const float j=-(1.0f+std::min(sphere.body.restitution,box.body.restitution))*vn/sum;const Vec3 impulse=normal*j;if(is>0)sphere.body.velocity+=impulse*is;if(ib>0)box.body.velocity+=impulse*(-ib);}
  return;
 }
 const Vec3 delta=b.transform.position-a.transform.position;
 const Vec3 overlap={ha.x+hb.x-std::fabs(delta.x),ha.y+hb.y-std::fabs(delta.y),ha.z+hb.z-std::fabs(delta.z)};
 if(overlap.x<=0.0f||overlap.y<=0.0f||overlap.z<=0.0f)return;
 const float invA=a.body.isStatic?0.0f:1.0f/std::max(a.body.mass,0.001f);
 const float invB=b.body.isStatic?0.0f:1.0f/std::max(b.body.mass,0.001f);
 const float invSum=invA+invB;if(invSum<=0.0f)return;
 Vec3 normal{};float penetration=overlap.x;
 if(overlap.y<penetration){penetration=overlap.y;normal={0,delta.y>=0?1.0f:-1.0f,0};}
 else normal={delta.x>=0?1.0f:-1.0f,0,0};
 if(overlap.z<penetration){penetration=overlap.z;normal={0,0,delta.z>=0?1.0f:-1.0f};}
 constexpr float slop=0.001f;constexpr float correction=0.82f;
 const Vec3 correctionVector=normal*(std::max(penetration-slop,0.0f)*correction/invSum);
 if(invA>0.0f)a.transform.position+=correctionVector*(-invA);
 if(invB>0.0f)b.transform.position+=correctionVector*invB;
 const Vec3 relative=b.body.velocity-a.body.velocity;
 const float alongNormal=Vec3::Dot(relative,normal);
 if(alongNormal>=0.0f)return;
 const float restitution=std::min(a.body.restitution,b.body.restitution);
 const float impulseMagnitude=-(1.0f+restitution)*alongNormal/invSum;
 const Vec3 impulse=normal*impulseMagnitude;
 if(invA>0.0f)a.body.velocity+=impulse*(-invA);
 if(invB>0.0f)b.body.velocity+=impulse*invB;
 const Vec3 tangentVelocity=relative-normal*alongNormal;
 const Vec3 tangent=tangentVelocity.Normalized();
 if(Vec3::Dot(tangent,tangent)>0.5f){
  float jt=-Vec3::Dot(relative,tangent)/invSum;
  const float mu=std::sqrt(std::max(0.0f,a.body.friction*b.body.friction));
  jt=std::clamp(jt,-impulseMagnitude*mu,impulseMagnitude*mu);
  const Vec3 frictionImpulse=tangent*jt;
  if(invA>0.0f)a.body.velocity+=frictionImpulse*(-invA);
  if(invB>0.0f)b.body.velocity+=frictionImpulse*invB;
 }
}
void PhysicsWorld::Step(Scene&s,float dt){
 if(!(dt>0.0f)||!std::isfinite(dt))return;
 auto& entities=s.Entities();
 for(auto&e:entities){
  if(!IsBody(e)||e.body.isStatic)continue;
  e.body.grounded=false;
  if(e.body.useGravity)e.body.velocity.y-=9.81f*dt;
  e.transform.position+=e.body.velocity*dt;
  ResolveGround(e,s.Terrain());
 }
 for(std::size_t i=0;i<entities.size();++i)
  for(std::size_t j=i+1;j<entities.size();++j)
   ResolvePair(entities[i],entities[j]);
 for(auto&e:entities)if(IsBody(e)&&!e.body.isStatic)ResolveGround(e,s.Terrain());
}
void Engine::Start(){
 if(running_)return;
 startState_.clear();
 for(const auto&e:scene_.Entities())startState_.emplace(e.id,StartState{e.transform,e.body.velocity});
 running_=true;accumulator_=0;frames_=0;
 assets_.Register("Cube_Mesh","Mesh");assets_.Register("Default_Lit","Material");
}
void Engine::Stop(){
 if(!running_)return;
 running_=false;accumulator_=0;
 for(auto&e:scene_.Entities()){
  auto i=startState_.find(e.id);
  if(i!=startState_.end()){e.transform=i->second.transform;e.body.velocity=i->second.velocity;e.body.grounded=false;}
 }
 startState_.clear();
}
void Engine::Tick(double d){
 if(!running_)return;if(!std::isfinite(d)||d<0)d=0;
 const float frameDt=static_cast<float>(std::clamp(d,0.0,0.1));
 if(frameDt>0.0f)RunScripts(frameDt);
 accumulator_+=std::min(d,.25);
 int steps=0;constexpr int maxSubsteps=8;
 while(accumulator_>=fixedStep_&&steps<maxSubsteps){
  FixedUpdate(static_cast<float>(fixedStep_));accumulator_-=fixedStep_;++steps;
 }
 if(steps==maxSubsteps)accumulator_=std::min(accumulator_,fixedStep_);
 ++frames_;
}
void Engine::SetScript(EntityId id,const std::string& source){if(auto*e=scene_.Find(id))e->script=source;}
void Engine::RunScripts(float dt){
 for(auto&e:scene_.Entities()){
  if(e.script.empty())continue;
  std::istringstream lines(e.script);std::string line;
  while(std::getline(lines,line)){
   const auto comment=line.find("//");if(comment!=std::string::npos)line.erase(comment);
   const auto hash=line.find('#');if(hash!=std::string::npos)line.erase(hash);
   const auto open=line.find('('),close=line.find(')',open==std::string::npos?0:open);
   if(open==std::string::npos||close==std::string::npos)continue;
   std::string command=line.substr(0,open);command.erase(std::remove_if(command.begin(),command.end(),[](unsigned char ch){return std::isspace(ch)||ch==';';}),command.end());
   std::string args=line.substr(open+1,close-open-1);std::replace(args.begin(),args.end(),',',' ');
   std::istringstream values(args);float x=0,y=0,z=0;if(!(values>>x>>y>>z)||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z))continue;
   if(command=="move"||command=="translate")e.transform.position+=Vec3{x,y,z}*dt;
   else if(command=="rotate")e.transform.rotation+=Vec3{x,y,z}*dt;
   else if(command=="set_position")e.transform.position={x,y,z};
   else if(command=="set_scale")e.transform.scale={std::max(.05f,x),std::max(.05f,y),std::max(.05f,z)};
   else if(command=="set_velocity"&&!e.body.isStatic)e.body.velocity={x,y,z};
  }
 }
}
void Engine::FixedUpdate(float dt){physics_.Step(scene_,dt);if(thirdPerson_){if(auto*p=scene_.Find(thirdPersonTarget_)){const Vec3 desired=p->transform.position+Vec3{0,1.25f,0};cameraTarget_=cameraTarget_+(desired-cameraTarget_)*std::clamp(dt*9.0f,0.0f,1.0f);cameraDistance_=std::clamp(cameraDistance_,3.2f,8.0f);cameraPitch_=std::clamp(cameraPitch_,0.08f,0.72f);}else thirdPerson_=false;}}
Vec3 Engine::CameraPosition()const{float cp=std::cos(cameraPitch_);return cameraTarget_+Vec3{std::sin(cameraYaw_)*cp,std::sin(cameraPitch_),std::cos(cameraYaw_)*cp}*cameraDistance_;}
void Engine::Orbit(float dx,float dy){cameraYaw_-=dx*.008f;cameraPitch_=std::clamp(cameraPitch_+dy*.008f,-1.35f,1.35f);}
void Engine::Pan(float dx,float dy){Vec3 forward=(cameraTarget_-CameraPosition()).Normalized();Vec3 right=Vec3::Cross(forward,{0,1,0}).Normalized();Vec3 up=Vec3::Cross(right,forward).Normalized();float s=cameraDistance_*.0018f;cameraTarget_+=right*(-dx*s)+up*(dy*s);}
void Engine::Zoom(float factor){if(factor>0&&std::isfinite(factor))cameraDistance_=std::clamp(cameraDistance_*factor,1.5f,35.0f);}
void Engine::DragSelected(float dx,float dy){auto*e=scene_.Find(selected_);if(!e)return;Vec3 f=(cameraTarget_-CameraPosition()).Normalized();Vec3 r=Vec3::Cross(f,{0,1,0}).Normalized();Vec3 u=Vec3::Cross(r,f).Normalized();float s=cameraDistance_*.002f;e->transform.position+=r*(dx*s)+u*(-dy*s);cameraTarget_+=r*(dx*s)+u*(-dy*s);}
void Engine::DragSelectedAxis(int axis,float amount){auto*e=scene_.Find(selected_);if(!e||!std::isfinite(amount))return;if(axis==1)e->transform.position.x+=amount;else if(axis==2)e->transform.position.y+=amount;else if(axis==3)e->transform.position.z+=amount;}
void Engine::SetStatic(EntityId id,bool value){if(auto*e=scene_.Find(id)){e->body.isStatic=value;if(value)e->body.velocity={};}}
void Engine::SetVelocity(EntityId id,Vec3 v){if(auto*e=scene_.Find(id);e&&!e->body.isStatic)e->body.velocity=v;}
Vec3 Engine::Velocity(EntityId id)const{const auto*e=scene_.Find(id);return e?e->body.velocity:Vec3{};}
void Engine::PlayMove(float forward,float strafe,float dt){
 if(!running_||!std::isfinite(dt)||dt<=0)return;
 Entity* player=scene_.Find(selected_);
 if(!player||!(player->kind==EntityKind::Cube||player->kind==EntityKind::Sphere)){
  auto& all=scene_.Entities();auto it=std::find_if(all.begin(),all.end(),[](const Entity&e){return (e.kind==EntityKind::Cube||e.kind==EntityKind::Sphere)&&!e.body.isStatic;});
  if(it==all.end())return;player=&*it;selected_=player->id;
 }
 const float len=std::sqrt(forward*forward+strafe*strafe);if(len>1){forward/=len;strafe/=len;}
 const float speed=4.5f;const Vec3 f{std::sin(cameraYaw_),0,-std::cos(cameraYaw_)},r{std::cos(cameraYaw_),0,std::sin(cameraYaw_)};
 player->body.velocity.x=(f.x*forward+r.x*strafe)*speed;player->body.velocity.z=(f.z*forward+r.z*strafe)*speed;if(thirdPerson_&&thirdPersonTarget_==player->id)cameraTarget_=player->transform.position+Vec3{0,1.15f,0};
}
void Engine::PlayLook(float dx,float dy){if(running_){Orbit(dx,dy);if(thirdPerson_)cameraPitch_=std::clamp(cameraPitch_,0.08f,0.72f);}}
void Engine::SetThirdPerson(EntityId id,bool enabled){thirdPerson_=enabled&&id!=0&&scene_.Find(id)!=nullptr;thirdPersonTarget_=thirdPerson_?id:0;if(thirdPerson_){const auto*p=scene_.Find(id);cameraTarget_=p->transform.position+Vec3{0,1.25f,0};cameraDistance_=5.2f;cameraPitch_=0.28f;}}
void Engine::SetPosition(EntityId id,Vec3 p){if(auto*e=scene_.Find(id))e->transform.position=p;}
bool Engine::SnapSelectedToTerrain(float gridSize){
 auto* e=scene_.Find(selected_);if(!e||!std::isfinite(gridSize)||gridSize<0.0f)return false;
 auto snap=[gridSize](float v){return gridSize>0.0001f?std::round(v/gridSize)*gridSize:v;};
 e->transform.position.x=snap(e->transform.position.x);
 e->transform.position.z=snap(e->transform.position.z);
 float ground=0.0f;if(scene_.Terrain().SampleHeight(e->transform.position.x,e->transform.position.z,ground)){
  const float half=std::max(0.05f,std::fabs(e->transform.scale.y));
  e->transform.position.y=ground+half;
 }
 return true;
}
void Engine::SetScale(EntityId id,Vec3 s){
 if(auto*e=scene_.Find(id)){
  auto safe=[](float v,float previous){if(!std::isfinite(v))return previous;const float sign=std::signbit(v)?-1.0f:1.0f;return sign*std::max(0.001f,std::fabs(v));};
  e->transform.scale={safe(s.x,e->transform.scale.x),safe(s.y,e->transform.scale.y),safe(s.z,e->transform.scale.z)};
 }
}
}
