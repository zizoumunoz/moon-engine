#include "GameState.h"

using namespace MoonEngine;
using namespace MoonEngine::Graphics;
using namespace MoonEngine::Input;

void GameState::Initialize()
{
	m_camera.SetPosition({ 0.0f, 1.0f, -3.0f });
	m_camera.SetLookAt({ 0.0f, 0.0f, 0.0f });

	// load model data
	MeshPX mesh = MeshBuilder::CreateOBJPX(L"../../Assets/Models/Trex/trex.obj", 0.5f);
	m_meshBuffer.Initialize(mesh);
	m_meshTextureId = TextureManager::Get()->LoadTexture(L"../../Assets/Models/Trex/trex_diff.png", false);

	// load shader data
	m_transformBuffer.Initialize(sizeof(Math::Matrix4));

	std::filesystem::path shaderFile = L"../../Assets/Shaders/DoTexture.fx";
	m_vertexShader.Initialize<VertexPX>(shaderFile);
	m_pixelShader.Initialize(shaderFile);
	m_sampler.Initialize(Sampler::Filter::Linear, Sampler::AddressMode::Wrap);

	// render target stuff
	const uint32_t size = 4096;
	m_renderTarget.Initialize(size, size, RenderTarget::Format::RGBA_U32);
}
void GameState::Terminate()
{
	m_renderTarget.Terminate();
	m_sampler.Terminate();
	m_pixelShader.Terminate();
	m_vertexShader.Terminate();
	m_transformBuffer.Terminate();
	TextureManager::Get()->ReleaseTexture(m_meshTextureId);
	m_meshBuffer.Terminate();
}

void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);
}
void GameState::Render()
{
	// PRE STEP: do all simple draw renders
	// render simple draw first
	SimpleDraw::AddGroundPlane(10, Colors::White);
	SimpleDraw::Render(m_camera);

	// Step 1: do this
	// begin render (only done once before rendering all other objects)
	m_vertexShader.Bind();
	m_pixelShader.Bind();
	m_transformBuffer.BindVS(0);
	m_sampler.BindPS(0);

	// Step 2: iterate through all objects and do this
	// render the scene
	RenderObject();
	// Step 3: only render the object you are focused on
	  // take a snapshot of an object, scene, multiple objects...
	m_renderTarget.BeginRender();
	RenderObject();
	m_renderTarget.EndRender();
}
void GameState::RenderObject()
{
	// this has to be done for each object individually AFTER the above is setup for everything
	// pre render prep
	//      world Matrix = matRotation * matTranslation
	Math::Matrix4 matWorld = Math::Matrix4::RotationY(m_rotation * Math::Constants::DegToRad) * Math::Matrix4::Translation(m_position);
	Math::Matrix4 matView = m_camera.GetViewMatrix();
	Math::Matrix4 matProj = m_camera.GetProjectionMatrix();
	Math::Matrix4 matFinal = matWorld * matView * matProj;
	Math::Matrix4 wvp = Math::Transpose(matFinal);
	m_transformBuffer.Update(&wvp);
	TextureManager::Get()->BindPS(m_meshTextureId, 0);

	// render this is what actually renders that object
	m_meshBuffer.Render();
}
void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::DragFloat3("MeshPos", &m_position.x, 0.1f);
	ImGui::DragFloat("MeshRot(Deg)", &m_rotation);
	ImGui::Text("RenderTarget");
	ImGui::Image(
		m_renderTarget.GetRawData(),
		{ 128, 128 },
		{ 0, 0 },
		{ 1, 1 },
		{ 1, 1, 1, 1 },
		{ 1, 1, 1, 1 });
	ImGui::End();
}

void GameState::UpdateCamera(float deltaTime)
{
	InputSystem* input = input = InputSystem::Get();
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