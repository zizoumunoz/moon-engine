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
    void RenderScene(const MoonEngine::Graphics::Camera& camera);
    void RenderObject(const MoonEngine::Graphics::MeshBuffer& meshBuffer, MoonEngine::Graphics::TextureId textureId, const MoonEngine::Math::Matrix4& matWorld, const MoonEngine::Graphics::Camera& camera);
    void AddSaturnRings() const;
    void UpdateCamera(float deltaTime);
    void UpdateRenderTargetCamera();
    MoonEngine::Math::Matrix4 GetPlanetWorldMatrix(int planetIndex) const;
    MoonEngine::Math::Matrix4 GetSatelliteWorldMatrix() const;

    MoonEngine::Graphics::Camera m_camera;
    MoonEngine::Graphics::Camera m_renderTargetCamera;
    MoonEngine::Graphics::RenderTarget m_renderTarget;
    int m_selectedPlanet = 2;

    MoonEngine::Graphics::MeshBuffer m_skySphereMeshBuffer;
    MoonEngine::Graphics::TextureId m_skySphereTextureId;

    MoonEngine::Graphics::MeshBuffer m_sunMeshBuffer;
    MoonEngine::Graphics::TextureId m_sunTextureId;

    struct Planet
    {
        MoonEngine::Graphics::MeshBuffer meshBuffer;
        MoonEngine::Graphics::TextureId textureId = 0;
        float distance = 0.0f;
        float orbitSpeed = 0.0f;
        float orbitAngle = 0.0f;
        float spinSpeed = 0.0f;
        float rotation = 0.0f;
    };
    static constexpr int PlanetCount = 9;
    std::array<Planet, PlanetCount> m_planets;

    MoonEngine::Graphics::MeshBuffer m_moonMeshBuffer;
    MoonEngine::Graphics::TextureId m_moonTextureId;
    float m_moonDistance = 0.8f;
    float m_moonOrbitSpeed = 90.0f;
    float m_moonOrbitAngle = 0.0f;

    MoonEngine::Graphics::MeshBuffer m_satelliteMeshBuffer;
    MoonEngine::Graphics::TextureId m_satelliteTextureId;
    float m_satelliteDistance = 8.1f;
    float m_satelliteOrbitSpeed = 18.0f;
    float m_satelliteOrbitAngle = 0.0f;
    float m_satelliteSpinSpeed = 20.0f;
    float m_satelliteSpin = 0.0f;

    MoonEngine::Graphics::ConstantBuffer m_transformBuffer;
    MoonEngine::Graphics::VertexShader m_vertexShader;
    MoonEngine::Graphics::PixelShader m_pixelShader;
    MoonEngine::Graphics::Sampler m_sampler;

    MoonEngine::Math::Vector3 m_sunPosition;
    float m_sunRotation = 0.0f;

    bool m_showRings = true;
    float m_orbitSpeedScale = 1.0f;
    float m_spinSpeedScale = 1.0f;
};
