#include "Precompiled.h"
#include "SimpleDraw.h"

#include "Camera.h"
#include "ConstantBuffer.h"
#include "MeshBuffer.h"
#include "PixelShader.h"
#include "VertexShader.h"
#include "VertexTypes.h"
#include "BlendState.h"

using namespace MoonEngine;
using namespace MoonEngine::Graphics;

namespace
{
	class SimpleDrawImpl
	{
	public:
		void Initialize(uint32_t maxVertexCount);
		void Terminate();

		void AddLine(const Math::Vector3& v0, const Math::Vector3& v1, const Color& color);
		void AddFace(const Math::Vector3& v0, const Math::Vector3& v1, const Math::Vector3& v2, const Color& color);
		void Render(const Camera& camera);
	private:
		VertexShader m_vertexShader;
		PixelShader m_pixelShader;
		ConstantBuffer m_constantBuffer;
		MeshBuffer m_meshBuffer;
		BlendState m_blendState;

		std::unique_ptr<VertexPC[]> m_lineVertices;
		std::unique_ptr<VertexPC[]> m_faceVertices;
		uint32_t m_lineVertexCount = 0;
		uint32_t m_faceVertexCount = 0;
		uint32_t m_maxVertexCount = 0;
	};

	void SimpleDrawImpl::Initialize(uint32_t maxVertexCount)
	{
		std::filesystem::path shaderPath = L"../../Assets/Shaders/DoTransform.fx";
		m_vertexShader.Initialize<VertexPC>(shaderPath);
		m_pixelShader.Initialize(shaderPath);
		m_constantBuffer.Initialize(sizeof(Math::Matrix4));
		m_meshBuffer.Initialize(nullptr, sizeof(VertexPC), maxVertexCount);
		m_blendState.Initialize(BlendState::Mode::AlphaBlend);

		m_lineVertices = std::make_unique<VertexPC[]>(maxVertexCount);
		m_faceVertices = std::make_unique<VertexPC[]>(maxVertexCount);
		m_lineVertexCount = 0;
		m_faceVertexCount = 0;
		m_maxVertexCount = maxVertexCount;
	}
	void SimpleDrawImpl::Terminate()
	{
		m_blendState.Terminate();
		m_faceVertices.reset();
		m_lineVertices.reset();
		m_meshBuffer.Terminate();
		m_constantBuffer.Terminate();
		m_pixelShader.Terminate();
		m_vertexShader.Terminate();
	}
	void SimpleDrawImpl::AddLine(const Math::Vector3& v0, const Math::Vector3& v1, const Color& color)
	{
		if (m_lineVertexCount + 2 <= m_maxVertexCount)
		{
			m_lineVertices[m_lineVertexCount++] = { v0, color };
			m_lineVertices[m_lineVertexCount++] = { v1, color };
		}
	}
	void SimpleDrawImpl::AddFace(const Math::Vector3& v0, const Math::Vector3& v1, const Math::Vector3& v2, const Color& color)
	{
		if (m_faceVertexCount + 3 <= m_maxVertexCount)
		{
			m_faceVertices[m_faceVertexCount++] = { v0, color };
			m_faceVertices[m_faceVertexCount++] = { v1, color };
			m_faceVertices[m_faceVertexCount++] = { v2, color };
		}
	}

	void SimpleDrawImpl::Render(const Camera& camera)
	{
		const Math::Matrix4 matView = camera.GetViewMatrix();
		const Math::Matrix4 matProj = camera.GetProjectionMatrix();
		const Math::Matrix4 wvp = Math::Transpose(matView * matProj);

		m_constantBuffer.Update(&wvp);
		m_constantBuffer.BindVS(0);

		m_vertexShader.Bind();
		m_pixelShader.Bind();

		m_blendState.Set();

		m_meshBuffer.SetTopology(MeshBuffer::Topology::Triangles);
		m_meshBuffer.Update(m_faceVertices.get(), m_faceVertexCount);
		m_meshBuffer.Render();

		m_meshBuffer.SetTopology(MeshBuffer::Topology::Lines);
		m_meshBuffer.Update(m_lineVertices.get(), m_lineVertexCount);
		m_meshBuffer.Render();

		m_lineVertexCount = 0;
		m_faceVertexCount = 0;

		BlendState::ClearState();
	}

	std::unique_ptr<SimpleDrawImpl> s_instance;
}
void SimpleDraw::StaticInitialize(uint32_t maxVertexCount)
{
	s_instance = std::make_unique<SimpleDrawImpl>();
	s_instance->Initialize(maxVertexCount);
}
void SimpleDraw::StaticTerminate()
{
	if (s_instance != nullptr)
	{
		s_instance->Terminate();
		s_instance.reset();
	}
}
void SimpleDraw::AddLine(const Math::Vector3& v0, const Math::Vector3& v1, const Color& color)
{
	s_instance->AddLine(v0, v1, color);
}

void SimpleDraw::AddFace(const Math::Vector3& v0, const Math::Vector3& v1, const Math::Vector3& v2, const Color& color)
{
	s_instance->AddFace(v0, v1, v2, color);
}
void SimpleDraw::AddAABB(const Math::Vector3& min, const Math::Vector3& max, const Color& color)
{
	AddAABB(min.x, min.y, min.z, max.x, max.y, max.z, color);
}

void SimpleDraw::AddAABB(float minX, float minY, float minZ, float maxX, float maxY, float maxZ, const Color& color)
{
	const Math::Vector3 trf = { maxX, maxY, minZ };
	const Math::Vector3 brf = { maxX, minY, minZ };
	const Math::Vector3 tlf = { minX, maxY, minZ };
	const Math::Vector3 blf = { minX, minY, minZ };

	const Math::Vector3 trb = { maxX, maxY, maxZ };
	const Math::Vector3 brb = { maxX, minY, maxZ };
	const Math::Vector3 tlb = { minX, maxY, maxZ };
	const Math::Vector3 blb = { minX, minY, maxZ };

	// front
	AddLine(trf, brf, color);
	AddLine(brf, blf, color);
	AddLine(blf, tlf, color);

	// front
	AddLine(trf, brf, color);
	AddLine(brf, blf, color);
	AddLine(blf, tlf, color);
	AddLine(tlf, trf, color);

	// back
	AddLine(trb, brb, color);
	AddLine(brb, blb, color);
	AddLine(blb, tlb, color);
	AddLine(tlb, trb, color);

	// top
	AddLine(tlf, tlb, color);
	AddLine(trf, trb, color);

	// bottom
	AddLine(blf, blb, color);
	AddLine(brf, brb, color);
}

void SimpleDraw::AddFilledAABB(const Math::Vector3& min, const Math::Vector3& max, const Color& color)
{
	AddFilledAABB(min.x, min.y, min.z, max.x, max.y, max.z, color);
}
void SimpleDraw::AddFilledAABB(float minX, float minY, float minZ, float maxX, float maxY, float maxZ, const Color& color)
{
	const Math::Vector3 trf = { maxX, maxY, minZ };
	const Math::Vector3 brf = { maxX, minY, minZ };
	const Math::Vector3 tlf = { minX, maxY, minZ };
	const Math::Vector3 blf = { minX, minY, minZ };

	const Math::Vector3 trb = { maxX, maxY, maxZ };
	const Math::Vector3 brb = { maxX, minY, maxZ };
	const Math::Vector3 tlb = { minX, maxY, maxZ };
	const Math::Vector3 blb = { minX, minY, maxZ };

	// front
	AddFace(trf, brf, blf, color);
	AddFace(trf, blf, tlf, color);

	// back
	AddFace(trb, tlb, blb, color);
	AddFace(trb, blb, brb, color);

	// top
	AddFace(trb, trf, tlf, color);
	AddFace(trb, tlf, tlb, color);

	// bottom
	AddFace(brb, blf, brf, color);
	AddFace(brb, blb, blf, color);

	//right
	AddFace(trb, brb, brf, color);
	AddFace(trb, brf, trf, color);

	// left
	AddFace(tlb, blf, blb, color);
	AddFace(tlb, tlf, blf, color);
}

void SimpleDraw::AddSphere(uint32_t slices, uint32_t rings, float radius, const Color& color, const Math::Vector3& origin)
{
	Math::Vector3 v0 = Math::Vector3::Zero;
	Math::Vector3 v1 = Math::Vector3::Zero;

	const float vertRotation = (Math::Constants::TwoPi / static_cast<float>(rings - 1));
	const float horzRotation = (Math::Constants::TwoPi / static_cast<float>(slices - 1));
	for (uint32_t r = 0; r < rings; ++r)
	{
		float phi0 = static_cast<float>(r) * vertRotation;
		Math::Vector3 v0 = Math::Vector3::Zero;
		Math::Vector3 v1 = Math::Vector3::Zero;

		const float vertRotation = (Math::Constants::TwoPi / static_cast<float>(rings - 1));
		const float horzRotation = (Math::Constants::TwoPi / static_cast<float>(slices - 1));
		for (uint32_t r = 0; r < rings; ++r)
		{
			float phi0 = static_cast<float>(r) * vertRotation;
			float phi1 = static_cast<float>(r + 1) * vertRotation;
			for (uint32_t s = 0; s < slices; ++s)
			{
				float rot0 = static_cast<float>(s) * horzRotation;
				float rot1 = static_cast<float>(s + 1) * horzRotation;

				v0 = {
					radius * sin(rot0) * sin(phi0),
					radius * cos(phi0),
					radius * cos(rot0) * sin(phi0)
				};
				v1 = {
					radius * sin(rot1) * sin(phi0),
					radius * cos(phi0),
					radius * cos(rot1) * sin(phi0)
				};
				AddLine(v0, v1, color);

				v1 = {
					radius * sin(rot0) * sin(phi1),
					radius * cos(phi1),
					radius * cos(rot0) * sin(phi1)
				};
				AddLine(v0, v1, color);

				v1 = {
					radius * sin(rot0) * sin(phi1),
					radius * cos(phi1),
					radius * cos(rot0) * sin(phi1)
				};
				AddLine(v0, v1, color);
			}
		}
	}
}

void SimpleDraw::AddGroundPlane(float size, const Color& color)
{
	const float hs = size * 0.5f;
	const uint32_t iSize = static_cast<uint32_t>(size);
	for (uint32_t i = 0; i <= iSize; ++i)
	{
		AddLine({ i - hs, 0.0f, -hs }, { i - hs, 0.0f, hs }, color);
		AddLine({ -hs, 0.0f, i - hs }, { hs, 0.0f, i - hs }, color);
	}
}
void SimpleDraw::AddGroundCircle(uint32_t slices, float radius, const Color& color, const Math::Vector3& origin)
{
	Math::Vector3 v0 = Math::Vector3::Zero;
	Math::Vector3 v1 = Math::Vector3::Zero;
	float horzRotation = (Math::Constants::TwoPi / static_cast<float>(slices - 1));
	for (uint32_t s = 0; s < slices; ++s)
	{
		float rot0 = static_cast<float>(s) * horzRotation;
		float rot1 = static_cast<float>(s + 1) * horzRotation;

		v0 = {
	radius * sin(rot0),
	0.0f,
	radius * cos(rot0)
		};
		v1 = {
			radius * sin(rot1),
			0.0f,
			radius * cos(rot1)
		};
		AddLine(v0, v1, color);
	}
}
void SimpleDraw::AddTransform(const Math::Matrix4& matrix)
{
	const Math::Vector3 right = Math::GetRight(matrix);
	const Math::Vector3 up = Math::GetUp(matrix);
	const Math::Vector3 fwd = Math::GetLook(matrix);
	const Math::Vector3 pos = Math::GetTranslation(matrix);

	AddLine(pos, pos + right, Colors::Red);
	AddLine(pos, pos + up, Colors::Green);
	AddLine(pos, pos + fwd, Colors::Blue);
}
void SimpleDraw::Render(const Camera& camera)
{
	s_instance->Render(camera);
}