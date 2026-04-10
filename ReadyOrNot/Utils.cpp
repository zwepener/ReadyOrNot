#include "Engine.h"

using namespace SDK;

// can return nullptr
UWorld* Utils::GetWorldSafe() 
{
    UWorld* World = nullptr;
    int i = 0;
    while (i < 50) {
        i++;
        UEngine* Engine = UEngine::GetEngine();
        if (!Engine) {
            //printf("[Error] Engine not found!\n");
            Sleep(50);
            continue;
        }

        UGameViewportClient* Viewport = Engine->GameViewport;
        if (!Viewport) {
            //printf("[Error] GameViewport not found!\n");
            Sleep(50);
            continue;
        }

        World = Viewport->World;
        if (!World) {
            //printf("[Error] World not found!\n");
            Sleep(50);
            continue;
        }
		break; // Successfully obtained World
    }
    return World;
}

APlayerController* Utils::GetPlayerController()
{
    const uint16 MAX_TRIES = 50;
    const uint16 TIMEOUT_MS = 2000;

    const uint16 TRY_INTERVAL_MS = static_cast<uint16>(TIMEOUT_MS / MAX_TRIES);

	APlayerController* PlayerController = nullptr;
    for (int i = 0; i < 50; i++) {
        auto* World = UWorld::GetWorld();
        if (!World) return nullptr;

        auto* GameInstance = World->OwningGameInstance;
        if (!GameInstance) {
            //printf("[Error] GameInstance not found!\n");
            Sleep(TRY_INTERVAL_MS);
            continue;
        }

        if (GameInstance->LocalPlayers.Num() <= 0) {
            //printf("[Error] No LocalPlayers in GameInstance!\n");
            Sleep(TRY_INTERVAL_MS);
			continue;
        }

        auto* LocalPlayer = GameInstance->LocalPlayers[0];
        if (!LocalPlayer) {
            //printf("[Error] LocalPlayer is null!\n");
            Sleep(TRY_INTERVAL_MS);
			continue;
        }

        PlayerController = LocalPlayer->PlayerController;
        if (!PlayerController) {
            //printf("[Error] PlayerController not found!\n");
            Sleep(TRY_INTERVAL_MS);
			continue;
        }

        break;
    }
    return Utils::IsValidActor(PlayerController) ? PlayerController : nullptr;
}

unsigned Utils::ConvertImVec4toU32(ImVec4 Color)
{
    return IM_COL32((int)(Color.x * 255.0f), (int)(Color.y * 255.0f), (int)(Color.z * 255.0f), (int)(Color.w * 255.0f));
}

void Utils::PrintActors(const char* Exclude)
{
	ULevel* Level = GVars.Level;
	if (Level)
	{
        TArray<AActor*> Actors = Level->Actors;
        for (int i = 0; i < Actors.Num(); i++)
        {
            AActor* Actor = Actors[i];
            if (Actor)
            {
                if (!Utils::IsValidActor(Actor)) continue;
                if (Exclude && Actor->GetName().find(Exclude) != std::string::npos)
					continue;

                printf("Actor %d: %s - Class: %s\n", i, Actor->GetName().c_str(), Actor->Class->Name.ToString().c_str());
            }
		}
	}
}

FRotator Utils::VectorToRotation(const FVector& Vec)
{
    FRotator Rot;
    Rot.Yaw = std::atan2(Vec.Y, Vec.X) * (180.0 / std::numbers::pi);
    Rot.Pitch = std::atan2(Vec.Z, std::sqrt(Vec.X * Vec.X + Vec.Y * Vec.Y)) * (180.0 / std::numbers::pi);
    Rot.Roll = 0.0;
    return Rot;
}

FVector Utils::FRotatorToVector(const FRotator& Rot)
{
    double PitchRad = Rot.Pitch * (std::numbers::pi / 180.0);
    double YawRad = Rot.Yaw * (std::numbers::pi / 180.0);

    double CP = cos(PitchRad);
    double SP = sin(PitchRad);
    double CY = cos(YawRad);
    double SY = sin(YawRad);

    return FVector(
        CP * CY,   // X
        CP * SY,   // Y
        SP         // Z
    ).GetNormalized(); // normalize just in case
}

bool Utils::IsValidComponent(UActorComponent* Component) {
    return Component && Component->bIsActive && !Component->IsDefaultObject();
}

bool Utils::IsValidActor(AActor* Actor)
{
    if (!Actor) return false;

    //if (!IsValidComponent(Actor->RootComponent)) return false;

    if (!UKismetSystemLibrary::IsValid(Actor)) return false;

    if (!Actor->Class) return false;

    if (!Actor->GetLevel()) return false;

	if (!Actor->VTable) return false;

	if (Actor->bActorIsBeingDestroyed) return false;

    return true;
}

float Utils::GetFOVFromScreenCoords(const ImVec2& ScreenLocation)
{
    ImVec2 ScreenCenter(GVars.ScreenSize.x / 2.0f, GVars.ScreenSize.y / 2.0f);

    float DeltaX = ScreenLocation.x - ScreenCenter.x;
    float DeltaY = ScreenLocation.y - ScreenCenter.y;

    return std::sqrt(DeltaX * DeltaX + DeltaY * DeltaY);
}

ImVec2 Utils::FVector2DToImVec2(FVector2D Vector)
{
    float vX = static_cast<float>(Vector.X);
    float vY = static_cast<float>(Vector.Y);
	return ImVec2(vX, vY);
}

FRotator Utils::GetRotationToTarget(const FVector& Start, const FVector& Target)
{
    FVector Delta = Target - Start;
    Delta.Normalize(); // Important for safe calculations

    FRotator Rotation;
    Rotation.Pitch = std::atan2(Delta.Z, std::sqrt(Delta.X * Delta.X + Delta.Y * Delta.Y)) * (180.0f / std::numbers::pi);
    Rotation.Yaw = std::atan2(Delta.Y, Delta.X) * (180.0f / std::numbers::pi);
    Rotation.Roll = 0.0f;

    return Rotation;
}

FVector2D Utils::ImVec2ToFVector2D(ImVec2 Vector)
{
	return FVector2D(Vector.x, Vector.y);
}

AActor* Utils::GetBestTarget(float MaxFOV, std::string TargetBone)
{
    if (!GVars.World || !GVars.Level || !GVars.PlayerController || !GVars.PlayerController->PlayerCameraManager) return nullptr;
    auto* PlayerController = GVars.PlayerController;

    std::wstring WideString = UtfN::StringToWString(TargetBone);
    FName BoneName = UKismetStringLibrary::Conv_StringToName(WideString.c_str());

    AActor* BestTarget = nullptr;
    float BestFOV = MaxFOV;

    for (auto* A : GVars.Level->Actors)
    {
        if (!Utils::IsValidActor(A)) continue;
        if (!A->IsA(AReadyOrNotCharacter::StaticClass())) continue;

        auto* Character = static_cast<AReadyOrNotCharacter*>(A);

        bool canTarget = Character && !Character->IsDeadOrUnconscious() && !Character->IsIncapacitated() && !Character->IsArrested() && !Character->IsSurrendered();
        if (!canTarget) continue;

        // Get the target bone location
        FVector BoneLocation = Character->Mesh->GetBoneTransform(BoneName, ERelativeTransformSpace::RTS_World).Translation;

        FVector2D ScreenLocation;
        if (!PlayerController->ProjectWorldLocationToScreen(BoneLocation, &ScreenLocation, true)) continue;

        FVector2D ViewportSize = Utils::ImVec2ToFVector2D(GVars.ScreenSize);
        FVector2D ViewportCenter = ViewportSize / 2.0;
        FVector2D Delta = ScreenLocation - ViewportCenter;

        // Compute length manually
        float DeltaLength = static_cast<float>(std::sqrt(Delta.X * Delta.X + Delta.Y * Delta.Y));

        // Normalize by half the screen height
        float NormalizedOffset = static_cast<float>(DeltaLength / (ViewportSize.Y * 0.5f));
        float MaxFOVNormalized = MaxFOV / 90.0f;
        float FOV = NormalizedOffset * 90.0f;
        if (NormalizedOffset < MaxFOVNormalized && FOV < BestFOV)
        {
            BestFOV = FOV;
            BestTarget = A;
        }
    }
    
    return BestTarget;
}

BestTargetInfo Utils::GetBestTargetV2(float MaxFOV, std::string TargetBone) {
    BestTargetInfo Result{};

    if (!GVars.World || !GVars.Level || !GVars.POV) return Result;

    auto* PlayerController = GVars.PlayerController;
    if (!Utils::IsValidActor(PlayerController)) return Result;

    auto* ReadyOrNotChar = GVars.ReadyOrNotChar;
    if (!Utils::IsValidActor(ReadyOrNotChar)) return Result;

    FVector ReadyOrNotCharLocation = ReadyOrNotChar->K2_GetActorLocation();

    std::wstring WideString = UtfN::StringToWString(TargetBone);
    FName BoneName = UKismetStringLibrary::Conv_StringToName(WideString.c_str());

    FVector2D ViewportSize = Utils::ImVec2ToFVector2D(GVars.ScreenSize);
    FVector2D ViewportCenter = ViewportSize / 2.0;

    const float MaxFOVNormalized = MaxFOV / 90.0f;

    const double AngleWeight = 0.15;
    const double DistanceWeight = 0.05;
    const double MovementWeight = 0.05;

    float BestFOV = MaxFOV;

    double BestScore = DBL_MAX;

    auto Actors = GVars.Level->Actors;
    for (auto* A : Actors)
    {
        if (!Utils::IsValidActor(A)) continue;
        if (!A->IsA(ASuspectCharacter::StaticClass())) continue;

        auto* Character = static_cast<ASuspectCharacter*>(A);

        bool canTarget = Character && !Character->IsDeadOrUnconscious() && !Character->IsIncapacitated() && !Character->IsArrested() && !Character->IsSurrendered();
        if (!canTarget) continue;

        // Get the target bone location
        FVector BoneLocation = Character->Mesh->GetBoneTransform(BoneName, ERelativeTransformSpace::RTS_World).Translation;

        FVector2D ScreenLocation;
        if (!PlayerController->ProjectWorldLocationToScreen(BoneLocation, &ScreenLocation, true)) continue;

        FVector2D Delta = ScreenLocation - ViewportCenter;
        float DeltaLength = static_cast<float>(std::sqrt(Delta.X * Delta.X + Delta.Y * Delta.Y));

        // Normalize by half the screen height
        float NormalizedOffset = static_cast<float>(DeltaLength / (ViewportSize.Y * 0.5f));
        float FOV = NormalizedOffset * 90.0f;

        if ((NormalizedOffset > MaxFOVNormalized) || (FOV > BestFOV)) continue;

        const FVector RelativeVelocity = Character->GetVelocity() - ReadyOrNotChar->GetVelocity();
        const FVector FutureLocation = BoneLocation + RelativeVelocity * 0.05f;

        const float Distance = static_cast<float>(FutureLocation.GetDistanceToInMeters(GVars.POV->Location));

        //FRotator ViewRotation = PlayerController->GetControlRotation();
        //FVector ForwardVector = UKismetMathLibrary::GetForwardVector(ViewRotation);
        //FVector DirectionToTarget = (BoneLocation - ReadyOrNotCharLocation).GetNormalized();
        //double Angle = acosf(static_cast<float>(ForwardVector.Dot(DirectionToTarget))) * (180.0f / std::numbers::pi);

        //FVector TargetVelocity = Character->GetVelocity();
        //FVector RelativeVelocity = TargetVelocity - ReadyOrNotChar->GetVelocity();
        //FVector RelativeDirection = RelativeVelocity.GetNormalized();

        const double Score =
            /*(AngleWeight * Angle) +*/
            (/*DistanceWeight * */Distance)/* +
            (MovementWeight * RelativeDirection.Magnitude())*/;

        if (Score < BestScore) {
            BestFOV = FOV;
            BestScore = Score;
            
            Result.Actor = Character;
            Result.TargetPos = FutureLocation;
        }  
    }

    if (Result.Actor) {
        Result.TargetRot = UKismetMathLibrary::FindLookAtRotation(GVars.POV->Location, Result.TargetPos);
    }

    return Result;
}

void Utils::DrawFOV(float MaxFOV, float Thickness = 1.0f)
{
    FVector2D ViewportSize = Utils::ImVec2ToFVector2D(GVars.ScreenSize);
    FVector2D Center = ViewportSize * 0.5f;

    float MaxFOVNormalized = MaxFOV / 90.0f;
    float RadiusPixels = static_cast<float>(MaxFOVNormalized * (ViewportSize.Y * 0.5f));

    // Draw using ImGui (pixel radius)
    float cX = static_cast<float>(Center.X);
    float cY = static_cast<float>(Center.Y);
    ImGui::GetBackgroundDrawList()->AddCircle(ImVec2(cX, cY), RadiusPixels, IM_COL32(255, 0, 0, 255), 64, Thickness);
}

void Utils::Error(std::string msg)
{
    printf("[Error] %s\n", msg.c_str());
}

void cerrf(const char* Format, ...)
{
    va_list Args;
    va_start(Args, Format);

    // Print to stderr
    vfprintf(stderr, Format, Args);

    va_end(Args);
}

ACharacter* Utils::GetNearestCharacter(ETeam Team)
{
    if (!GVars.Level || !GVars.ReadyOrNotChar) return nullptr;
    ACharacter* NearestCharacter = nullptr;
    float NearestDistance = FLT_MAX;
    for (AActor* Actor : GVars.Level->Actors)
    {
        if (!Actor || !Utils::IsValidActor(Actor))
            continue;
        AReadyOrNotCharacter* ReadyOrNotChar;
        if (Actor->IsA(AReadyOrNotCharacter::StaticClass()))
        {
            ReadyOrNotChar = reinterpret_cast<AReadyOrNotCharacter*>(Actor);
            if (!ReadyOrNotChar)
                continue;
            bool bIsCivilian = ReadyOrNotChar->IsCivilian();
            bool bIsSuspect = ReadyOrNotChar->IsSuspect();
            if (Team == ETeam::TEAM_CIVILIAN && !bIsCivilian)
                continue;
            if (Team == ETeam::TEAM_SUSPECT && !bIsSuspect)
                continue;
            if (Team == ETeam::TEAM_SWAT && (bIsCivilian || bIsSuspect))
                continue;
        }
        else
            continue;
        FVector PlayerLocation = GVars.ReadyOrNotChar->K2_GetActorLocation();
        FVector TargetLocation = ReadyOrNotChar->K2_GetActorLocation();
        float Distance = static_cast<float>(PlayerLocation.GetDistanceTo(TargetLocation));
        if (Distance < NearestDistance)
        {
            NearestDistance = Distance;
            NearestCharacter = ReadyOrNotChar;
        }
    }
	return NearestCharacter;
}