#pragma once
#include "aster/IRenderer.hpp"
#include "aster/EngineRuntime.hpp"
#include "aster/AssetPipeline.hpp"
#include "aster/OpenGLES3Assets.hpp"
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>
namespace aster{
class OpenGLES3Renderer final:public IRenderer{
public:
 OpenGLES3Renderer(const Scene*s,Engine*e):scene_(s),engine_(e){}
 void Initialize()override;void Resize(int,int)override;void RenderFrame()override;void Shutdown()override;
 int PickGizmoAxis(float,float)const;int PickEntity(float,float)const;void DragGizmoAxis(int,float,float);
 bool ImportModel(const std::string&,EntityId,bool,std::string&);bool UpdateBrush(float screenX,float screenY,float radius,bool raise);bool SculptTerrain(float screenX,float screenY,float strength);bool SmoothTerrainAtScreen(float screenX,float screenY,float strength);bool FlattenTerrainAtScreen(float screenX,float screenY,float strength);bool SetMaterialTextures(EntityId,const std::string&,const std::string&,const std::string&,const std::string&,const std::string&,std::string&);void SetMaterialTiling(EntityId,float);void SetAtmosphere(Vec3 skyColor,float fogDensity);
private:
 struct GpuPrimitive{unsigned int vao{0},vbo{0},ebo{0};int indexCount{0},materialIndex{-1};};
 struct GpuModel{EntityId entityId{0};std::vector<GpuPrimitive> primitives;OpenGLES3Assets assets;std::vector<ImportedMaterial> materials;};
 void DrawLines(const Mat4&);Mat4 ViewProjection()const;bool ScreenToTerrain(float,float,Vec3&)const;void SetBrushPreview(float,float,float,bool);bool SculptAtScreen(float,float,float);
 const Scene*scene_;Engine*engine_;Vec3 skyColor_{0.34f,0.52f,0.68f};float fogDensity_{0.012f};EntityId worldGroundEntity_{0};int width_{1},height_{1};
 unsigned int program_{0},lineProgram_{0},vao_{0},vbo_{0},sphereVao_{0},sphereVbo_{0};unsigned int terrainVao_{0},terrainVbo_{0},terrainEbo_{0};std::uint64_t terrainRevision_{0};int terrainIndexCount_{0};Vec3 brushPosition_{};float brushRadius_{2.0f};bool brushVisible_{false},brushRaise_{true};
 int sphereVertexCount_{0};
 int mvp_{-1},model_{-1},lineMvp_{-1},lightDirection_{-1},lightColor_{-1},lightIntensity_{-1},ambientColor_{-1},ambientIntensity_{-1},baseColor_{-1},baseTexture_{-1},hasTexture_{-1},metallic_{-1},roughness_{-1},selected_{-1},normalTexture_{-1},roughTexture_{-1},aoTexture_{-1},heightTexture_{-1},hasNormal_{-1},hasRough_{-1},hasAo_{-1},hasHeight_{-1},tiling_{-1};
 struct PbrSet{unsigned int albedo{0},normal{0},roughness{0},ao{0},height{0};float tiling{1.0f};};std::unordered_map<EntityId,PbrSet> pbr_;std::vector<std::unique_ptr<GpuModel>> imported_;
};
}