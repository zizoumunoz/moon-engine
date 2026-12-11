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
	void UpdateCamera(float deltaTime);

	MoonEngine::Graphics::Camera m_camera;
};