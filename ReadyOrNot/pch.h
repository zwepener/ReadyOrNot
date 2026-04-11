#pragma once

// standard
#include <cmath>
#include <atomic>
#include <cstdio>
#include <chrono>
#include <vector>
#include <string>
#include <fstream>
#include <numbers>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <unordered_set>
#include <vcruntime_string.h>

// minhook
#include <MinHook.h>
#pragma comment(lib, "libMinHook.x64.lib")

// imgui
#include <d3d11.h>
#include <dxgi.h>
#include "imgui.h"
#include <imgui_internal.h>
#include "misc/cpp/imgui_stdlib.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

// game sdk
#include <SDK.hpp>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
