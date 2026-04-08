#include "Cheats.h"
#include "Utils.h"
#include <chrono>
#include <cmath>
#include <numbers>

bool Init = false;

void Cheats::Aimbot()
{
	if (!CVars.Aimbot) return;

	if (AimbotSettings.DrawFOV)
		Utils::DrawFOV(AimbotSettings.MaxFOV, AimbotSettings.FOVThickness);

	if (!GVars.POV || !GVars.PlayerController || !GVars.Level || !GVars.ReadyOrNotChar) return;

	if (AimbotSettings.RequireKeyHeld && !AimbotKeyDown)
		return;

	std::wstring WideString = UtfN::StringToWString(TextVars.AimbotBone);
	FName BoneName = UKismetStringLibrary::Conv_StringToName(WideString.c_str());

	AActor* Target = Utils::GetBestTarget(
		GVars.PlayerController,
		AimbotSettings.MaxFOV,
		TextVars.AimbotBone
	);

	if (!Target) return;

	FVector CameraPos = GVars.POV->Location;
	FVector TargetPos = ((AReadyOrNotCharacter*)Target)->Mesh->GetBoneTransform(BoneName, ERelativeTransformSpace::RTS_World).Translation;

	double Dist = CameraPos.GetDistanceToInMeters(TargetPos);

	if (AimbotSettings.MinDistance > Dist || Dist > AimbotSettings.MaxDistance) return;

	FVector AngleDiff = {
	TargetPos.X - CameraPos.X,
	TargetPos.Y - CameraPos.Y,
	TargetPos.Z - CameraPos.Z
	};

	// compute desired yaw/pitch from AngleDiff
	float DesiredYaw = (float)(atan2(AngleDiff.Y, AngleDiff.X) * 180.0f / std::numbers::pi);
	float DesiredPitch = (float)(atan2(AngleDiff.Z, std::sqrt(AngleDiff.X * AngleDiff.X + AngleDiff.Y * AngleDiff.Y)) * 180.0f / std::numbers::pi);

	GVars.PlayerController->ControlRotation.Yaw = DesiredYaw;
	GVars.PlayerController->ControlRotation.Pitch = DesiredPitch;
}