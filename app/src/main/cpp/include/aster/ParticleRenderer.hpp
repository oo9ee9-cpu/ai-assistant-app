#pragma once
#include "aster/EngineRuntime.hpp"
#include <GLES3/gl3.h>
#include <cstdint>
#include <vector>
namespace aster {
class ParticleRenderer {
public:
    ParticleRenderer() = default;
    ~ParticleRenderer();
    ParticleRenderer(const ParticleRenderer&) = delete;
    ParticleRenderer& operator=(const ParticleRenderer&) = delete;
    bool Initialize();
    void SetEffect(int effect);
    void UpdateAndRender(float dt, const Mat4& viewProjection, Vec3 origin);
    void Shutdown();
private:
    struct Particle { Vec3 position, velocity; float life{0}, maxLife{1}, size{5}; float r{1},g{1},b{1},a{1}; };
    struct Vertex { float x,y,z,r,g,b,a,size; };
    void Spawn(Vec3 origin);
    std::uint32_t Random();
    GLuint program_{0}, vao_{0}, vbo_{0};
    GLint vpLocation_{-1};
    int effect_{0};
    float spawnAccumulator_{0};
    std::uint32_t randomState_{0xA57E1234u};
    std::vector<Particle> particles_;
    std::vector<Vertex> vertices_;
};
} // namespace aster
