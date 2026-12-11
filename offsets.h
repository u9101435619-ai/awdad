#pragma once
#include <cstdint>
// -----------------------------------------------------------------------------
// OFFSETS (PATCH-ABHÄNGIG) - HIER AKTUALISIEREN
// -----------------------------------------------------------------------------
// Diese Werte sind Platzhalter. Für dein aktuelles Fortnite-Build musst du die
// Offsets eintragen (GWorld + ViewProjection sind Pflicht).
// Nur ESP: keine Schreib-Offsets, nur Lesen.
namespace offsets {
    inline constexpr std::uintptr_t GWorld = 0x0;               // <- PATCH (Pflicht)
    inline constexpr std::uintptr_t ViewProjection = 0x0;      // <- PATCH (Pflicht, Matrix4x4 / 64 bytes)

    inline constexpr std::uintptr_t GameInstance = 0x1D8;      // UWorld::OwningGameInstance
    inline constexpr std::uintptr_t LocalPlayers = 0x38;        // UGameInstance::LocalPlayers (TArray)
    inline constexpr std::uintptr_t LocalPlayer = 0x0;          // LocalPlayers[0]
    inline constexpr std::uintptr_t PlayerController = 0x30;    // UPlayer::PlayerController
    inline constexpr std::uintptr_t AcknowledgedPawn = 0x338;  // APlayerController::AcknowledgedPawn

    inline constexpr std::uintptr_t PlayerState = 0x2B0;        // APawn::PlayerState
    inline constexpr std::uintptr_t TeamIndex = 0x1211;         // AFortPlayerStateAthena::TeamIndex (Beispiel, int32)
    inline constexpr std::uintptr_t RootComponent = 0x198;      // AActor::RootComponent
    inline constexpr std::uintptr_t RelativeLocation = 0x120;   // USceneComponent::RelativeLocation
    inline constexpr std::uintptr_t Mesh = 0x318;               // ACharacter::Mesh

    inline constexpr std::uintptr_t PersistentLevel = 0x30;     // UWorld::PersistentLevel
    inline constexpr std::uintptr_t ActorArray = 0x98;          // ULevel::Actors TArray.Data
    inline constexpr std::uintptr_t ActorCount = 0xA0;          // ULevel::Actors TArray.Count
}

