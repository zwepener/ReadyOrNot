#include "ActorCache.hpp"

#include <algorithm>
#include <mutex>
#include <atomic>

#include <SDK.hpp>

#include "Utils.hpp"
#include "LocalPlayer.hpp"

using namespace SDK;

ActorCache& ActorCache::GetInstance() {
    static ActorCache instance;
    return instance;
}

ActorCache::ActorCache()
    : LastCachedTime(0.0),
    LastRetryTime(std::chrono::steady_clock::now()) {
}

void ActorCache::Initialize() {
    CachedActors.clear();
    BackBufferActors.clear();

    LastCachedTime = 0.0;
    LastRetryTime = std::chrono::steady_clock::now();
    bCacheUpdateInProgress.store(false);
}

void ActorCache::ClearCacheDuringLevelTransition() {
    std::lock_guard<std::mutex> lock(CacheMutex);

    CachedActors.clear();
    BackBufferActors.clear();

    LastCachedTime = 0.0;
    LastRetryTime = std::chrono::steady_clock::now();

    bCacheUpdateInProgress.store(false);
}

void ActorCache::Update() {
    if (bCacheUpdateInProgress.load()) return;

    auto* World = UWorld::GetWorld();
    if (!World) return;

    CheckForLevelTransition();
    extern std::atomic<bool> IsLevelTransitioning;
    if (IsLevelTransitioning.load()) {
        ClearCacheDuringLevelTransition();
        return;
    }

    auto* PlayerController = GVars.PlayerController;
    if (!PlayerController) return;

    auto* LocalPlayer = GVars.Pawn;
    if (!LocalPlayer || !Utils::IsValidActor(LocalPlayer)) return;

    double CurrentTime = UGameplayStatics::GetTimeSeconds(World);
    if (fabs(CurrentTime - LastCachedTime) > CacheIntervalSeconds && !bCacheUpdateInProgress.load()) {
        LastCachedTime = CurrentTime;

        CacheActors();
    }
}

void ActorCache::CacheActors() {
    if (bCacheUpdateInProgress.load()) return;

    bCacheUpdateInProgress.store(true);

    if (!GVars.Level) {
        bCacheUpdateInProgress.store(false);
        return;
    }

    extern std::atomic<bool> IsLevelTransitioning;
    if (IsLevelTransitioning.load()) {
        bCacheUpdateInProgress.store(false);
        return;
    }

    auto* PlayerController = GVars.PlayerController;
    if (!PlayerController) {
        bCacheUpdateInProgress.store(false);
        return;
    }

    auto* LocalPlayer = GVars.Pawn;
    if (!LocalPlayer || !Utils::IsValidActor(LocalPlayer)) {
        bCacheUpdateInProgress.store(false);
        return;
    }

    std::vector<CachedActorInfo> newActors;
    newActors.reserve(2048);

    auto Actors = GVars.Level->Actors;
    for (auto* Actor : Actors)
    {
        if (IsLevelTransitioning.load()) break;
        if (!Actor || !Utils::IsValidActor(Actor)) continue;

        if (Actor->IsA(AReadyOrNotCharacter::StaticClass())) {
            auto* Character = static_cast<AReadyOrNotCharacter*>(Actor);
            if (Character == LocalPlayer) continue;
            if ((Character->IsArrested() || Character->IsDeadOrUnconscious()) && Character->bHasBeenReported) continue;

            CachedActorInfo info = ProcessCharacter(Character);
            if (info.Actor && info.Category != EActorCategory::Unknown) {
                newActors.push_back(info);
            }
        }
        else if (Actor->IsA(AReportableActor::StaticClass())) {
            auto* Reportable = static_cast<AReportableActor*>(Actor);
            if (!Reportable->bReportableEnabled) continue;

            CachedActorInfo info = ProcessGenericActor(Reportable, EActorCategory::Objective);
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
        else if (Actor->IsA(ATrapActorAttachedToDoor::StaticClass())) {
            auto* Trap = static_cast<ATrapActorAttachedToDoor*>(Actor);
            if (Trap->TrapStatus != SDK::ETrapState::TS_Live) continue;

            CachedActorInfo info = ProcessGenericActor(Trap, EActorCategory::DoorTrap);
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
        else if (Actor->IsA(ATrapActor::StaticClass())) {
            auto* Trap = static_cast<ATrapActor*>(Actor);
            if (Trap->TrapStatus != SDK::ETrapState::TS_Live) continue;

            CachedActorInfo info = ProcessGenericActor(Trap, EActorCategory::BaseTrap);
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }

    // ==========================
    // Process Ready or Not Characters
    // ==========================
    /*{
        TArray<AActor*> FoundCharacters;
        UGameplayStatics::GetAllActorsOfClass(World, AReadyOrNotCharacter::StaticClass(), &FoundCharacters);

        for (AActor* A : FoundCharacters) {
            if (IsLevelTransitioning.load()) break;

            auto* Character = static_cast<AReadyOrNotCharacter*>(A);
            if (!Character || !Utils::IsValidActor(Character) || Character == LocalPlayer)
                continue;

            if ((Character->IsArrested() || Character->IsDeadOrUnconscious()) && Character->bHasBeenReported) continue;

            CachedActorInfo info = ProcessCharacter(Character, PlayerController, LocalPlayer);
            if (info.Actor && info.Category != EActorCategory::Unknown) {
                newActors.push_back(info);
            }
        }
    }*/

    // Search for Suspect and Civilian character classes
    /*{
        TArray<AActor*> FoundSuspects;
        UGameplayStatics::GetAllActorsOfClass(World, ASuspectCharacter::StaticClass(), &FoundSuspects);

        for (AActor* A : FoundSuspects) {
            if (IsLevelTransitioning.load()) break;

            auto* Character = static_cast<ASuspectCharacter*>(A);
            if (!Character || !Utils::IsValidActor(Character))
                continue;

            CachedActorInfo info = ProcessCharacter(Character, PlayerController, LocalPlayer);
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }*/

    /*{
        TArray<AActor*> FoundCivilians;
        UGameplayStatics::GetAllActorsOfClass(World, ACivilianCharacter::StaticClass(), &FoundCivilians);

        for (AActor* A : FoundCivilians) {
            if (IsLevelTransitioning.load()) break;

            auto* Character = static_cast<ACivilianCharacter*>(A);
            if (!Character || Character == LocalPlayer || !Utils::IsValidActor(Character))
                continue;

            CachedActorInfo info = ProcessCharacter(Character, PlayerController, LocalPlayer);
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }*/
    

    // ==========================
    // Process Objectives Actors
    // ==========================
    /*{
        TArray<AActor*> AllReportableActors;
        UGameplayStatics::GetAllActorsOfClass(World, AReportableActor::StaticClass(), &AllReportableActors);

        for (AActor* A : AllReportableActors) {
            if (IsLevelTransitioning.load()) break;

            auto* Reportable = static_cast<AReportableActor*>(A);
            if (!Reportable || !Utils::IsValidActor(Reportable) || !Reportable->bReportableEnabled) continue;

            CachedActorInfo info = ProcessGenericActor(Reportable, EActorCategory::Objective, Reportable->ReportableName.ToString().c_str());
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }*/

    // ==========================
    // Process Traps
    // ==========================  
    /*{
        TArray<AActor*> FoundTraps;
        UGameplayStatics::GetAllActorsOfClass(World, ATrapActorAttachedToDoor::StaticClass(), &FoundTraps);

        for (AActor* A : FoundTraps) {
            if (IsLevelTransitioning.load()) break;

            auto* Trap = static_cast<ATrapActorAttachedToDoor*>(A);
            if (!Trap || !Utils::IsValidActor(Trap) || Trap->TrapStatus == SDK::ETrapState::TS_Disabled)
                continue;

            CachedActorInfo info = ProcessGenericActor(Trap, EActorCategory::DoorTrap, "Trap");
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }*/

    /*{
        TArray<AActor*> FoundBaseTrapActors;
        UGameplayStatics::GetAllActorsOfClass(World, ATrapActor::StaticClass(), &FoundBaseTrapActors);

        for (AActor* A : FoundBaseTrapActors) {
            if (IsLevelTransitioning.load()) break;

            auto* Trap = static_cast<ATrapActor*>(A);
            if (!Trap || !Utils::IsValidActor(Trap) || Trap->TrapStatus == SDK::ETrapState::TS_Disabled)
                continue;

            if (Trap->IsA(ATrapActorAttachedToDoor::StaticClass()))
                continue;

            CachedActorInfo info = ProcessGenericActor(Trap, EActorCategory::BaseTrap, "Trap");
            if (info.Actor) {
                newActors.push_back(info);
            }
        }
    }*/
    
    {
        std::lock_guard<std::mutex> lock(CacheMutex);
        BackBufferActors.swap(newActors);
        CachedActors.swap(BackBufferActors);
    }

    bCacheUpdateInProgress.store(false);
}

// ==========================
// Per-type processors
// ==========================

CachedActorInfo ActorCache::ProcessCharacter(AReadyOrNotCharacter* Character) {
    CachedActorInfo info{};

    if (!Character || !Utils::IsValidActor(Character)) return info;

    info.Actor = Character;

    ETeamType Team = Character->GetTeam();
    AController* Controller = Character->GetController();

    bool isPlayerCharacter = Character->IsA(ABasePlayer_C::StaticClass()) ||
        (Controller && Controller->IsA(AReadyOrNotPlayerController::StaticClass()));

    if (isPlayerCharacter) {
        info.Category = EActorCategory::Player;
    }
    else {
        switch (Team) {
        case ETeamType::TT_SUSPECT:
            info.Category = EActorCategory::Suspect;
            break;
        case ETeamType::TT_CIVILIAN:
            info.Category = EActorCategory::Civilian;
            break;
        case ETeamType::TT_NONE:
        default:
            info.Category = EActorCategory::Unknown;
            break;
        }
    }

    return info;
}

CachedActorInfo ActorCache::ProcessGenericActor(AActor* Actor, EActorCategory Category) {
    CachedActorInfo info{};

    if (!Actor || !Utils::IsValidActor(Actor)) return info;

    info.Actor = Actor;
    info.Category = Category;

    return info;
}

