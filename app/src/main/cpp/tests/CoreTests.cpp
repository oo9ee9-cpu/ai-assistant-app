#include "aster/EngineRuntime.hpp"
#include <cassert>
#include <cmath>
using namespace aster;
static void Step(Engine&e,int frames){for(int i=0;i<frames;++i)e.Tick(1.0/60.0);}
int main(){
 Engine e;
 const auto floor=e.GetScene().Add(EntityKind::Cube,{0,-1,0});
 e.SetScale(floor,{8,1,8});e.SetStatic(floor,true);
 const auto falling=e.GetScene().Add(EntityKind::Cube,{0,4,0});
 e.Start();Step(e,120);
 const Entity* landed=e.GetScene().Find(falling);
 assert(landed->transform.position.y>=0.99f&&landed->transform.position.y<=1.02f);
 assert(std::fabs(landed->body.velocity.y)<0.2f);
 const float beforeStop=landed->transform.position.y;
 e.Stop();assert(!e.IsRunning());
 assert(std::fabs(e.GetScene().Find(falling)->transform.position.y-4.0f)<1e-5f);
 assert(beforeStop<4.0f);


 // Editable terrain heightfield drives the same surface used by rigid-body collision.
 Engine terrainEngine;auto& terrain=terrainEngine.GetScene().Terrain();float initialHeight=9.0f;
 assert(terrain.SampleHeight(0,0,initialHeight)&&std::fabs(initialHeight)<1e-5f);
 assert(terrain.Sculpt(0,0,3.0f,2.0f));float raised=0;
 assert(terrain.SampleHeight(0,0,raised)&&std::fabs(raised-2.0f)<1e-4f);
 assert(terrain.Normals().size()==static_cast<std::size_t>(terrain.Columns())*terrain.Rows());
 const auto normalIndex=static_cast<std::size_t>(terrain.Rows()/2)*terrain.Columns()+terrain.Columns()/2+1;
 const Vec3 terrainNormal=terrain.Normals()[normalIndex];
 assert(std::fabs(Vec3::Dot(terrainNormal,terrainNormal)-1.0f)<1e-4f&&terrainNormal.y>0&&terrainNormal.y<1);
 std::vector<TerrainVertex> terrainVertices;std::vector<std::uint32_t> terrainIndices;terrain.BuildMesh(terrainVertices,terrainIndices);
 assert(terrainVertices.size()==static_cast<std::size_t>(terrain.Columns())*terrain.Rows());
 assert(terrainIndices.size()==static_cast<std::size_t>(terrain.Columns()-1)*(terrain.Rows()-1)*6);
 const auto terrainCube=terrainEngine.GetScene().Add(EntityKind::Cube,{0,5,0});
 terrainEngine.Start();Step(terrainEngine,180);const auto* terrainLanded=terrainEngine.GetScene().Find(terrainCube);
 assert(terrainLanded&&terrainLanded->body.grounded&&terrainLanded->transform.position.y>=2.99f&&terrainLanded->transform.position.y<=3.02f);
 terrainEngine.Stop();
\n // A dynamic cube collides with a static cube and does not pass through it.
 Engine collision;
 const auto wall=collision.GetScene().Add(EntityKind::Cube,{0,1,0});
 collision.SetStatic(wall,true);
 const auto mover=collision.GetScene().Add(EntityKind::Cube,{-2,1,0});
 collision.SetVelocity(mover,{5,0,0});
 collision.Start();Step(collision,60);
 const Entity* moving=collision.GetScene().Find(mover);
 assert(moving->transform.position.x<=-0.98f);
 assert(moving->body.velocity.x<0.1f);
 collision.Stop();
 assert(std::fabs(collision.GetScene().Find(mover)->transform.position.x+2.0f)<1e-5f);

 // Sphere contacts use spherical radii rather than overlapping cube bounds.
 Engine sphereCollision;auto& contactScene=sphereCollision.GetScene();
 auto s1=contactScene.Add(EntityKind::Sphere,{0,3,0});auto s2=contactScene.Add(EntityKind::Sphere,{0.5f,3,0});
 sphereCollision.SetStatic(s1,true);sphereCollision.Start();sphereCollision.Tick(1.0/60.0);
 const auto* left=contactScene.Find(s1);const auto* right=contactScene.Find(s2);
 assert(left&&right);const Vec3 separation=right->transform.position-left->transform.position;
 assert(std::sqrt(Vec3::Dot(separation,separation))>1.0f);
 sphereCollision.Stop();

 // Removing an entity updates the scene and cannot remove an unknown ID.
 Engine removal;const auto removable=removal.GetScene().Add(EntityKind::Cube,{0,0,0});
 assert(removal.GetScene().Remove(removable));assert(removal.GetScene().Find(removable)==nullptr);
 assert(!removal.GetScene().Remove(removable));

 // Full XYZ rotation matrices remain finite and preserve orthogonal unit axes.
 const Vec3 rx=Vec3{0,1,0};
 const Mat4 rotX=Mat4::RotationX(1.57079632679f),rotY=Mat4::RotationY(1.57079632679f),rotZ=Mat4::RotationZ(1.57079632679f);
 assert(std::fabs(rotX.m[5])<1e-5f&&std::fabs(rotX.m[6]-1.0f)<1e-5f);
 assert(std::fabs(rotY.m[0])<1e-5f&&std::fabs(rotY.m[8]-1.0f)<1e-5f);
 assert(std::fabs(rotZ.m[0])<1e-5f&&std::fabs(rotZ.m[1]-1.0f)<1e-5f);
 (void)rx;
 // Existing runtime and axis drag behavior remain intact.
 Engine input;const auto id=input.GetScene().Add(EntityKind::Cube,{0,1,0});
 input.Select(id);input.SetPosition(id,{1,2,3});input.SetScale(id,{2,2,2});
 input.DragSelectedAxis(1,1.25f);auto*p=input.GetScene().Find(id);
 assert(std::fabs(p->transform.position.x-2.25f)<1e-5f);
 input.DragSelectedAxis(2,-.5f);assert(std::fabs(p->transform.position.y-1.5f)<1e-5f);
 input.DragSelectedAxis(3,2.0f);assert(std::fabs(p->transform.position.z-5.0f)<1e-5f);
 input.Start();input.Tick(1.0/30.0);assert(input.FrameCount()==1);input.Stop();

 // Sphere entities participate in the same dynamic-body simulation.
 Engine sphereScene;
 const auto sphereFloor=sphereScene.GetScene().Add(EntityKind::Cube,{0,-1,0});
 sphereScene.SetScale(sphereFloor,{6,1,6});sphereScene.SetStatic(sphereFloor,true);
 const auto sphere=sphereScene.GetScene().Add(EntityKind::Sphere,{0,3,0});
 sphereScene.Start();Step(sphereScene,90);
 const Entity* sphereBody=sphereScene.GetScene().Find(sphere);
 assert(sphereBody&&sphereBody->kind==EntityKind::Sphere);
 assert(sphereBody->transform.position.y>=0.95f);
 sphereScene.Stop();

 // Scene-owned directional lighting is available to the renderer and starts with safe defaults.
 Engine lighting;
 const DirectionalLight& light=lighting.GetScene().Directional();
 assert(light.directionToLight.y>0.0f&&std::fabs(light.intensity-1.15f)<1e-5f);
 assert(light.ambientIntensity>0.0f&&light.color.x>0.0f);

 // Editor placement confirmation keeps the chosen transform and freezes physics.
 Engine placement;
 const auto placed=placement.GetScene().Add(EntityKind::Cube,{1,2,3});
 placement.SetPosition(placed,{1.5f,4.0f,-2.0f});
 placement.SetStatic(placed,true);
 placement.SetVelocity(placed,{0,0,0});
 const auto* placedEntity=placement.GetScene().Find(placed);
 assert(placedEntity&&placedEntity->body.isStatic);
 assert(std::fabs(placedEntity->transform.position.x-1.5f)<1e-5f);
 assert(std::fabs(placedEntity->transform.position.y-4.0f)<1e-5f);
 assert(std::fabs(placedEntity->transform.position.z+2.0f)<1e-5f);

 // Physics parameters are retained on the selected entity.
 Engine properties;
 const auto body=properties.GetScene().Add(EntityKind::Sphere,{1,2,3});
 properties.SetStatic(body,true);
 auto* bodyData=properties.GetScene().Find(body);
 bodyData->body.mass=3.5f;bodyData->body.friction=.42f;bodyData->body.restitution=.3f;bodyData->body.useGravity=false;
 assert(bodyData->body.isStatic&&std::fabs(bodyData->body.mass-3.5f)<1e-5f);
 assert(std::fabs(bodyData->body.friction-.42f)<1e-5f&&std::fabs(bodyData->body.restitution-.3f)<1e-5f);
 assert(!bodyData->body.useGravity);
}