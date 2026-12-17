#include "GameState.h"

#include <random>

using namespace MoonEngine;
using namespace MoonEngine::Graphics;
using namespace MoonEngine::Input;

namespace
{
	MeshPX CreatePlanetMesh(float radius)
	{
		MeshPX mesh = MeshBuilder::CreateSpherePX(60, 60, radius);
		for (VertexPX& vertex : mesh.vertices)
		{
			vertex.uvCoord.x = 1.0f - vertex.uvCoord.x;
		}
		return mesh;
	}

	void AddOrbitRing(const Math::Vector3& center, float radius, uint32_t slices, const Color& color)
	{
		const float step = Math::Constants::TwoPi / static_cast<float>(slices);
		for (uint32_t s = 0; s < slices; ++s)
		{
			const float rot0 = static_cast<float>(s) * step;
			const float rot1 = static_cast<float>(s + 1) * step;
			const Math::Vector3 v0 = center + Math::Vector3(radius * sin(rot0), 0.0f, radius * cos(rot0));
			const Math::Vector3 v1 = center + Math::Vector3(radius * sin(rot1), 0.0f, radius * cos(rot1));
			SimpleDraw::AddLine(v0, v1, color);
		}
	}

	float WrapAngle(float degrees)
	{
		if (degrees >= 360.0f)
		{
			degrees -= 360.0f;
		}
		else if (degrees < 0.0f)
		{
			degrees += 360.0f;
		}
		return degrees;
	}

	struct PlanetInfo
	{
		const char* name;
		const wchar_t* texturePath;
		float radius;
		float distance;
		float orbitSpeed;
		float spinSpeed;
	};
	constexpr PlanetInfo g_planetInfo[] =
	{
		{ "Mercury",	L"planets/mercury.jpg",		0.20f,	2.5f,	48.0f,	10.0f },
		{ "Venus",		L"planets/venus.jpg",		0.35f,	3.8f,	35.0f,	-5.0f },
		{ "Earth",		L"planets/earth/earth.jpg",	0.37f,	5.3f,	30.0f,	60.0f },
		{ "Mars",		L"planets/mars.jpg",		0.25f,	6.8f,	24.0f,	58.0f },
		{ "Jupiter",	L"planets/jupiter.jpg",		0.80f,	9.5f,	13.0f,	145.0f },
		{ "Saturn",		L"planets/saturn.jpg",		0.70f,	12.5f,	10.0f,	135.0f },
		{ "Uranus",		L"planets/uranus.jpg",		0.50f,	15.0f,	7.0f,	-85.0f },
		{ "Neptune",	L"planets/neptune.jpg",		0.50f,	17.5f,	5.5f,	90.0f },
		{ "Pluto",		L"planets/pluto.jpg",		0.15f,	19.5f,	4.5f,	-10.0f }
	};
	constexpr int g_earthIndex = 2;
	constexpr int g_saturnIndex = 5;
	constexpr int g_satelliteFocusIndex = static_cast<int>(std::size(g_planetInfo));
	constexpr float g_satelliteFocusRadius = 0.4f;
}

void GameState::Initialize()
{
	m_camera.SetPosition({ 0.0f, 20.0f, -32.0f });
	m_camera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	m_renderTargetCamera.SetAspectRatio(1.0f);
	m_renderTarget.Initialize(512, 512, RenderTarget::Format::RGBA_U8);

	MeshPX skySphereMesh = MeshBuilder::CreateSkySpherePX(60, 60, 1000.0f);
	m_skySphereMeshBuffer.Initialize(skySphereMesh);
	m_skySphereTextureId = TextureManager::Get()->LoadTexture(L"skysphere/space.jpg");

	MeshPX sunMesh = CreatePlanetMesh(1.0f);
	m_sunMeshBuffer.Initialize(sunMesh);
	m_sunTextureId = TextureManager::Get()->LoadTexture(L"planets/sun.jpg");

	static_assert(std::size(g_planetInfo) == PlanetCount, "GameState: planet info count must match PlanetCount");

	std::random_device randomDevice;
	std::mt19937 randomEngine(randomDevice());
	std::uniform_real_distribution<float> randomAngle(0.0f, 360.0f);

	for (int i = 0; i < PlanetCount; ++i)
	{
		const PlanetInfo& info = g_planetInfo[i];
		Planet& planet = m_planets[i];

		MeshPX planetMesh = CreatePlanetMesh(info.radius);
		planet.meshBuffer.Initialize(planetMesh);
		planet.textureId = TextureManager::Get()->LoadTexture(info.texturePath);
		planet.distance = info.distance;
		planet.orbitSpeed = info.orbitSpeed;
		planet.orbitAngle = randomAngle(randomEngine);
		planet.spinSpeed = info.spinSpeed;
	}

	MeshPX moonMesh = CreatePlanetMesh(0.1f);
	m_moonMeshBuffer.Initialize(moonMesh);
	m_moonTextureId = TextureManager::Get()->LoadTexture(L"planets/pluto.jpg");
	m_moonOrbitAngle = randomAngle(randomEngine);

	MeshPX satelliteMesh = MeshBuilder::CreateOBJPX(L"../../Assets/Models/Asteroid/Satellite.obj", 0.08f);
	for (VertexPX& vertex : satelliteMesh.vertices)
	{
		vertex.uvCoord.y = 1.0f - vertex.uvCoord.y;
	}
	m_satelliteMeshBuffer.Initialize(satelliteMesh);
	m_satelliteTextureId = TextureManager::Get()->LoadTexture(L"satellite_BaseColor.jpg");
	m_satelliteOrbitAngle = randomAngle(randomEngine);

	m_transformBuffer.Initialize(sizeof(Math::Matrix4));

	std::filesystem::path shaderFile = L"../../Assets/Shaders/DoTexture.fx";
	m_vertexShader.Initialize<VertexPX>(shaderFile);
	m_pixelShader.Initialize(shaderFile);
	m_sampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);

	UpdateRenderTargetCamera();
}
void GameState::Terminate()
{
	m_renderTarget.Terminate();
	m_sampler.Terminate();
	m_pixelShader.Terminate();
	m_vertexShader.Terminate();
	m_transformBuffer.Terminate();
	TextureManager::Get()->ReleaseTexture(m_satelliteTextureId);
	m_satelliteMeshBuffer.Terminate();
	TextureManager::Get()->ReleaseTexture(m_moonTextureId);
	m_moonMeshBuffer.Terminate();
	for (Planet& planet : m_planets)
	{
		TextureManager::Get()->ReleaseTexture(planet.textureId);
		planet.meshBuffer.Terminate();
	}
	TextureManager::Get()->ReleaseTexture(m_sunTextureId);
	m_sunMeshBuffer.Terminate();
	TextureManager::Get()->ReleaseTexture(m_skySphereTextureId);
	m_skySphereMeshBuffer.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);

	const float orbitDeltaTime = deltaTime * m_orbitSpeedScale;
	const float spinDeltaTime = deltaTime * m_spinSpeedScale;
	for (Planet& planet : m_planets)
	{
		planet.orbitAngle = WrapAngle(planet.orbitAngle + planet.orbitSpeed * orbitDeltaTime);
		planet.rotation = WrapAngle(planet.rotation + planet.spinSpeed * spinDeltaTime);
	}

	m_moonOrbitAngle = WrapAngle(m_moonOrbitAngle + m_moonOrbitSpeed * orbitDeltaTime);
	m_satelliteOrbitAngle = WrapAngle(m_satelliteOrbitAngle + m_satelliteOrbitSpeed * orbitDeltaTime);
	m_satelliteSpin = WrapAngle(m_satelliteSpin + m_satelliteSpinSpeed * deltaTime);

	UpdateRenderTargetCamera();
}
void GameState::Render()
{
	if (m_showRings)
	{
		const Math::Vector3 earthPosition = Math::GetTranslation(GetPlanetWorldMatrix(g_earthIndex));
		for (const Planet& planet : m_planets)
		{
			SimpleDraw::AddGroundCircle(100, planet.distance, Colors::Gray);
		}
		AddOrbitRing(earthPosition, m_moonDistance, 40, Colors::DarkGray);
		SimpleDraw::AddGroundCircle(100, m_satelliteDistance, Colors::DimGray);
	}
	AddSaturnRings();
	SimpleDraw::Render(m_camera);
	RenderScene(m_camera);

	m_renderTarget.BeginRender();
	AddSaturnRings();
	SimpleDraw::Render(m_renderTargetCamera);
	RenderScene(m_renderTargetCamera);
	m_renderTarget.EndRender();
}
void GameState::RenderScene(const Camera& camera)
{
	m_vertexShader.Bind();
	m_pixelShader.Bind();
	m_transformBuffer.BindVS(0);
	m_sampler.BindPS(0);

	Math::Matrix4 matSkySphere = Math::Matrix4::Translation(camera.GetPosition());
	RenderObject(m_skySphereMeshBuffer, m_skySphereTextureId, matSkySphere, camera);

	Math::Matrix4 matSun = Math::Matrix4::RotationY(m_sunRotation * Math::Constants::DegToRad) * Math::Matrix4::Translation(m_sunPosition);
	RenderObject(m_sunMeshBuffer, m_sunTextureId, matSun, camera);

	for (int i = 0; i < PlanetCount; ++i)
	{
		RenderObject(m_planets[i].meshBuffer, m_planets[i].textureId, GetPlanetWorldMatrix(i), camera);
	}

	const Math::Vector3 earthPosition = Math::GetTranslation(GetPlanetWorldMatrix(g_earthIndex));
	Math::Matrix4 matMoonDistance = Math::Matrix4::Translation(m_moonDistance, 0.0f, 0.0f);
	Math::Matrix4 matMoonOrbit = Math::Matrix4::RotationY(-m_moonOrbitAngle * Math::Constants::DegToRad);
	Math::Matrix4 matMoon = matMoonDistance * matMoonOrbit * Math::Matrix4::Translation(earthPosition);
	RenderObject(m_moonMeshBuffer, m_moonTextureId, matMoon, camera);

	RenderObject(m_satelliteMeshBuffer, m_satelliteTextureId, GetSatelliteWorldMatrix(), camera);
}
void GameState::AddSaturnRings() const
{
	const Math::Vector3 saturnPosition = Math::GetTranslation(GetPlanetWorldMatrix(g_saturnIndex));
	const float saturnRadius = g_planetInfo[g_saturnIndex].radius;
	AddOrbitRing(saturnPosition, saturnRadius * 1.3f, 60, Colors::Wheat);
	AddOrbitRing(saturnPosition, saturnRadius * 1.55f, 60, Colors::Tan);
	AddOrbitRing(saturnPosition, saturnRadius * 1.8f, 60, Colors::BurlyWood);
}
void GameState::UpdateRenderTargetCamera()
{
	const bool focusSatellite = (m_selectedPlanet == g_satelliteFocusIndex);
	const Math::Vector3 target = Math::GetTranslation(focusSatellite ? GetSatelliteWorldMatrix() : GetPlanetWorldMatrix(m_selectedPlanet));
	const float radius = focusSatellite ? g_satelliteFocusRadius : g_planetInfo[m_selectedPlanet].radius;
	m_renderTargetCamera.SetPosition(target + Math::Vector3(0.0f, radius * 1.5f, -radius * 4.0f));
	m_renderTargetCamera.SetLookAt(target);
}
Math::Matrix4 GameState::GetSatelliteWorldMatrix() const
{
	const float satelliteSpin = m_satelliteSpin * Math::Constants::DegToRad;
	Math::Matrix4 matSatelliteSpin = Math::Matrix4::RotationX(satelliteSpin) * Math::Matrix4::RotationY(satelliteSpin * 0.5f);
	Math::Matrix4 matSatelliteDistance = Math::Matrix4::Translation(m_satelliteDistance, 0.0f, 0.0f);
	Math::Matrix4 matSatelliteOrbit = Math::Matrix4::RotationY(-m_satelliteOrbitAngle * Math::Constants::DegToRad);
	return matSatelliteSpin * matSatelliteDistance * matSatelliteOrbit;
}
Math::Matrix4 GameState::GetPlanetWorldMatrix(int planetIndex) const
{
	const Planet& planet = m_planets[planetIndex];
	Math::Matrix4 matSpin = Math::Matrix4::RotationY(-planet.rotation * Math::Constants::DegToRad);
	Math::Matrix4 matDistance = Math::Matrix4::Translation(planet.distance, 0.0f, 0.0f);
	Math::Matrix4 matOrbit = Math::Matrix4::RotationY(-planet.orbitAngle * Math::Constants::DegToRad);
	return matSpin * matDistance * matOrbit;
}
void GameState::RenderObject(const MeshBuffer& meshBuffer, TextureId textureId, const Math::Matrix4& matWorld, const Camera& camera)
{
	Math::Matrix4 matView = camera.GetViewMatrix();
	Math::Matrix4 matProj = camera.GetProjectionMatrix();
	Math::Matrix4 matFinal = matWorld * matView * matProj;
	Math::Matrix4 wvp = Math::Transpose(matFinal);
	m_transformBuffer.Update(&wvp);
	TextureManager::Get()->BindPS(textureId, 0);

	meshBuffer.Render();
}
void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	if (ImGui::Button(m_showRings ? "Hide Rings" : "Show Rings"))
	{
		m_showRings = !m_showRings;
	}
	ImGui::SliderFloat("OrbitSpeed", &m_orbitSpeedScale, 0.0f, 5.0f);
	ImGui::SliderFloat("SpinSpeed", &m_spinSpeedScale, 0.0f, 5.0f);
	ImGui::Combo("Focus", &m_selectedPlanet,
		[](void*, int index, const char** outText)
		{
			*outText = (index == g_satelliteFocusIndex) ? "Satellite" : g_planetInfo[index].name;
			return true;
		},
		nullptr, g_satelliteFocusIndex + 1);
	ImGui::Image(m_renderTarget.GetRawData(), { 256, 256 });
	ImGui::DragFloat3("SunPos", &m_sunPosition.x, 0.1f);
	ImGui::DragFloat("SunRot(Deg)", &m_sunRotation);
	for (int i = 0; i < PlanetCount; ++i)
	{
		Planet& planet = m_planets[i];
		if (ImGui::CollapsingHeader(g_planetInfo[i].name))
		{
			ImGui::PushID(i);
			ImGui::DragFloat("Distance", &planet.distance, 0.1f, 0.0f, 100.0f);
			ImGui::DragFloat("OrbitSpeed(Deg/s)", &planet.orbitSpeed, 0.1f);
			ImGui::DragFloat("SpinSpeed(Deg/s)", &planet.spinSpeed, 0.1f);
			ImGui::PopID();
		}
	}
	if (ImGui::CollapsingHeader("Moon"))
	{
		ImGui::DragFloat("MoonDistance", &m_moonDistance, 0.01f, 0.0f, 10.0f);
		ImGui::DragFloat("MoonOrbitSpeed(Deg/s)", &m_moonOrbitSpeed, 0.1f);
	}
	if (ImGui::CollapsingHeader("Satellite"))
	{
		ImGui::DragFloat("SatelliteDistance", &m_satelliteDistance, 0.1f, 0.0f, 100.0f);
		ImGui::DragFloat("SatelliteOrbitSpeed(Deg/s)", &m_satelliteOrbitSpeed, 0.1f);
		ImGui::DragFloat("SatelliteSpinSpeed(Deg/s)", &m_satelliteSpinSpeed, 0.1f);
	}
	ImGui::End();
}

void GameState::UpdateCamera(float deltaTime)
{
	InputSystem* input = InputSystem::Get();
	const float moveSpeed = (input->IsKeyDown(KeyCode::LSHIFT)) ? 10.0f : 1.0f;
	const float turnSpeed = 1.0f;

	if (input->IsKeyDown(KeyCode::W))
	{
		m_camera.Walk(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::S))
	{
		m_camera.Walk(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::D))
	{
		m_camera.Strafe(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::A))
	{
		m_camera.Strafe(-moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::E))
	{
		m_camera.Rise(moveSpeed * deltaTime);
	}
	if (input->IsKeyDown(KeyCode::Q))
	{
		m_camera.Rise(-moveSpeed * deltaTime);
	}
	if (input->IsMouseDown(MouseButton::RBUTTON))
	{
		m_camera.Yaw(input->GetMouseMoveX() * turnSpeed * deltaTime);
		m_camera.Pitch(input->GetMouseMoveY() * turnSpeed * deltaTime);
	}
}
