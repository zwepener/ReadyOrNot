#include "Cheats.h"
#include "Utils.h"
#include <chrono>
#include <cmath>
#include <numbers>

void Cheats::Aimbot()
{
	if (!CVars.Aimbot) return;

	if (AimbotSettings.DrawFOV)
		Utils::DrawFOV(AimbotSettings.MaxFOV, AimbotSettings.FOVThickness);

	if (!GVars.POV || !GVars.PlayerController || !GVars.Level || !GVars.ReadyOrNotChar) return;

	if (AimbotSettings.RequireKeyHeld && !AimbotKeyDown) return;

	auto BestTarget = Utils::GetBestTargetV2(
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