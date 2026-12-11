#include "GameState.h"

using namespace MoonEngine;
using namespace MoonEngine::Graphics;
using namespace MoonEngine::Input;

void GameState::Initialize()
{
	m_camera.SetPosition({ 0.0f, 1.0f, -3.0f });
	m_camera.SetLookAt({ 0.0f, 0.0f, 0.0f });
}
void GameState::Terminate()
{}
void GameState::Update(float deltaTime)
{
	UpdateCamera(deltaTime);
}
void GameState::Render()
{}

bool g_myBool = false;
int g_myInt = 0;
float g_myFloat = 0.0f;
Math::Vector3 g_myVec3 = Math::Vector3::Zero;
Color g_myColor = Colors::White;

enum class Shape
{
	None,
	AABB,
	AABBFilled,
	Sphere,
	GroundPlane,
	GroundCircle,
	Transform
};
const char* g_shapeNames[] =
{
	"None",
	"AABB",
	"AABBFilled",
	"Sphere",
	"GroundPlane",
	"GroundCircle",
	"Transform"
};
Shape g_currentShape = Shape::None;
float g_groundPlanSize = 10.0f;
void GameState::DebugUI()
{
	ImGui::Begin("Debug", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
	ImGui::Checkbox("MyBool", &g_myBool);
	ImGui::DragInt("MyInt", &g_myInt);
	ImGui::DragFloat("MyFloat", &g_myFloat);
	ImGui::DragFloat3("MyVector3", &g_myVec3.x);
	ImGui::ColorEdit4("MyColor", &g_myColor.r);

	int currentShape = (int)g_currentShape;
	if (ImGui::Combo("Shape", &currentShape, g_shapeNames, std::size(g_shapeNames)))
	{
		g_currentShape = (Shape)currentShape;
	}
	if (g_currentShape == Shape::GroundPlane)
	{
		ImGui::DragFloat("PlaneSize", &g_groundPlanSize, 1.0f, 1.0f, 100.0f);
	}
	ImGui::End();

	switch (g_currentShape)
	{
	case Shape::None:
		break;
	case Shape::AABB:
	{
		SimpleDraw::AddAABB({ -2.0f, -2.0f, -2.0f }, { 2.0f, 2.0f, 2.0f }, Colors::Red);
	}
	break;
	case Shape::AABBFilled:
	{
		SimpleDraw::AddFilledAABB({ -2.0f, -2.0f, -2.0f }, { 2.0f, 2.0f, 2.0f }, Colors::Green);
	}
	break;
	case Shape::Sphere:
	{
		SimpleDraw::AddSphere(30, 30, 1.0f, Colors::Teal);
	}
	break;
	case Shape::GroundPlane:
	{
		SimpleDraw::AddGroundPlane(g_groundPlanSize, Colors::White);
	}
	break;
	case Shape::GroundCircle:
	{
		SimpleDraw::AddGroundCircle(30, 1.0f, Colors::Yellow);
	}
	break;
	case Shape::Transform:
	{
		SimpleDraw::AddTransform(Math::Matrix4::Identity);
	}
	break;
	}

	SimpleDraw::Render(m_camera);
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