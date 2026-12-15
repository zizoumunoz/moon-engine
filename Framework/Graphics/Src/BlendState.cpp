#include "Precompiled.h"
#include "BlendState.h"

#include "GraphicsSystem.h"

using namespace MoonEngine;
using namespace MoonEngine::Graphics;

namespace
{
	D3D11_BLEND GetSrcBlend(BlendState::Mode mode)
	{
		switch (mode)
		{
		case MoonEngine::Graphics::BlendState::Mode::Additive:	return D3D11_BLEND_SRC_ALPHA;
		case MoonEngine::Graphics::BlendState::Mode::AlphaBlend:	return D3D11_BLEND_SRC_ALPHA;
		case MoonEngine::Graphics::BlendState::Mode::AlphaPremultiplied:	return D3D11_BLEND_ONE;
		case MoonEngine::Graphics::BlendState::Mode::Opaque:	return D3D11_BLEND_ONE;
		default:
			break;
		}
		return D3D11_BLEND_ONE;
	}
	D3D11_BLEND GetDestBlend(BlendState::Mode mode)
	{
		switch (mode)
		{
		case MoonEngine::Graphics::BlendState::Mode::Additive:	return D3D11_BLEND_ONE;
		case MoonEngine::Graphics::BlendState::Mode::AlphaBlend:	return D3D11_BLEND_INV_SRC_ALPHA;
		case MoonEngine::Graphics::BlendState::Mode::AlphaPremultiplied:	return D3D11_BLEND_INV_SRC_ALPHA;
		case MoonEngine::Graphics::BlendState::Mode::Opaque:	return D3D11_BLEND_ZERO;
		default:
			break;
		}
		return D3D11_BLEND_ZERO;
	}
}

void BlendState::ClearState()
{
	auto context = GraphicsSystem::Get()->GetContext();
	context->OMSetBlendState(nullptr, nullptr, UINT_MAX);
	context->OMSetDepthStencilState(nullptr, 0);
}

BlendState::~BlendState()
{
	ASSERT(m_blendState == nullptr && m_depthStencilState == nullptr, "BlendState: must be terminated");
}
void BlendState::Initialize(Mode mode)
{
	D3D11_BLEND srcBlend = GetSrcBlend(mode);
	D3D11_BLEND destBlend = GetDestBlend(mode);

	D3D11_BLEND_DESC desc{};
	desc.RenderTarget[0].BlendEnable = (srcBlend != D3D11_BLEND_ONE || destBlend != D3D11_BLEND_ZERO);
	desc.RenderTarget[0].SrcBlend = srcBlend;
	desc.RenderTarget[0].SrcBlendAlpha = srcBlend;
	desc.RenderTarget[0].DestBlend = destBlend;
	desc.RenderTarget[0].DestBlendAlpha = destBlend;
	desc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	desc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	desc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;

	auto device = GraphicsSystem::Get()->GetDevice();
	HRESULT hr = device->CreateBlendState(&desc, &m_blendState);
	ASSERT(SUCCEEDED(hr), "BlendState: failed to create blend state");
	D3D11_DEPTH_STENCIL_DESC depthDesc{};
	depthDesc.DepthEnable = true;
	depthDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
	depthDesc.DepthFunc = D3D11_COMPARISON_NOT_EQUAL;
	hr = device->CreateDepthStencilState(&depthDesc, &m_depthStencilState);
	ASSERT(SUCCEEDED(hr), "BlendState: failed to create depth stencil state");
}
void BlendState::Terminate()
{
	SafeRelease(m_blendState);
	SafeRelease(m_depthStencilState);
}
void BlendState::Set()
{
	auto context = GraphicsSystem::Get()->GetContext();
	context->OMSetBlendState(m_blendState, nullptr, UINT_MAX);
	context->OMSetDepthStencilState(m_depthStencilState, 0);
}