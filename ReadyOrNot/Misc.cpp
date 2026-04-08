#include <Windows.h>
#include <vector>

#define IMGUI_DEFINE_MATH_OPERATORS

#include "Cheats.h"
#include "Utils.h"

#include <SDK.hpp>

using namespace SDK;

TArray<AActor*> ActorsCopy;

std::vector<bool> CheatToggles;

ImVec2 CheatOptionsWindowSize = ImVec2(0, 0);

void Cheats::ToggleGodMode() {
	if (!GVars.PlayerController) return;
	if (!GVars.ReadyOrNotChar) return;
	auto* RONC = reinterpret_cast<APlayerCharacter*>(GVars.ReadyOrNotChar);
	if (RONC->bGodMode != CVars.GodMode)
	{
		if (GVars.PlayerController->HasAuthority())
		{
			RONC->Server_ToggleGodMode();
		}
		else
			RONC->ToggleGodMode();
	}
}

void Cheats::ToggleInfAmmo() {
	if (!GVars.ReadyOrNotChar || !GVars.ReadyOrNotChar->GetEquippedWeapon()) return;

	ABaseMagazineWeapon* Gun = GVars.ReadyOrNotChar->GetEquippedWeapon();
	Gun->bInfiniteAmmo = CVars.InfAmmo;
}

void Cheats::PenetrateWalls()
{
	if (!GVars.ReadyOrNotChar)
	{
		Utils::Error("Character Invalid: RemoveSpread ; Misc.cpp");
		return;
	}
	if (!GVars.ReadyOrNotChar->GetEquippedWeapon())
	{
		Utils::Error("Weapon Invalid: RemoveSpread ; Misc.cpp");
		return;
	}
	auto* Character = reinterpret_cast<APlayerCharacter*>(GVars.ReadyOrNotChar);
	auto* Gun = Character->GetEquippedWeapon();

	Gun->CurrentAmmoType.PenetrationDistance = 100000;
	Gun->CurrentAmmoType.PenetrationLevel = 10;
	Gun->PenetrationDistance = 10000; // Move this
}

void Cheats::RemoveSpread()
{
	if (!GVars.ReadyOrNotChar)
	{
		Utils::Error("Character Invalid: RemoveSpread ; Misc.cpp");
		return;
	}
	if (!GVars.ReadyOrNotChar->GetEquippedWeapon())
	{
		Utils::Error("Weapon Invalid: RemoveSpread ; Misc.cpp");
		return;
	}

	ABaseMagazineWeapon* Gun = GVars.ReadyOrNotChar->GetEquippedWeapon();

	// Spread removal
	Gun->SpreadPattern = FRotator();
	Gun->PendingSpread = FRotator();
	Gun->SpreadReturnRate = 0.0f;
	Gun->FirstShotSpread = 0.0f;
	Gun->VelocitySpreadMultiplier = 0.0f;
	Gun->VelocityRecoilMultiplier = 0.0f;
	Gun->ADSSpreadMultiplier = 0.0f;
	Gun->bIgnoreAmmoTypeSpread = true;
}

void Cheats::RemoveRecoil()
{
	if (!GVars.ReadyOrNotChar)
	{
		Utils::Error("Character Invalid: RemoveRecoil ; Misc.cpp");
		return;
	}
	if (!GVars.ReadyOrNotChar->GetEquippedWeapon())
	{
		Utils::Error("Weapon Invalid: RemoveRecoil ; Misc.cpp");
		return;
	}

	APlayerCharacter* Character = reinterpret_cast<APlayerCharacter*>(GVars.ReadyOrNotChar);
	ABaseMagazineWeapon * Gun = GVars.ReadyOrNotChar->GetEquippedWeapon();

	// Recoil removal
	Gun->RecoilMultiplierPitch = 0.0f;
	Gun->RecoilMultiplierYaw = 0.0f;
	Gun->FirstShotRecoil = 0.0f;
	Gun->RecoilFireStrength = 0.0f;
	Gun->RecoilFireStrengthFirst = 0.0f;
	Gun->RecoilAngleStrength = 0.0f;
	Gun->RecoilRandomness = 0.0f;
	Gun->RecoilFireADSModifier = 0.0f;
	Gun->RecoilAngleADSModifier = 0.0f;
	Gun->RecoilBuildupADSModifier = 0.0f;
	Gun->RecoilHasBuildup = false;
	Gun->RecoilBuildupDampStrength = 0.0f;
	Gun->Wobble = 0.0f;
	Gun->FirstShotRecoil = 0.0f;
	Gun->FirstShotResetTime = 0.0f;
	Gun->RecoilPattern = TArray<FRotator>();
	Gun->RecoilPositionBuildup = FVector();
	Gun->RecoilRotationBuildup = FRotator();
	Gun->VelocityRecoilMultiplier = 0.0f;
	Gun->ADSRecoilMultiplier = 0.0f;
	Gun->FireCameraShake = nullptr;
	Gun->FireCameraShakeInst = nullptr;
	Gun->Reload_CameraShake = nullptr;
	Gun->ReloadEmpty_CameraShake = nullptr;
	Gun->ProcRecoil_Trans = FVector();
	Gun->ProcRecoil_Rot = FRotator();
	Gun->ProcRecoil_Trans_Buildup = FVector();
	Gun->ProcRecoil_Rot_Buildup = FRotator();
	Gun->bCalculateProcRecoil = false;
	Gun->CurrentHighTimer = 0.0f;
	Gun->FireHighTimer = 0.0f;
	Gun->RecoilFireTime = 0.0f;
	Gun->RecoilReturnRate = 0.0f;
	Gun->RecoilReturnInterpSpeed = 0.0f;
	Gun->RecoilReturnPercentage = 0.0f;
	Gun->RecoilDampStrength = 0.0f;
	Character->WeaponBobRot = FRotator();
	Character->WeaponBobTrans = FVector();
	Gun->bUseFireLoopAnims = false;
	Character->CameraBobRot = FRotator();
	Character->CameraBobTrans = FVector();
	Character->MeshspaceRecoilMovementMultiplier = FVector();
	Character->RecoilSpeed = 0.0f;
}

void Cheats::GetAllEvidence()
{
	if (!GVars.Level || !GVars.ReadyOrNotChar) return;

	ActorsCopy = GVars.Level->Actors;
	if (!ActorsCopy || ActorsCopy.Num() == 0) return;

	TAllocatedArray<ABaseWeapon*> Weapons(40);

	for (AActor* Actor : ActorsCopy)
	{
		if (!Actor || !Utils::IsValidActor(Actor)) continue;
		
		if (Actor->IsA(ABaseWeapon::StaticClass()))
		{
			ABaseWeapon* Weapon = reinterpret_cast<ABaseWeapon*>(Actor);

			// Verify both weapon and component are valid
			if (Weapon && Weapon->EvidenceComponent && Weapon->EvidenceComponent->CanBeCollected())
			{
				Weapons.Add(Weapon);
			}
		}
	}

	for (int i = 0; i < Weapons.Num(); i++)
	{
		if (!Weapons[i]) continue;
		if (GVars.ReadyOrNotChar)
			GVars.ReadyOrNotChar->PickupEvidence(Weapons[i]);
	}
}

void Cheats::Lean()
{
	if (!GVars.ReadyOrNotChar) return;

	GVars.ReadyOrNotChar->QuickLeanAmount = 100000.0f;
	GVars.ReadyOrNotChar->QuickLeanIntensity = 1000000.0f;
}

void Cheats::UnlockDoors()
{
	if (!GVars.GameState) return;

	AReadyOrNotGameState* GameState = GVars.GameState;

	if (!GameState) return;

	for (ADoor* Door : GameState->AllDoors)
	{
		if (!Door) continue;

		Door->bLocked = false;
	}
}

void Cheats::NoClipToggle()
{
	if (!GVars.ReadyOrNotChar || !GVars.PlayerController)
	{
		Utils::Error("[ERROR]: NoClipToggle ; Invalid Player Character or Controller");
		return;
	}

	GVars.ReadyOrNotChar->GetMovementComponent()->MovementState.bCanFly = true;
	auto* RONMovementComponent = GVars.ReadyOrNotChar->CharacterMovement;
	auto* RONCharacter = GVars.ReadyOrNotChar;

	RONMovementComponent->SetMovementMode(EMovementMode::MOVE_Flying, 5);
	RONCharacter->CapsuleComponent->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
}

void Cheats::SurrenderAll(ETeam Team)
{
	if (!GVars.Level) return;
	ULevel* Level = GVars.Level;
	if (Level) {
		ActorsCopy = Level->Actors; // snapshot to prevent mid-iteration changes causing crashes
		if (!ActorsCopy || ActorsCopy.Num() == 0) return;
		
		for (AActor* Actor : ActorsCopy)
		{
			if (!Actor || !Utils::IsValidActor(Actor)) continue;
			if (Team == ETeam::TEAM_CIVILIAN && Actor->IsA(ACivilianCharacter::StaticClass()) || Team == ETeam::TEAM_SUSPECT && Actor->IsA(ASuspectCharacter::StaticClass()))
			{
				AReadyOrNotCharacter* Char = reinterpret_cast<AReadyOrNotCharacter*>(Actor);
				if (!Char) continue;
				if (Char->IsArrestedOrSurrendered()) continue; // Can't re-surrender already surrendered civilians or it will crash
				Char->OnRep_Surrendered();
				Char->bSurrendered = true;
				Char->bSurrenderComplete = true;
				Char->OnRep_Surrendered();
			}
		}
	}
}

void Cheats::AntiSway()
{
	SDK::ABaseMagazineWeapon* EquippedWeapon = nullptr;
	if (GVars.ReadyOrNotChar && (EquippedWeapon = GVars.ReadyOrNotChar->GetEquippedWeapon()))
	{
		EquippedWeapon->CameraBobScaleH = 0.0f;
		EquippedWeapon->DrawCameraShake = nullptr;
		EquippedWeapon->bCalculateProcRecoil = false;
		EquippedWeapon->InertiaDragStrafeRotation = 0.0f;
		EquippedWeapon->InertiaDragStrafeLocation = 0.0f;
		EquippedWeapon->InertiaDragAimLocation = 0.0f;
		EquippedWeapon->InertiaDragAimRotation = 0.0f;
		EquippedWeapon->CameraBobScaleV = 0.0f;
		EquippedWeapon->CameraBobSpeedScaleH = 0.0f;
		EquippedWeapon->CameraBobSpeedScaleV = 0.0f;
		EquippedWeapon->CameraBobAmplitudeBaseSpeed = 0.0f;
		EquippedWeapon->CameraBobAmplitudeWalkScale = 0.0f;
		EquippedWeapon->CameraBobAmplitudeSprintScale = 0.0f;
	}
}

void Cheats::GiveAchievements()
{
	if (!GVars.ReadyOrNotChar) return;

	AReadyOrNotPlayerState* PlayerState = reinterpret_cast<AReadyOrNotPlayerState*>(GVars.ReadyOrNotChar->PlayerState);

	for (int i = 0; i < 68; i++)
	{
		PlayerState->Client_GrantAchievement(static_cast<EAchievement>(i));
		if (i < 47)
			PlayerState->Client_IncreaseAchievementStat(static_cast<EAchievementStats>(i), 100000, GVars.ReadyOrNotChar, GVars.ReadyOrNotChar);
	}
	/*for (int i = 0; i < 47; i++)
	{
		PlayerState->Client_IncreaseAchievementStat(static_cast<EAchievementStats>(i), 100000, GVars.ReadyOrNotChar, GVars.ReadyOrNotChar);
	}*/
}