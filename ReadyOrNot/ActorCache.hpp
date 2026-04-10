#pragma once

#include <vector>
#include <chrono>
#include <string>
#include <mutex>
#include <atomic>
#include <imgui.h>
#include <unordered_set>

#include <SDK.hpp>

// Actor categories
enum class EActorCategory {
    Player,
    Suspect,
    Civilian,
    BaseTrap,
    DoorTrap,
    Objective,
    Unknown
};

// Cached actor info structure
struct CachedActorInfo {
    SDK::AActor* Actor = nullptr;
    EActorCategory Category = EActorCategory::Unknown;
};

class ActorCache {
public:
    static ActorCache& GetInstance();

    void Initialize();
    void Update();
    void CacheActors();
    void ClearCacheDuringLevelTransition();

    // Access cached actors
    std::vector<CachedActorInfo> GetCachedActors() {
        std::lock_guard<std::mutex> lock(CacheMutex);
        return CachedActors;
    }

    std::vector<CachedActorInfo> GetCachedPlayers() {
        std::lock_guard<std::mutex> lock(CacheMutex);
        std::vector<CachedActorInfo> result;
        for (const auto& actor : CachedActors) {
            if (actor.Category == EActorCategory::Player) {
                result.push_back(actor);
            }
        }
        return result;
    }

    std::vector<CachedActorInfo> GetCachedSuspects() {
        std::lock_guard<std::mutex> lock(CacheMutex);
        std::vector<CachedActorInfo> result;
        for (const auto& actor : CachedActors) {
            if (actor.Category == EActorCategory::Suspect) {
                result.push_back(actor);
            }
        }
        return result;
    }

    std::vector<CachedActorInfo> GetCachedCivilians() {
        std::lock_guard<std::mutex> lock(CacheMutex);
        std::vector<CachedActorInfo> result;
        for (const auto& actor : CachedActors) {
            if (actor.Category == EActorCategory::Civilian) {
                result.push_back(actor);
            }
        }
        return result;
    }

    std::vector<CachedActorInfo> GetCachedObjectives() {
        std::lock_guard<std::mutex> lock(CacheMutex);
        std::vector<CachedActorInfo> result;
        for (const auto& actor : CachedActors) {
            if (actor.Category == EActorCategory::Objective) {
                result.push_back(actor);
            }
        }
        return result;
    }

private:
    ActorCache();
    ~ActorCache() = default;

    // Helper methods for processing specific actor types
    CachedActorInfo ProcessCharacter(SDK::AReadyOrNotCharacter* Character);
    CachedActorInfo ProcessGenericActor(SDK::AActor* Actor, EActorCategory Category);

    // Cache variables
    double LastCachedTime = 0.0;
    std::chrono::steady_clock::time_point LastRetryTime;
    std::mutex CacheMutex;
    std::atomic<bool> bCacheUpdateInProgress{ false };

    // Cached actors (double buffer for thread safety)
    std::vector<CachedActorInfo> CachedActors;
    std::vector<CachedActorInfo> BackBufferActors;

    // Cache settings
    const float CacheIntervalSeconds = 0.5f;
};
