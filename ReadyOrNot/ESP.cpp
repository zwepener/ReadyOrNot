#include "Cheats.h"
#include "Utils.h"

#include "imgui.h"
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"
#include <d3d11.h>
#include <dxgi.h>
#include <Windows.h>
#include <chrono>
#include <vector>
#include <vcruntime_string.h>
#include <algorithm>

struct BonePair { int Parent; int Child; };
BonePair SuspectSkeletonBones_1[] = {
    {50, 51}, // neck_1 -> Head
    {9, 50}, // spine_3 -> neck_1
    {8, 9}, // spine_2 -> spine_3
    {7, 8}, // spine_1 -> spine_2
    {10, 11}, // clavicle_LE -> upperarm_LE
    {11, 12}, // upperarm_LE -> lowerarm_LE
    {12, 15}, // lowerarm_LE -> hand_LE
    {62, 63}, // clavicle_RI -> upperarm_RI
    {63, 64}, // upperarm_RI -> lowerarm_RI
    {64, 67}, // lowerarm_RI -> hand_RI
    {103, 104}, // thigh_LE -> calf_LE
    {104, 107}, // calf_LE -> foot_LE
    {115, 116}, // thigh_RI -> calf_RI
    {116, 119}, // calf_RI -> foot_RI
};

BonePair SuspectSkeletonBones_2[] = {
    {44, 45}, // Neck -> Head
    {5, 44},  // Spine3 -> Neck
    {3, 5},   // Spine2 -> Spine3
    {2, 3},   // Spine1 -> Spine2
    {6, 7},   // Left clavicle -> UpperArm_LE
    {7, 8},   // UpperArm_LE -> LowerArm_LE
    {8, 11},  // LowerArm_LE -> Hand_LE
    {49, 50}, // Right clavicle -> UpperArm_RI
    {50, 51}, // UpperArm_RI -> LowerArm_RI
    {51, 54}, // LowerArm_RI -> Hand_RI
    {111, 112}, // Thigh_LE -> Calf_LE
    {112, 115}, // Calf_LE -> Foot_LE
    {99, 100},  // Thigh_RI -> Calf_RI
    {100, 103}  // Calf_RI -> Foot_RI
};

BonePair SuspectSkeletonBones[] = {
    {44, 45}, // Neck -> Head
    {5, 44},  // Spine3 -> Neck
    {3, 5},   // Spine2 -> Spine3
    {2, 3},   // Spine1 -> Spine2
    {6, 7},   // Left clavicle -> UpperArm_LE
    {7, 8},   // UpperArm_LE -> LowerArm_LE
    {8, 11},  // LowerArm_LE -> Hand_LE
    {49, 50}, // Right clavicle -> UpperArm_RI
    {50, 51}, // UpperArm_RI -> LowerArm_RI
    {51, 54}, // LowerArm_RI -> Hand_RI
    {111, 112}, // Thigh_LE -> Calf_LE
    {112, 115}, // Calf_LE -> Foot_LE
    {99, 100},  // Thigh_RI -> Calf_RI
    {100, 103}  // Calf_RI -> Foot_RI
};

BonePair CivilianSkeletonBones_1[] = {
    {50, 51}, // Neck -> Head
    {9, 50},  // Spine3 -> Neck
    {7, 9},   // Spine2 -> Spine3
    {1, 7},   // Spine1 -> Spine2
    {10, 11}, // Left clavicle -> UpperArm_LE
    {11, 12}, // UpperArm_LE -> LowerArm_LE
    {12, 15}, // LowerArm_LE -> Hand_LE
    {62, 63}, // Right clavicle -> UpperArm_RI
    {63, 64}, // UpperArm_RI -> LowerArm_RI
    {64, 67}, // LowerArm_RI -> Hand_RI
    {103, 104}, // Thigh_LE -> Calf_LE
    {104, 107}, // Calf_LE -> Foot_LE
    {115, 116}, // Thigh_RI -> Calf_RI
    {116, 119}  // Calf_RI -> Foot_RI
};

BonePair CivilianSkeletonBones_2[] = {
    {44, 45}, // neck_1 -> Head
    {5, 44}, // spine_3 -> neck_1
    {4, 5}, // spine_2 -> spine_3
    {3, 4}, // spine_1 -> spine_2
    {6, 7}, // clavicle_LE -> upperarm_LE
    {7, 8}, // upperarm_LE -> lowerarm_LE
    {8, 11}, // lowerarm_LE -> hand_LE
    {49, 50}, // clavicle_RI -> upperarm_RI
    {50, 51}, // upperarm_RI -> lowerarm_RI
    {51, 54}, // lowerarm_RI -> hand_RI
    {111, 112}, // thigh_LE -> calf_LE
    {112, 115}, // calf_LE -> foot_LE
    {99, 100}, // thigh_RI -> calf_RI
    {100, 103}, // calf_RI -> foot_RI
};

BonePair CivilianSkeletonBones[] = {
    {44, 45}, // neck_1 -> Head
    {5, 44}, // spine_3 -> neck_1
    {4, 5}, // spine_2 -> spine_3
    {3, 4}, // spine_1 -> spine_2
    {6, 7}, // clavicle_LE -> upperarm_LE
    {7, 8}, // upperarm_LE -> lowerarm_LE
    {8, 11}, // lowerarm_LE -> hand_LE
    {49, 50}, // clavicle_RI -> upperarm_RI
    {50, 51}, // upperarm_RI -> lowerarm_RI
    {51, 54}, // lowerarm_RI -> hand_RI
    {111, 112}, // thigh_LE -> calf_LE
    {112, 115}, // calf_LE -> foot_LE
    {99, 100}, // thigh_RI -> calf_RI
    {100, 103}, // calf_RI -> foot_RI
};

bool IsSuspect = false;
bool IsPlayer = false;
int32 ViewportX = 0;
int32 ViewportY = 0;

auto RenderColor = IM_COL32(255, 255, 255, 255);

void Cheats::RenderESP()
{
	if (!CVars.ESP) return;
    if (!GVars.PlayerController || !GVars.Level) return;

    ULevel* Level = GVars.Level;
    if (!Level) return; 

	if (ESPSettings.ShowObjectives && GVars.GameState)
	{
		AReadyOrNotGameState* GameState = GVars.GameState;
		if (!GameState) return;

        TArray<AReportableActor*> AllReportableActors = GameState->AllReportableActors;
        for (AReportableActor* ReportableActor : AllReportableActors)
		{
	        if (!ReportableActor || !Utils::IsValidActor(ReportableActor) || !ReportableActor->bReportableEnabled) continue;

            FVector2D ObjectiveScreen;
            
            if (GVars.PlayerController->ProjectWorldLocationToScreen(ReportableActor->K2_GetActorLocation(), &ObjectiveScreen, true))
            {
                float osX = static_cast<float>(ObjectiveScreen.X);
                float osY = static_cast<float>(ObjectiveScreen.Y);
		        ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(osX, osY), 3, Colors::Gray);
				ImGui::GetBackgroundDrawList()->AddText(ImVec2(osX + 5, osY - 5), Colors::Gray, ReportableActor->ReportableName.ToString().c_str());
            }
	    }
	}

	TArray<AActor*> ActorsCopy = Level->Actors; // snapshot to prevent mid-iteration changes causing crashes
    for (AActor* Actor : ActorsCopy)
    {
    	if (!Actor) continue;

        if (ESPSettings.ShowTraps)
        {
	        FVector2D TrapScreen;

        	if (Actor->IsA(ATrapActor::StaticClass()) && GVars.PlayerController->ProjectWorldLocationToScreen(Actor->K2_GetActorLocation(), &TrapScreen, true))
        	{
                auto* Trap = static_cast<ATrapActor*>(Actor);
                if (!Trap || Trap->TrapStatus == ETrapState::TS_Disabled) continue;

                float tsX = static_cast<float>(TrapScreen.X);
                float tsY = static_cast<float>(TrapScreen.Y);
        		ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(tsX, tsY), 3, Colors::Red);
        		ImGui::GetBackgroundDrawList()->AddText(ImVec2(tsX + 5, tsY - 5), Colors::Red, "Trap");
        		continue;
        	}
        }

        IsPlayer = Actor->IsA(APlayerCharacter::StaticClass());
        IsSuspect = Actor->IsA(ASuspectCharacter::StaticClass());

        if (!IsPlayer && !IsSuspect && !Actor->IsA(ACivilianCharacter::StaticClass())) continue;

        auto* TargetActor = reinterpret_cast<AReadyOrNotCharacter*>(Actor);
        if (!TargetActor) continue;

        if (GVars.ReadyOrNotChar && GVars.ReadyOrNotChar == TargetActor) continue;

        if (TargetActor->bHasBeenReported) continue;

        if (IsSuspect) RenderColor = Utils::ConvertImVec4toU32(ESPSettings.SuspectColor);
        else if (IsPlayer) RenderColor = Utils::ConvertImVec4toU32(ESPSettings.TeamColor);
		else RenderColor = Utils::ConvertImVec4toU32(ESPSettings.CivilianColor);

        bool unreported = TargetActor->IsDeadOrUnconscious() || TargetActor->IsIncapacitated() || TargetActor->IsArrestedOrSurrendered() || TargetActor->bIsBeingArrested;
        if (unreported) RenderColor = Utils::ConvertImVec4toU32(ESPSettings.UnreportedColor);

        USkeletalMeshComponent* Mesh = TargetActor->Mesh;
        if (!Mesh) continue;

        if (!IsSuspect && Mesh->GetBoneName(45).ToString() == "Head")
        {
            memcpy(CivilianSkeletonBones, CivilianSkeletonBones_2, sizeof(CivilianSkeletonBones_2));
        }
        else
            memcpy(CivilianSkeletonBones, CivilianSkeletonBones_1, sizeof(CivilianSkeletonBones_1));

        if (IsSuspect && Mesh->GetBoneName(45).ToString() == "Head")
        {
            memcpy(SuspectSkeletonBones, SuspectSkeletonBones_2, sizeof(SuspectSkeletonBones_2));
        }
        else
            memcpy(SuspectSkeletonBones, SuspectSkeletonBones_1, sizeof(SuspectSkeletonBones_1));

        std::vector<FVector2D> BonePositions = {};

        bool bShowTeam = ESPSettings.ShowTeam && IsPlayer && TargetActor && TargetActor->PlayerState && TargetActor->PlayerState->GetPlayerName();
        for (auto& pair : IsSuspect ? SuspectSkeletonBones : CivilianSkeletonBones)
        {
            FName ParentName = Mesh->GetBoneName(pair.Parent);
			FName ChildName = Mesh->GetBoneName(pair.Child);

            FVector ParentPos = Mesh->GetBoneTransform(ParentName, ERelativeTransformSpace::RTS_World).Translation;
            FVector ChildPos = Mesh->GetBoneTransform(ChildName, ERelativeTransformSpace::RTS_World).Translation;
            FVector2D ParentScreen, ChildScreen, ActorScreen;

            if (GVars.PlayerController->ProjectWorldLocationToScreen(ParentPos, &ParentScreen, true) &&
                GVars.PlayerController->ProjectWorldLocationToScreen(ChildPos, &ChildScreen, true))
            {
                GVars.PlayerController->GetViewportSize(&ViewportX, &ViewportY);
                if (ParentScreen.X == 0.0f && ParentScreen.Y == 0.0f or ParentScreen.X > ViewportX or ParentScreen.Y > ViewportY) continue;
                ImGui::GetBackgroundDrawList()->AddLine(
                    ImVec2(static_cast<float>(ParentScreen.X), static_cast<float>(ParentScreen.Y)),
                    ImVec2(static_cast<float>(ChildScreen.X), static_cast<float>(ChildScreen.Y)),
                    RenderColor,
                    1.5f
                );
            }

            if (bShowTeam && GVars.PlayerController->ProjectWorldLocationToScreen(Actor->K2_GetActorLocation(), &ActorScreen, true))
            {
                ImGui::GetBackgroundDrawList()->AddText(
                    ImVec2(static_cast<float>(ActorScreen.X), static_cast<float>(ActorScreen.Y + 50)),
                    RenderColor,
                    TargetActor->PlayerState->GetPlayerName().ToString().c_str()
                );
            }
        }
    }
}