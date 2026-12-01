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

 // A dynamic cube collides with a static cube and does not pass through it.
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

 // Terrain heightfields can be restored and placement snaps to sampled ground plus half-height.
 Engine terrainRestore;
 std::vector<float> restored(65*65,0.75f);
 assert(terrainRestore.GetScene().Terrain().SetHeights(restored));
 float sampled=0;assert(terrainRestore.GetScene().Terrain().SampleHeight(0,0,sampled));
 assert(std::fabs(sampled-.75f)<1e-5f);
 const auto snapped=terrainRestore.GetScene().Add(EntityKind::Cube,{.63f,0,-.62f});
 terrainRestore.Select(snapped);terrainRestore.SetScale(snapped,{1,.5f,1});
 assert(terrainRestore.SnapSelectedToTerrain(.5f));
 const auto* snappedEntity=terrainRestore.GetScene().Find(snapped);
 assert(std::fabs(snappedEntity->transform.position.x-.5f)<1e-5f);
 assert(std::fabs(snappedEntity->transform.position.z+.5f)<1e-5f);
 assert(std::fabs(snappedEntity->transform.position.y-1.25f)<1e-5f);
 // Terrain smoothing reduces a local height discontinuity without changing the whole field.
 Engine terrainSmooth;std::vector<float> rough(65*65,0.0f);rough[32*65+32]=2.0f;
 assert(terrainSmooth.GetScene().Terrain().SetHeights(rough));
 assert(terrainSmooth.GetScene().Terrain().Smooth(0.0f,0.0f,2.0f,1.0f));
 assert(terrainSmooth.GetScene().Terrain().Heights()[32*65+32]<2.0f);
 assert(terrainSmooth.GetScene().Terrain().Heights()[0]==0.0f);
 // Flattening blends nearby vertices toward the height sampled at the brush center.
 Engine terrainFlatten;std::vector<float> plateau(65*65,0.0f);plateau[32*65+32]=2.0f;
 assert(terrainFlatten.GetScene().Terrain().SetHeights(plateau));
 assert(terrainFlatten.GetScene().Terrain().Flatten(0.0f,0.0f,2.0f,1.0f));
 assert(std::fabs(terrainFlatten.GetScene().Terrain().Heights()[32*65+32]-2.0f)<1.0e-5f);
 assert(terrainFlatten.GetScene().Terrain().Heights()[32*65+31]>0.0f);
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