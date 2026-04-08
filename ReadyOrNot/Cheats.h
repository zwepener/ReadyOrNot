#pragma once

#include "Engine.h"
#include "Utils.h"

inline bool AimbotKeyDown = false;

struct BoneListStruct
{
	const std::string HeadBone = "Head";
	const std::string NeckBone = "neck_1";
	const std::string ChestBone = "spine_2";
	const std::string StomachBone = "spine_1";
	const std::string PelvisBone = "pelvis";
	const std::string LeftShoulderBone = "clavicle_LE";
	const std::string LeftElbowBone = "lowerarm_LE";
	const std::string LeftHandBone = "hand_LE";
	const std::string RightShoulderBone = "clavicle_RI";
	const std::string RightElbowBone = "lowerarm_RI";
	const std::string RightHandBone = "hand_RI";
} inline BoneList;

struct EspSettingsstruct {
	bool ShowTeam = true;
	bool ShowTraps = true;
	bool ShowObjectives = true;
	const ImVec4 SuspectColor = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
	const ImVec4 CivilianColor = ImVec4(0.0f, 0.0f, 1.0f, 1.0f);
	const ImVec4 UnreportedColor = ImVec4(1.0f, 1.0f, 0.0f, 1.0f);
	const ImVec4 TeamColor = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);
} inline ESPSettings;

struct AimbotSettingsstruct {
	float MaxFOV = 15.0f;
	float MaxDistance = 100.0f;
	float MinDistance = 2.0f;
	bool DrawFOV = true;
	bool RequireKeyHeld = true;
	ImGuiKey AimbotKey = ImGuiKey_MouseRight;
	float FOVThickness = 1.0f;
} inline AimbotSettings;

struct CVarsstruct
{
	bool Debug = false;
	bool SecretFeatures = false;
	bool GodMode = false;
	bool InfAmmo = false;
	bool Aimbot = false;
	bool ESP = false;
	bool RenderOptions = false;
	bool ListPlayers = false;
	bool SaveDebugToFile = false;
} inline CVars;

struct MiscSettingsStruct {
	bool ShouldAutoSave = true;
	bool ShouldSaveCVars = true;
} inline MiscSettings;

struct Settingsstruct
{
	bool ShouldSave = true;
	bool ShouldLoad = true;
} inline Settings;

struct TextVarsstruct
{
	std::string AimbotBone = BoneList.HeadBone;
	std::string DebugFunctionNameMustInclude = "";
	std::string DebugFunctionObjectMustInclude = "";
} inline TextVars;

struct Cheats
{
	static void ToggleGodMode();
	static void ToggleInfAmmo();
	static void Aimbot();
	static void AddAutoFire();
	static void RemoveRecoil();
	static void RemoveSpread();
	static void SetFireRate(float FireRate);
	static void PenetrateWalls();
	static void InstaKill();
	static void RenderESP();
	static void AddMag();
	static void ArrestAll(ETeam Team); // Arrest all of a specific team
	static void KillAll(ETeam Team);   // Kill all of a specific team
	static void GetAllEvidence();
	static void RenderEnabledOptions();
	static void Lean();
	static void UnlockDoors();
	static void AutoWin();
	static void ListPlayers();
	//static void ChangeGameRenderSettings();
	static void NoClipToggle();
	//static void GoTo(FVector Location);
	static void SurrenderAll(ETeam Team); // Surrender all of a specific team
	static void AntiSway();
	static void GiveAchievements();
};