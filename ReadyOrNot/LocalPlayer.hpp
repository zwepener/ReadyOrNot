#include <mutex>

#include <SDK.hpp>

#include "Utils.hpp"

using namespace SDK;

inline AReadyOrNotPlayerController* CachedARONPC = nullptr;
inline APlayerController* CachedAPC = nullptr;
inline AReadyOrNotCharacter* CachedARONCharacter = nullptr;
inline ABaseWeapon* CachedWeapon = nullptr;
inline UInventoryComponent* CachedInventoryComponent = nullptr;

inline std::string CurrentLevelName = "";
inline std::atomic<bool> IsLevelTransitioning{ false };
inline std::mutex LevelTransitionMutex;

// Force weapon cache invalidation
inline void InvalidateWeaponCache() {
    CachedWeapon = nullptr;
}

inline void CheckForLevelTransition() {
    const auto* World = UWorld::GetWorld();
    if (!World) return;

    std::string levelName = World->Name.ToString();
    std::lock_guard<std::mutex> lock(LevelTransitionMutex);

    if (levelName != CurrentLevelName) {
        IsLevelTransitioning.store(true);

        CachedAPC = nullptr;
        CachedARONPC = nullptr;
        CachedARONCharacter = nullptr;
        CachedWeapon = nullptr;
        CachedInventoryComponent = nullptr;

        printf("[LevelTransition] Level transition detected: %s -> %s\n", CurrentLevelName.c_str(), levelName.c_str());
        CurrentLevelName = levelName;

        std::thread([](std::atomic<bool>* flag) {
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            flag->store(false);
        }, &IsLevelTransitioning).detach();
    }
}

// ARONPC - Ready or Not Player Controller
inline AReadyOrNotPlayerController* GetARONPC() {
    CheckForLevelTransition();

    if (IsLevelTransitioning.load()) {
        return nullptr;
    }

    if (Utils::IsValidActor(CachedARONPC)) {
        return CachedARONPC;
    }

    CachedARONPC = nullptr;

    const UWorld* World = UWorld::GetWorld();
    if (!World) return nullptr;
    if (World->Name.ToString() == "Lobby_P" || World->Name.ToString() == "TransitionMap") return nullptr;

    UGameInstance* GameInstance = World->OwningGameInstance;
    if (!GameInstance || !GameInstance->LocalPlayers || GameInstance->LocalPlayers.Num() <= 0) return nullptr;

    const ULocalPlayer* LocalPlayer = GameInstance->LocalPlayers[0];
    if (!LocalPlayer || !LocalPlayer->PlayerController || !LocalPlayer->PlayerController->IsA(AReadyOrNotPlayerController::StaticClass())) return nullptr;

    auto ARONPC = static_cast<AReadyOrNotPlayerController*>(LocalPlayer->PlayerController);
    return Utils::IsValidActor(ARONPC) ? CachedARONPC = ARONPC : nullptr;
}

//APC = UE5 Player Controller
inline APlayerController* GetAPC() {
    // Check for level transitions first
    CheckForLevelTransition();

    if (IsLevelTransitioning.load()) return nullptr;

    if (Utils::IsValidActor(CachedAPC)) return CachedAPC;

    CachedAPC = nullptr;

    const UWorld* World = UWorld::GetWorld();
    if (!World) return nullptr;

    if (World->Name.ToString() == "Lobby_P" || World->Name.ToString() == "Level_Transition") return nullptr;

    UGameInstance* GameInstance = World->OwningGameInstance;
    if (!GameInstance || !GameInstance->LocalPlayers || GameInstance->LocalPlayers.Num() <= 0) return nullptr;

    const ULocalPlayer* LocalPlayer = GameInstance->LocalPlayers[0];
    if (!LocalPlayer || !LocalPlayer->PlayerController || !LocalPlayer->PlayerController->IsA(APlayerController::StaticClass())) return nullptr;

    auto APC = static_cast<APlayerController*>(LocalPlayer->PlayerController);
    return Utils::IsValidActor(APC) ? CachedAPC = APC : nullptr;
}

// ARON Character - Ready or Not Character
inline AReadyOrNotCharacter* GetARONCharacter() {
    if (IsLevelTransitioning.load()) {
        return nullptr;
    }

    if (Utils::IsValidActor(CachedARONCharacter)) {
        return CachedARONCharacter;
    }

    CachedARONCharacter = nullptr;

    AReadyOrNotPlayerController* LocalPC = GetARONPC();
    if (!Utils::IsValidActor(LocalPC)) return nullptr;

    if (!LocalPC->Character || !LocalPC->Character->IsA(AReadyOrNotCharacter::StaticClass())) return nullptr;

    auto ARONCharacter = static_cast<AReadyOrNotCharacter*>(LocalPC->Character);
    return Utils::IsValidActor(ARONCharacter) ? CachedARONCharacter = ARONCharacter : nullptr;
}

// Cached InventoryComponent
inline UInventoryComponent* GetInventoryComponent() {
    if (IsLevelTransitioning.load()) {
        return nullptr;
    }

    if (Utils::IsValidComponent(CachedInventoryComponent)) {
        return CachedInventoryComponent;
    }
    CachedInventoryComponent = nullptr;

    const UWorld* World = UWorld::GetWorld();
    if (!World) return nullptr;

    AReadyOrNotPlayerController* PlayerController = GetARONPC();
    if (!Utils::IsValidActor(PlayerController)) return nullptr;

    AReadyOrNotCharacter* ReadyOrNotCharacter = GetARONCharacter();
    if (!Utils::IsValidActor(ReadyOrNotCharacter)) return nullptr;

    UInventoryComponent* Inventory = ReadyOrNotCharacter->InventoryComp;
    if (Utils::IsValidComponent(Inventory)) {
        CachedInventoryComponent = Inventory;
    }

    return CachedInventoryComponent;
}

inline ABaseWeapon* GetCurrentWeapon() {
    if (IsLevelTransitioning.load()) {
        return nullptr;
    }

    if (Utils::IsValidActor(CachedWeapon)) {
        return CachedWeapon;
    }

    CachedWeapon = nullptr;

    AReadyOrNotCharacter* ARONCharacter = GetARONCharacter();
    if (!Utils::IsValidActor(ARONCharacter))
        return nullptr;

    ABaseWeapon* CurrentWeapon = nullptr;

    UInventoryComponent* InventoryComp = GetInventoryComponent();
    if (Utils::IsValidComponent(InventoryComp)) {
        ABaseItem* EquippedItem = InventoryComp->GetEquippedItem();
        if (Utils::IsValidActor(EquippedItem) && EquippedItem->IsA(ABaseWeapon::StaticClass())) {
            CurrentWeapon = static_cast<ABaseWeapon*>(EquippedItem);
            if (Utils::IsValidActor(CurrentWeapon)) {
                CachedWeapon = CurrentWeapon;
                return CachedWeapon;
            }
        }
    }

    return nullptr;
}
