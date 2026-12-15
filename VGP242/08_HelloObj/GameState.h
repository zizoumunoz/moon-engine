#pragma once

#include <MoonEngine/Inc/MoonEngine.h>

class GameState : public MoonEngine::AppState
{
public:
    void Initialize() override;
    void Terminate() override;
    void Update(float deltaTime) override;
    void Render() override;
    void DebugUI() override;

private:
    void RenderObject();
    void UpdateCamera(float deltaTime);

    MoonEngine::Graphics::Camera m_camera;

    // object data
    MoonEngine::Graphics::MeshBuffer m_meshBuffer; // what are we going to render
    MoonEngine::Graphics::TextureId m_meshTextureId; // what id of texture are we using

    // shader data
    MoonEngine::Graphics::ConstantBuffer m_transformBuffer; // position data sent to gpu
    MoonEngine::Graphics::VertexShader m_vertexShader; // what vertex function are we using ("VS" in .fx file)
    MoonEngine::Graphics::PixelShader m_pixelShader; // what pixel functio are we using
    MoonEngine::Graphics::Sampler m_sampler;        // how do we read pixel data from a texture

    // extra info
    MoonEngine::Math::Vector3 m_position;   // positiojn of the mesh
    float m_rotation = 0.0f;        // rotation of the mesh around the y axis
    // render target
    MoonEngine::Graphics::RenderTarget m_renderTarget;
};
