#include "pch.h"

#include "Cheats.hpp"
#include "Utils.hpp"

void Cheats::Aimbot()
{
	if (!CVars.Aimbot) return;

	if (AimbotSettings.DrawFOV)
		Utils::DrawFOV(AimbotSettings.MaxFOV, AimbotSettings.FOVThickness);

	if (!GVars.POV || !GVars.PlayerController || !GVars.Level || !GVars.ReadyOrNotChar) return;

	if (AimbotSettings.RequireKeyHeld && !AimbotKeyDown) return;

	auto BestTarget = Utils::GetBestTarget(
		AimbotSettings.MaxFOV,
		TextVars.AimbotBone
	);

	if (!BestTarget.Actor) return;

	const FVector CameraPos = GVars.POV->Location;
	const FVector TargetPos = BestTarget.TargetPos;

	const double Dist = CameraPos.GetDistanceToInMeters(TargetPos);
	if (AimbotSettings.MinDistance > Dist || Dist > AimbotSettings.MaxDistance) return;

	GVars.PlayerController->ControlRotation = BestTarget.TargetRot;
}