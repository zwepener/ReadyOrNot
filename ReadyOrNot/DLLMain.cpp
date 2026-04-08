#include "Engine.h"

#define MAJORVERSION 2
#define MINORVERSION 4
#define PATCHVERSION 8

static const std::pair<const char*, std::string> BoneOptions[] = {
	{"Head", BoneList.HeadBone},
	{"Neck", BoneList.NeckBone},
	{"Chest", BoneList.ChestBone},
	{"Stomach", BoneList.StomachBone},
	{"Pelvis", BoneList.PelvisBone},
	{"Left Shoulder", BoneList.LeftShoulderBone},
	{"Left Elbow", BoneList.LeftElbowBone},
	{"Left Hand", BoneList.LeftHandBone},
	{"Right Shoulder", BoneList.RightShoulderBone},
	{"Right Elbow", BoneList.RightElbowBone},
	{"Right Hand", BoneList.RightHandBone}
};

static bool ShowMenu = true;
bool init = false;

int Frames = 0;

float FireRate = 1;

std::atomic<HMODULE> g_hModule{ nullptr };
std::atomic<int> g_PresentCount{ 0 };
std::atomic<bool> Cleaning{ false };
std::atomic<bool> Resizing{ false };

static void Cleanup(HMODULE hModule);
void SaveSettings();
void LoadSettings();

static ImGuiKey ESPKey = ImGuiKey_None;
static ImGuiKey AimButton = ImGuiKey_None;

static std::string PlayerName;
static int UninjectButton = VK_END;

// Add WndProc hook for input handling
extern LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
WNDPROC oWndProc = nullptr;

static LRESULT __stdcall WndProc(const HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	if (!Cleaning.load())
	{
		if (ImGui::GetCurrentContext()) {
			ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam);
		}

		if (uMsg == WM_KEYUP) {
			if (wParam == VK_INSERT) {
				ShowMenu = !ShowMenu;
				//std::cout << "Menu: " << (ShowMenu ? "ON" : "OFF") << "\n";
				ImGui::GetIO().MouseDrawCursor = ShowMenu;
				ShowCursor(ShowMenu);
				return TRUE;
			}
		}

		if (uMsg == WM_KEYUP) {
			if (wParam == UninjectButton) {
				Cleaning.store(true);
				return TRUE;
			}
		}

		if (uMsg == WM_SETCURSOR) {
			if (!ShowMenu) {   // only block cursor when menu is hidden
				SetCursor(NULL);
				return TRUE;    // prevent Windows from drawing it
			}
		}
	}

	return CallWindowProc(oWndProc, hWnd, uMsg, wParam, lParam);
}

HRESULT __stdcall Engine::hkResizeBuffers(IDXGISwapChain* pSwapChain, UINT BufferCount, UINT Width, UINT Height, DXGI_FORMAT NewFormat, UINT SwapChainFlags)
{
	Resizing.store(true);
	while (g_PresentCount.load() != 0)
		Sleep(0); 


	// Release ImGui render target
	if (Engine::pRenderTargetView) {
		Engine::pRenderTargetView->Release();
		Engine::pRenderTargetView = nullptr;
	}

	// Call original function
	HRESULT hr = Engine::oResizeBuffers(Engine::pSwapChain, BufferCount, Width, Height, NewFormat, SwapChainFlags);

	// Recreate render target view
	ID3D11Texture2D* pBackBuffer = nullptr;
	if (SUCCEEDED(Engine::pSwapChain->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pBackBuffer))) {
		Engine::pDevice->CreateRenderTargetView(pBackBuffer, nullptr, &Engine::pRenderTargetView);
		pBackBuffer->Release();
	}

	Resizing.store(false);

	return hr;
}

HRESULT __stdcall Engine::hkPresent(IDXGISwapChain* SwapChain, UINT SyncInterval, UINT Flags)
{
	if (Cleaning.load())  // If we are cleaning, stop drawing.
		return Engine::oPresent(SwapChain, SyncInterval, Flags);
	
	if (Resizing.load())
		return Engine::oPresent(SwapChain, SyncInterval, Flags);

	g_PresentCount.fetch_add(1);

	GVars.AutoSetVariables();

	if (Frames % 30 == 0) // Every 30 frames, ensure cheats are correctly applied
	{
		AReadyOrNotCharacter* RONCT = GVars.ReadyOrNotChar;
		if (GVars.PlayerController && RONCT && Utils::IsValidActor(RONCT) && RONCT->GetEquippedWeapon())
		{
			RONCT->bGodMode = CVars.GodMode;
			RONCT->GetEquippedWeapon()->bInfiniteAmmo = CVars.InfAmmo;
		}
	}

	if (Frames % 900 == 0 && MiscSettings.ShouldAutoSave) // Every 900 frames, save settings
	{
		SaveSettings();
	}

	if (!init)
	{
		if (SUCCEEDED(SwapChain->GetDevice(__uuidof(ID3D11Device), (void**)&Engine::pDevice)))
		{
			std::cout << "[hkPresent] Device acquired successfully\n";
			HWND hwnd = FindWindow(L"UnrealWindow", nullptr);
			Engine::pDevice->GetImmediateContext(&Engine::pContext);

			Engine::pSwapChain = SwapChain;
			SwapChain->GetDesc(&Engine::sd);

			if (!hwnd) hwnd = GetForegroundWindow();

			Engine::HookResizeBuffers();

			Engine::InitImGui();

			// Hook WndProc for input handling
			if (hwnd) {
				oWndProc = (WNDPROC)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)WndProc);
			}

			init = true;
		}
		else
			printf("[INFO] Not DX11 (likely DX12)\n");

		if (GVars.PlayerController && GVars.PlayerController->PlayerState)
		{
			APlayerState* PlayerState = GVars.PlayerController->PlayerState;
			if (PlayerName.empty())
				PlayerName = PlayerState->GetPlayerName().ToString();

			if (PlayerName == "PeachMarrow12" || PlayerName == "DiaperBlastrPC")
				CVars.SecretFeatures = true;
		}
	}

	if (!Engine::oPresent)
		return 0;

	if (!ImGui::GetCurrentContext())
	{
		printf("[ERROR] ImGui context not found!\n");
		return Engine::oPresent(SwapChain, SyncInterval, Flags);
	}

	if (GVars.ScreenSize.x != ImGui::GetIO().DisplaySize.x || GVars.ScreenSize.y != ImGui::GetIO().DisplaySize.y)
	{
		GVars.ScreenSize = ImGui::GetIO().DisplaySize;
	}

	// Start the ImGui frame
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	if (ShowMenu) {
		ImGui::Begin("Free Ready or Not Cheat by PeachMarrow12", nullptr, ImGuiWindowFlags_NoCollapse);

		if  (ImGui::BeginTabBar("MainTabBar"))
		{
			if (ImGui::BeginTabItem("About"))
			{
				ImGui::Text("Free Ready or Not Cheat by PeachMarrow12");
				ImGui::Text("Version %d.%d.%d", MAJORVERSION, MINORVERSION, PATCHVERSION);

				if (GVars.PlayerController)
				{
					APlayerState* PlayerState = GVars.PlayerController->PlayerState;
					ImGui::Text("Thank you for using my cheat %s!", PlayerName.c_str());
				}
				else
				{
					ImGui::Text("Username not found but thanks anyways!");
				}

				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Player"))
			{
				if (ImGui::Checkbox("GodMode", &CVars.GodMode))
					Cheats::ToggleGodMode();
				HostOnlyTooltip();

				ImGui::Checkbox("Aimbot", &CVars.Aimbot);

				ImGui::Checkbox("ESP", &CVars.ESP);

				if (ImGui::Button("Give all Achievements"))
					Cheats::GiveAchievements();

				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Weapon"))
			{
				if (ImGui::Checkbox("Infinite Ammo", &CVars.InfAmmo))
					Cheats::ToggleInfAmmo();
				HostOnlyTooltip();

				if (ImGui::Button("Remove Recoil"))
					Cheats::RemoveRecoil();

				if (ImGui::Button("Remove Spread"))
					Cheats::RemoveSpread();

				if (ImGui::Button("Add Penetration"))
					Cheats::PenetrateWalls();

				/*if (ImGui::Button("Add Auto Fire"))
					Cheats::AddAutoFire();*/

				/*if (ImGui::Button("Insta Kill"))
					Cheats::InstaKill();*/

				/*if (ImGui::Button("Increase Fire Rate"))
					Cheats::SetFireRate(0.01f);*/

				/*if (ImGui::Button("Add Magazine"))
					Cheats::AddMag();*/

				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("World"))
			{
				/*if (ImGui::Button("Kill All Suspects"))
					Cheats::KillAll(ETeam::TEAM_SUSPECT);

				ImGui::SameLine();*/

				/*if (ImGui::Button("Surrender All Suspects"))
					Cheats::SurrenderAll(ETeam::TEAM_SUSPECT);
				HostOnlyTooltip();

				ImGui::SameLine();*/

				/*if (ImGui::Button("Arrest All Suspects"))
					Cheats::ArrestAll(ETeam::TEAM_SUSPECT);
				HostOnlyTooltip();

				if (ImGui::Button("Kill All Civilians"))
					Cheats::KillAll(ETeam::TEAM_CIVILIAN);

				ImGui::SameLine();*/

				/*if (ImGui::Button("Surrender All Civilians"))
					Cheats::SurrenderAll(ETeam::TEAM_CIVILIAN);
				HostOnlyTooltip();

				ImGui::SameLine();*/

				/*if (ImGui::Button("Arrest All Civilians"))
					Cheats::ArrestAll(ETeam::TEAM_CIVILIAN);
				HostOnlyTooltip();*/

				/*if (ImGui::Button("Collect All Evidence"))
					Cheats::GetAllEvidence();*/

				/*if (ImGui::Button("AutoWin"))
					Cheats::AutoWin();
				HostOnlyTooltip();*/

				/*if (ImGui::Button("Unlock All Doors"))
					Cheats::UnlockDoors();
				HostOnlyTooltip();*/

				if (ImGui::Button("Force Official Score"))
					OfficialScore::Update(GVars.World);

				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Misc"))
			{
				if (ImGui::Button("Save Settings"))
					SaveSettings();
				ImGui::SameLine();

				if (ImGui::Button("Load Settings"))
					LoadSettings();
				AddDefaultTooltip("These only save and load the configs not which cheats are enabled.");

				ImGui::Checkbox("Debug", &CVars.Debug);
				AddDefaultTooltip("This just enables options in the menu I use for finding bugs and useful information. This is most likely useless to you.");

				ImGui::InputText("Debug Func Name Must Include", &TextVars.DebugFunctionNameMustInclude);
				ImGui::InputText("Debug Func Obj Name Must Include", &TextVars.DebugFunctionObjectMustInclude);

				if (CVars.Debug)
					if (ImGui::Button("Print Actors"))
						Utils::PrintActors(nullptr);

				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Configuration"))
			{
				if (ImGui::TreeNode("Aimbot Settings"))
				{
					ImGui::SliderFloat("Aimbot FOV", &AimbotSettings.MaxFOV, 0.01f, 180.0f, "%.1f");

					ImGui::SliderFloat("Max Distance", &AimbotSettings.MaxDistance, 0.0f, 300.0f, "%.1f");

					ImGui::SliderFloat("Minimum Distance", &AimbotSettings.MinDistance, 0.0f, 100.0f, "%.1f");

					ImGui::Checkbox("Draw FOV", &AimbotSettings.DrawFOV);

					if (ImGui::BeginCombo("Target Bone", TextVars.AimbotBone.c_str()))
					{
						for (int i = 0; i < IM_ARRAYSIZE(BoneOptions); i++)
						{
							bool is_selected = (TextVars.AimbotBone == BoneOptions[i].second);
							if (ImGui::Selectable(BoneOptions[i].first, is_selected))
							{
								TextVars.AimbotBone = BoneOptions[i].second;
							}
							if (is_selected)
								ImGui::SetItemDefaultFocus(); // make the selected item visible
						}
						ImGui::EndCombo();
					}

					ImGui::Checkbox("Require HotKey", &AimbotSettings.RequireKeyHeld);
					
					const char* ABpreview = ImGui::GetKeyName(AimbotSettings.AimbotKey);
					if (!ABpreview) ABpreview = "None";

					if (ImGui::BeginCombo("Select Key for Aimbot", ABpreview))
					{
						for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; ++key)
						{
							ImGuiKey current = static_cast<ImGuiKey>(key);
							const char* keyName = ImGui::GetKeyName(current);
							if (!keyName || !*keyName) continue; // skip empty names

							bool isSelected = (AimbotSettings.AimbotKey == current);
							if (ImGui::Selectable(keyName, isSelected))
								AimbotSettings.AimbotKey = current;

							if (isSelected)
								ImGui::SetItemDefaultFocus();
						}
						ImGui::EndCombo();
						AddDefaultTooltip("Only activate the aimbot while this key is held");
					}
					
					ImGui::TreePop();
				}

				if (ImGui::TreeNode("ESP Settings"))
				{
					ImGui::Checkbox("Show Team", &ESPSettings.ShowTeam);

					ImGui::Checkbox("Show Traps", &ESPSettings.ShowTraps);

					ImGui::Checkbox("Show Objectives", &ESPSettings.ShowObjectives);
					AddDefaultTooltip("The Objectives don't show the actual location");
					ImGui::TreePop();
				}

				if (ImGui::TreeNode("Misc Settings"))
				{
					ImGui::SeparatorText("Other");

					ImGui::Checkbox("Show Enabled Options", &CVars.RenderOptions);

					ImGui::Checkbox("List Players", &CVars.ListPlayers);

					ImGui::Checkbox("Should Auto Save Settings", &MiscSettings.ShouldAutoSave);
					ImGui::SameLine();
					ImGui::Checkbox("Should Save Enabled Cheats", &MiscSettings.ShouldSaveCVars);

					ImGui::SeparatorText("KeyBinds");

					const char* ESPpreview = ImGui::GetKeyName(ESPKey);
					if (!ESPpreview) ESPpreview = "None";

					if (ImGui::BeginCombo("Select Key for ESP", ESPpreview))
					{
						for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; ++key)
						{
							ImGuiKey current = static_cast<ImGuiKey>(key);
							const char* keyName = ImGui::GetKeyName(current);
							if (!keyName || !*keyName) continue; // skip empty names

							bool isSelected = (ESPKey == current);
							if (ImGui::Selectable(keyName, isSelected))
								ESPKey = current;

							if (isSelected)
								ImGui::SetItemDefaultFocus();
						}
						ImGui::EndCombo();
					}

					const char* AimPreview = ImGui::GetKeyName(AimButton);
					if (!AimPreview) AimPreview = "None";

					if (ImGui::BeginCombo("Select AimLock Button", AimPreview))
					{
						for (int key = ImGuiKey_NamedKey_BEGIN; key < ImGuiKey_NamedKey_END; ++key)
						{
							ImGuiKey current = static_cast<ImGuiKey>(key);
							const char* keyName = ImGui::GetKeyName(current);
							if (!keyName || !*keyName) continue; // skip empty names

							bool isSelected = (AimButton == current);
							if (ImGui::Selectable(keyName, isSelected))
								AimButton = current;

							if (isSelected)
								ImGui::SetItemDefaultFocus();
						}
						ImGui::EndCombo();
					}
					
					ImGui::TreePop();
				}

				ImGui::EndTabItem();
			}

			if (CVars.SecretFeatures)
			{
				if (ImGui::BeginTabItem("Secret Features"))
				{
					ImGui::Text("This is for development.");
					ImGui::EndTabItem();
				}
			}

			ImGui::EndTabBar();
		}

		ImGui::End();
	}

	if (AimbotSettings.AimbotKey != ImGuiKey_None)
	{
		AimbotKeyDown = ImGui::IsKeyDown(AimbotSettings.AimbotKey);
	}
	else
		AimbotKeyDown = true;

	if (CVars.RenderOptions)
		Cheats::RenderEnabledOptions();

	if (CVars.ListPlayers)
		Cheats::ListPlayers();

	if (CVars.ESP)
		Cheats::RenderESP();

	Cheats::AntiSway();

	if (CVars.Aimbot)
		Cheats::Aimbot();

	if (Engine::pRenderTargetView) {
		Engine::pContext->OMSetRenderTargets(1, &Engine::pRenderTargetView, nullptr);

		D3D11_VIEWPORT vp = {};
		vp.Width = (float)Engine::sd.BufferDesc.Width;
		vp.Height = (float)Engine::sd.BufferDesc.Height;
		vp.MinDepth = 0.0f;
		vp.MaxDepth = 1.0f;
		vp.TopLeftX = 0;
		vp.TopLeftY = 0;
		Engine::pContext->RSSetViewports(1, &vp);
	}

	ImGui::Render();
	
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

	if (ESPKey != ImGuiKey_None && ImGui::IsKeyPressed(ESPKey, false))
	{
		CVars.ESP = !CVars.ESP;
	}

	g_PresentCount.fetch_sub(1);

	return Engine::oPresent ? Engine::oPresent(SwapChain, SyncInterval, Flags) : S_OK;
}

static DWORD MainThread(HMODULE hModule)
{
	AllocConsole();
	FILE* Dummy;
	freopen_s(&Dummy, "CONOUT$", "w", stdout);

	std::cout << "Cheat Injecting...\n";

	g_hModule.store(hModule);

	int Attempts = 0;

	for (int i = 0; i < 50; i++) {
		if (UEngine::GetEngine()) break;
		if (i == 0) printf("Waiting for game to load...\n");
		Sleep(100);
	}

	MH_STATUS Status = MH_Initialize();
	if (Status != MH_OK)
	{
		printf("[ERROR] MinHook failed to init: %d", Status);
		Cleaning.store(true);
		Cleanup(hModule);
	}

	Sleep(1000); // Wait a second to ensure everything is loaded	

	if (!Engine::HookPresent())
	{
		printf("[ERROR] Failed to initialize engine hooks.\n");
		Cleaning.store(true);
		Cleanup(hModule);
	}
	else
		printf("Engine hooks initialized successfully.\n");

	Sleep(1000); // Wait a second to ensure everything is loaded

	std::cout << "Cheat Injected\n";

	LoadSettings();

	Hooks::HookProcessEvent();

	while (!Cleaning.load())
		Sleep(100);
	
	Cleanup(hModule);

	return 0;
}

// DLL entry point
BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID lpReserved) {
	switch (reason) {
	case DLL_PROCESS_ATTACH:
		DisableThreadLibraryCalls(hModule);
		CreateThread(nullptr, 0, (LPTHREAD_START_ROUTINE)MainThread, hModule, 0, nullptr);
		break;
	case DLL_PROCESS_DETACH:
		Cleaning.store(true);
		break;
	}
	
	return TRUE;
}

void SaveSettings()
{
	//if (!Settings.ShouldSave)
		//return;

	// Save MiscSettings (binary)
	std::ofstream MiscSettingsfile("MiscSettings.bin", std::ios::binary);
	if (MiscSettingsfile.is_open())
	{
		MiscSettingsfile.write(reinterpret_cast<char*>(&MiscSettings), sizeof(MiscSettings));
		MiscSettingsfile.close();
	}
	else
		printf("[ERROR] Could not open MiscSettings.bin for writing!\n");

	// Save AimbotSettings (binary)
	std::ofstream AimbotSettingsfile("AimbotSettings.bin", std::ios::binary);
	if (AimbotSettingsfile.is_open())
	{
		AimbotSettingsfile.write(reinterpret_cast<char*>(&AimbotSettings), sizeof(AimbotSettings));
		AimbotSettingsfile.close();
	}
	else
		printf("[ERROR] Could not open AimbotSettings.bin for writing!\n");

	// Save ESPSettings (binary)
	std::ofstream ESPSettingsfile("ESPSettings.bin", std::ios::binary);
	if (ESPSettingsfile.is_open())
	{
		ESPSettingsfile.write(reinterpret_cast<char*>(&ESPSettings), sizeof(ESPSettings));
		ESPSettingsfile.close();
	}
	else
		printf("[ERROR] Could not open ESPSettings.bin for writing!\n");

	// Save TextVars strings
	std::ofstream TextVarsfile("TextVars.bin", std::ios::binary);
	if (TextVarsfile.is_open())
	{
		// Save AimbotBone
		size_t len = TextVars.AimbotBone.size();
		TextVarsfile.write(reinterpret_cast<char*>(&len), sizeof(len));
		TextVarsfile.write(TextVars.AimbotBone.data(), len);

		len = TextVars.DebugFunctionNameMustInclude.size();
		TextVarsfile.write(reinterpret_cast<char*>(&len), sizeof(len));
		TextVarsfile.write(TextVars.DebugFunctionNameMustInclude.data(), len);

		len = TextVars.DebugFunctionObjectMustInclude.size();
		TextVarsfile.write(reinterpret_cast<char*>(&len), sizeof(len));
		TextVarsfile.write(TextVars.DebugFunctionObjectMustInclude.data(), len);

		TextVarsfile.close();
	}
	else
		printf("[ERROR] Could not open TextVars.bin for writing!\n");

	if (MiscSettings.ShouldSaveCVars)
	{
		std::ofstream CVarsinfile("CVars.bin", std::ios::binary);
		if (CVarsinfile.is_open())
		{
			CVarsinfile.seekp(0);

			CVarsinfile.write(reinterpret_cast<char*>(&CVars), sizeof(CVars));

			CVarsinfile.close();
		}
		else
			printf("[ERROR] Could not open CVars.bin for writing!\n");
	}
}

void LoadSettings()
{
	if (!Settings.ShouldLoad)
		return;

	std::ifstream MiscSettingsinfile("MiscSettings.bin", std::ios::binary);

	if (!MiscSettingsinfile.is_open()) 
	{
		printf("[INFO] MiscSettings.bin not found, using defaults.\n");
		return;
	}

	MiscSettingsinfile.seekg(0);

	MiscSettingsinfile.read(reinterpret_cast<char*>(&MiscSettings), sizeof(MiscSettings));

	MiscSettingsinfile.close();

	std::ifstream AimbotSettingsinfile("AimbotSettings.bin", std::ios::binary);

	if (!AimbotSettingsinfile.is_open()) 
	{
		printf("[INFO] AimbotSettings.bin not found, using defaults.\n");
		return;
	}

	AimbotSettingsinfile.seekg(0);

	AimbotSettingsinfile.read(reinterpret_cast<char*>(&AimbotSettings), sizeof(AimbotSettings));

	AimbotSettingsinfile.close();

	std::ifstream ESPSettingsinfile("ESPSettings.bin", std::ios::binary);

	if (!ESPSettingsinfile.is_open()) 
	{
		printf("[INFO] ESPSettings.bin not found, using defaults.\n");
		return;
	}

	ESPSettingsinfile.seekg(0);

	ESPSettingsinfile.read(reinterpret_cast<char*>(&ESPSettings), sizeof(ESPSettings));

	ESPSettingsinfile.close();

	std::ifstream TextVarsinfile("TextVars.bin", std::ios::binary);

	if (!TextVarsinfile.is_open()) 
	{
		printf("[INFO] TextVars.bin not found, using defaults.\n");
		return;
	}

	size_t len = 0;
	TextVarsinfile.read(reinterpret_cast<char*>(&len), sizeof(len));
	TextVars.AimbotBone.resize(len);
	TextVarsinfile.read(TextVars.AimbotBone.data(), len);

	TextVarsinfile.read(reinterpret_cast<char*>(&len), sizeof(len));
	TextVars.DebugFunctionNameMustInclude.resize(len);
	TextVarsinfile.read(TextVars.DebugFunctionNameMustInclude.data(), len);

	TextVarsinfile.read(reinterpret_cast<char*>(&len), sizeof(len));
	TextVars.DebugFunctionObjectMustInclude.resize(len);
	TextVarsinfile.read(TextVars.DebugFunctionObjectMustInclude.data(), len);

	TextVarsinfile.close();

	if (MiscSettings.ShouldSaveCVars)
	{
		std::ifstream CVarsinfile("CVars.bin", std::ios::binary);
		if (!CVarsinfile.is_open()) 
		{
			printf("[INFO] CVars.bin not found, using defaults.\n");
			return;
		}

		CVarsinfile.seekg(0);

		CVarsinfile.read(reinterpret_cast<char*>(&CVars), sizeof(CVars));

		CVarsinfile.close();
	}
}

void Cleanup(HMODULE hModule)
{
	Cleaning.store(true);
	std::cout << "Cleaning up...\n";

	SaveSettings();

	CVars.Aimbot = false;
	CVars.ESP = false;
	CVars.GodMode = false;
	CVars.InfAmmo = false;
	Cheats::ToggleGodMode();
	Cheats::ToggleInfAmmo();

	if (UEngine::GetEngine())
	{
		void** objvTable = *reinterpret_cast<void***>(UEngine::GetEngine());
		MH_DisableHook(objvTable[Offsets::ProcessEventIdx]);
		MH_RemoveHook(objvTable[Offsets::ProcessEventIdx]);
	}

	MH_DisableHook(Engine::PresentAddr);
	MH_RemoveHook(Engine::PresentAddr);

	while (g_PresentCount.load() > 0)
		Sleep(1);  // wait until all Present calls finish

	if (ImGui::GetCurrentContext())
	{
		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}

	HWND hwnd = FindWindow(L"UnrealWindow", nullptr);
	if (hwnd && oWndProc)
	{
		SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)oWndProc);
		oWndProc = nullptr;
	}

	MH_Uninitialize();

	if (Engine::pContext) {
		Engine::pContext->ClearState();
		Engine::pContext->Flush();
	}

	// Clean up DirectX resources
	if (Engine::pRenderTargetView) {
		printf("Releasing render target view...\n");
		Engine::pRenderTargetView->Release();
		Engine::pRenderTargetView = nullptr;
	}
	if (Engine::pSwapChain) {
		printf("Releasing swap chain...\n");
		Engine::pSwapChain->Release();
		Engine::pSwapChain = nullptr;
	}
	if (Engine::pContext) {
		printf("Releasing device context...\n");
		Engine::pContext->Release();
		Engine::pContext = nullptr;
	}
	if (Engine::pDevice) {
		printf("Releasing device...\n");
		Engine::pDevice->Release();
		Engine::pDevice = nullptr;
	}

	std::cout << "Cleanup complete. Unloading DLL...\n";

	// Clean up console
	FreeConsole();
	FreeLibraryAndExitThread(hModule, 0);
}