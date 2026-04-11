#pragma once

#include "Engine.hpp"

using namespace SDK;

struct Colors
{
	static const ImU32 White = IM_COL32(255, 255, 255, 255);
	static const ImU32 Black = IM_COL32(0, 0, 0, 255);
	static const ImU32 Red = IM_COL32(255, 0, 0, 255);
	static const ImU32 Green = IM_COL32(0, 255, 0, 255);
	static const ImU32 Blue = IM_COL32(0, 0, 255, 255);
	static const ImU32 Yellow = IM_COL32(255, 255, 0, 255);
	static const ImU32 Cyan = IM_COL32(0, 255, 255, 255);
	static const ImU32 Magenta = IM_COL32(255, 0, 255, 255);
	static const ImU32 Gray = IM_COL32(128, 128, 128, 255);
	static const ImU32 Orange = IM_COL32(255, 165, 0, 255);
	static const ImU32 Purple = IM_COL32(128, 0, 128, 255);
	static const ImU32 Pink = IM_COL32(255, 192, 203, 255);
};

enum class ETeam
{
	TEAM_CIVILIAN = 0,
	TEAM_SUSPECT,
	TEAM_SWAT,
	TEAM_MAX
};

struct BestTargetInfo {
	AReadyOrNotCharacter* Actor;
	FVector TargetPos;
	FRotator TargetRot;
};

inline void AddDefaultTooltip(const char* Text)
{
	ImGui::SameLine();
	ImGui::TextDisabled("(?)");

	if (ImGui::IsItemHovered())
	{
		ImGui::BeginTooltip();
		ImGui::Text(Text);
		ImGui::EndTooltip();
	}
}

inline void HostOnlyTooltip()
{
	ImGui::SameLine();
	ImGui::TextColored(ImVec4(255, 0, 0, 255), "(!)");

	if (ImGui::IsItemHovered())
	{
		ImGui::BeginTooltip();
		ImGui::TextColored(ImVec4(255, 0, 0, 255), "Only works as host any use while not host will most likely crash your game");
		ImGui::EndTooltip();
	}
}

struct Utils
{
	static APlayerController* GetPlayerController(); // can return nullptr
	static unsigned ConvertImVec4toU32(ImVec4 Color);
	static void PrintActors(const char* Exclude);
	static BestTargetInfo GetBestTarget(float MaxFOV, std::string TargetBone);
	static void DrawFOV(float MaxFOV, float Thickness);
	static bool IsValidActor(AActor* Actor);
	static FVector2D ImVec2ToFVector2D(ImVec2 Vector);
	static void Error(std::string msg);
};

struct Variables
{
	APlayerController* PlayerController = nullptr;
	FMinimalViewInfo* POV = nullptr;
	APawn* Pawn = nullptr;
	ACharacter* Character = nullptr;
	AReadyOrNotCharacter* ReadyOrNotChar = nullptr;
	UWorld* World = nullptr;
	AReadyOrNotGameState* GameState = nullptr;
	TArray<APlayerCharacter*> Players = TArray<APlayerCharacter*>();
	ULevel* Level = nullptr;
	ImVec2 ScreenSize;

	// Constructor to initialize variables safely
	Variables() {
		AutoSetVariables();
	}

	void AutoSetVariables() {

		// Get PlayerController first
		APlayerController* currentPC = Utils::GetPlayerController();
		if (!currentPC) {

			// Clear all dependent variables if PlayerController is null
			this->PlayerController = nullptr;
			this->POV = nullptr;
			this->Pawn = nullptr;
			this->Character = nullptr;
			this->ReadyOrNotChar = nullptr;
			this->World = UWorld::GetWorld();
			if (this->World && this->World->GameState && this->World->GameState->IsA(AReadyOrNotGameState::StaticClass()))
				this->GameState = this->World ? static_cast<AReadyOrNotGameState*>(this->World->GameState) : nullptr;
			else
				this->GameState = nullptr;
			this->Players = this->GameState ? this->GameState->AllPlayerCharacters : TArray<APlayerCharacter*>();
			this->Level = this->World ? this->World->PersistentLevel : nullptr;
			return;
		}

		// Update PlayerController if changed
		if (this->PlayerController != currentPC) {
			this->PlayerController = currentPC;
			// Reset dependent variables when PlayerController changes
			this->Pawn = nullptr;
			this->Character = nullptr;
			this->ReadyOrNotChar = nullptr;
		}

		// Update Pawn
		if (this->PlayerController && this->Pawn != this->PlayerController->Pawn) {
			this->Pawn = this->PlayerController->Pawn;
			// Reset Character-dependent variables when Pawn changes
			this->Character = nullptr;
			this->ReadyOrNotChar = nullptr;
		}

		// Update Character
		if (this->PlayerController && this->Character != this->PlayerController->Character) {
			this->Character = this->PlayerController->Character;
			// Reset ReadyOrNotChar when Character changes
			this->ReadyOrNotChar = nullptr;
		}

		// Update ReadyOrNotChar
		if (this->Character) {
			AReadyOrNotCharacter* newReadyOrNotChar = static_cast<AReadyOrNotCharacter*>(this->Character);
			if (this->ReadyOrNotChar != newReadyOrNotChar) {
				this->ReadyOrNotChar = newReadyOrNotChar;
			}
		}

		// Update World
		UWorld* currentWorld = UWorld::GetWorld();
		if (this->World != currentWorld) {
			this->World = currentWorld;
			this->Level = nullptr; // Reset Level when World changes
			this->GameState = nullptr; // Reset GameState when World changes
			this->Players = TArray<APlayerCharacter*>(); // Reset Players when World changes
		}

		// Update Level
		if (this->World && this->Level != this->World->PersistentLevel) {
			this->Level = this->World->PersistentLevel;
		}

		// Update GameState
		if (this->World && this->World->GameState && this->GameState != this->World->GameState && this->World->GameState->IsA(AReadyOrNotGameState::StaticClass())) 
			this->GameState = static_cast<AReadyOrNotGameState*>(this->World->GameState);

		if (this->PlayerController && this->PlayerController->PlayerCameraManager) {
			this->POV = &this->PlayerController->PlayerCameraManager->CameraCachePrivate.POV;
		}
		else {
			this->POV = nullptr;
		}

		// Update Screen size
		if (ImGui::GetCurrentContext())
			ScreenSize = ImGui::GetIO().DisplaySize;
	}
} inline GVars;
