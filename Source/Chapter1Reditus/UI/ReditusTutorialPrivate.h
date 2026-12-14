#pragma once

#include "ReditusMovementPrompt.h"

class FBoolProperty;

namespace ReditusMovementPrompt
{
    USaveGame* FindStorySave(const UWorld& World);
    const FBoolProperty* FindTutorialCompletionFlag(const USaveGame* SaveGame, EReditusTutorialLesson Lesson);
    UReditusMovementPromptSubsystem* FindSubsystem(const UObject* Context, APlayerController*& OutPlayer);
    UReditusBattleHUDWidget* FindLiveBattleHUD(const AActor& BattleController, const APlayerController& Player);
    FText BindingCaption(const FKey& Key);
    FKey ConfirmKey(const UReditusBattleHUDWidget& HUD, bool bGamepad);
    FKey BlockKey(const UReditusBattleHUDWidget& HUD, bool bGamepad);
}
