#pragma once

//#pragma warning(push, 0)
#include <SDK.hpp>
//#pragma pack(pop)

#include <d3d11.h>
#include <dxgi.h>
#include <Windows.h>
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include <atomic>
#include <cstdio>
#include <iostream>
#include <chrono>
#include <imgui_internal.h>
#include <fstream>
#include <string>
#include <unordered_map>
#include <numbers>

#include <MinHook.h>
#include "Cheats.h"
#include "Utils.h"
#include "OfficialScore.hpp"

#pragma comment(lib, "libMinHook.x64.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

struct Engine
{
	static bool HookPresent();
	static bool HookResizeBuffers();
	static bool InitImGui();
	typedef HRESULT(__stdcall* tPresent)(IDXGISwapChain* pSwapChain, UINT SyncInterval, UINT Flags);
	static tPresent oPresent;
	static LPVOID PresentAddr;
	static IDXGISwapChain* pSwapChain;
	static ID3D11Device* pDevice;
	static ID3D11DeviceContext* pContext;
	static ID3D11RenderTargetView* pRenderTargetView;
	static DXGI_SWAP_CHAIN_DESC sd;
	// Function pointer type for IDXGISwapChain::ResizeBuffers
	typedef HRESULT(__stdcall* tResizeBuffers)(
		IDXGISwapChain* pSwapChain,
		UINT BufferCount,
		UINT Width,
		UINT Height,
		DXGI_FORMAT NewFormat,
		UINT SwapChainFlags
		);

	// Original pointer
	static tResizeBuffers oResizeBuffers;

	static HRESULT __stdcall hkPresent(IDXGISwapChain* SwapChain, UINT SyncInterval, UINT Flags);
	static HRESULT __stdcall hkResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags);
};

struct Hooks
{
	static void** vTable;
	static bool HookProcessEvent();
};
