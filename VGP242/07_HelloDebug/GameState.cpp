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
{
}
void GameState::Update(float deltaTime)
{
    UpdateCamera(deltaTime);
}
void GameState::Render()
{
}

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