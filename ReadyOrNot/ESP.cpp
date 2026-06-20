#include "pch.h"

#include "Cheats.hpp"
#include "Utils.hpp"

enum class EActorCategory {
    Player,
    Suspect,
    Civilian,
    BaseTrap,
    DoorTrap,
    Objective,
    Unknown
};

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

int32 ViewportX = 0;
int32 ViewportY = 0;

static const std::unordered_map<EActorCategory, unsigned> ColorMap = {
    {EActorCategory::Player, Utils::ConvertImVec4toU32(ESPSettings.TeamColor)},
    {EActorCategory::Suspect, Utils::ConvertImVec4toU32(ESPSettings.SuspectColor)},
    {EActorCategory::Civilian, Utils::ConvertImVec4toU32(ESPSettings.CivilianColor)},
    {EActorCategory::Unknown, IM_COL32(255, 255, 255, 255)}
};
auto RenderColor = ColorMap.at(EActorCategory::Unknown);

static void ObjectiveESP(APlayerController* PlayerController, AReportableActor* Actor)
{
    if (Actor->bHasBeenReported) return;

    FVector2D ScreenCoords{};
    if (PlayerController->ProjectWorldLocationToScreen(Actor->K2_GetActorLocation(), &ScreenCoords, true))
    {
        float cX = static_cast<float>(ScreenCoords.X);
        float cY = static_cast<float>(ScreenCoords.Y);
		ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(cX, cY), 3, Colors::Gray);
		ImGui::GetBackgroundDrawList()->AddText(ImVec2(cX + 5, cY - 5), Colors::Gray, Actor->ReportableName.ToString().c_str());
    }
}

static void BaseTrapESP(APlayerController* PlayerController, ATrapActor* Actor)
{
    if (Actor->TrapStatus != ETrapState::TS_Live) return;

    FVector2D ScreenCoords{};
    if (PlayerController->ProjectWorldLocationToScreen(Actor->K2_GetActorLocation(), &ScreenCoords, true))
    {
        float cX = static_cast<float>(ScreenCoords.X);
        float cY = static_cast<float>(ScreenCoords.Y);
        ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(cX, cY), 3, Colors::Red);
        ImGui::GetBackgroundDrawList()->AddText(ImVec2(cX + 5, cY - 5), Colors::Red, "Trap");
    }
}

static void CharacterESP(APlayerController* PlayerController, AReadyOrNotCharacter* Actor, const EActorCategory ActorCategory)
{
    if (Actor->bHasBeenReported) return;

    switch (ActorCategory) {
    case EActorCategory::Player:
    case EActorCategory::Suspect:
    case EActorCategory::Civilian:
        break;
    default:
        return;
    }

    USkeletalMeshComponent* Mesh = Actor->Mesh;
    if (!Mesh) return;

    bool unreported = Actor->IsDeadOrUnconscious() || Actor->IsIncapacitated() || Actor->IsArrestedOrSurrendered() || Actor->bIsBeingArrested;
    if (unreported) RenderColor = RenderColor = Utils::ConvertImVec4toU32(ESPSettings.UnreportedColor);
    else RenderColor = ColorMap.at(ActorCategory);
    
    bool bIsSuspect = ActorCategory == EActorCategory::Suspect;
    bool bMeshPass = Mesh->GetBoneName(45).ToString() == "Head";
    if (!bIsSuspect && bMeshPass)
    {
        memcpy(CivilianSkeletonBones, CivilianSkeletonBones_2, sizeof(CivilianSkeletonBones_2));
    }
    else
        memcpy(CivilianSkeletonBones, CivilianSkeletonBones_1, sizeof(CivilianSkeletonBones_1));

    if (bIsSuspect && bMeshPass)
    {
        memcpy(SuspectSkeletonBones, SuspectSkeletonBones_2, sizeof(SuspectSkeletonBones_2));
    }
    else
        memcpy(SuspectSkeletonBones, SuspectSkeletonBones_1, sizeof(SuspectSkeletonBones_1));

    std::vector<FVector2D> BonePositions{};
    for (auto& pair : bIsSuspect ? SuspectSkeletonBones : CivilianSkeletonBones)
    {
        FName ParentName = Mesh->GetBoneName(pair.Parent);
        FName ChildName = Mesh->GetBoneName(pair.Child);

        FVector ParentPos = Mesh->GetBoneTransform(ParentName, ERelativeTransformSpace::RTS_World).Translation;
        FVector ChildPos = Mesh->GetBoneTransform(ChildName, ERelativeTransformSpace::RTS_World).Translation;
        FVector2D ParentScreen{}, ChildScreen{}, ActorScreen{};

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
    }
}

static void BombESP(APlayerController* PlayerController, ABombActor* Actor) {
    if (Actor->GetBombState() != EBombState::BS_Active) return;

    FVector2D ScreenCoords{};
    if (PlayerController->ProjectWorldLocationToScreen(Actor->K2_GetActorLocation(), &ScreenCoords, true))
    {
        const float cX = static_cast<float>(ScreenCoords.X);
        const float cY = static_cast<float>(ScreenCoords.Y);
        ImGui::GetBackgroundDrawList()->AddCircleFilled(ImVec2(cX, cY), 3, Colors::Gray);
        ImGui::GetBackgroundDrawList()->AddText(ImVec2(cX + 5, cY - 5), Colors::Gray, "Bomb");
    }
}

void Cheats::RenderESP()
{
    if (!GVars.PlayerController || !GVars.Level || !GVars.GameState) return;
    auto* PlayerController = GVars.PlayerController;

    if (ESPSettings.ShowObjectives) {
        auto Actors = GVars.GameState->AllReportableActors;
        for (auto* Actor : Actors)
        {
            if (!Utils::IsValidActor(Actor)) continue;
            ObjectiveESP(PlayerController, Actor);
        }
    }

    auto Actors = GVars.Level->Actors;
    for (auto* A : Actors) {
        if (!Utils::IsValidActor(A)) continue;

        if (A->IsA(ATrapActor::StaticClass())) {
            if (!ESPSettings.ShowTraps) continue;
            auto* Actor = static_cast<ATrapActor*>(A);
            BaseTrapESP(PlayerController, Actor);
        }
        else if (A->IsA(AReadyOrNotCharacter::StaticClass())) {
            auto Category = EActorCategory::Unknown;
            if (A->IsA(ABasePlayer_C::StaticClass())) {
                if (!ESPSettings.ShowTeam || A == GVars.ReadyOrNotChar) continue;
                Category = EActorCategory::Player;
            }
            else if (A->IsA(ASuspectCharacter::StaticClass())) {
                Category = EActorCategory::Suspect;
            }
            else if (A->IsA(ACivilianCharacter::StaticClass())) {
                Category = EActorCategory::Civilian;
            }
            auto* Actor = static_cast<AReadyOrNotCharacter*>(A);
            CharacterESP(PlayerController, Actor, Category);
        }
        else if (A->IsA(ABombActor::StaticClass())) {
            if (!ESPSettings.ShowObjectives) continue;
            auto* Actor = static_cast<ABombActor*>(A);
            BombESP(PlayerController, Actor);
        }
    }
}