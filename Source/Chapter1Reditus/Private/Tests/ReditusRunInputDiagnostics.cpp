#include "CoreMinimal.h"
#if WITH_EDITOR
#include "../../ATB/ReditusATBComponent.h"
#include "../../UI/ReditusBattleHUDPresenterComponent.h"
#include "../../UI/ReditusBattleHUDWidget.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Layout/WidgetPath.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"

namespace
{
    void InspectRunInput(const TArray<FString>& Args)
    {
        FString Report;
        if (FSlateApplication::IsInitialized())
        {
            auto& Slate=FSlateApplication::Get();
            auto Active=Slate.GetActiveTopLevelWindow();
            auto Focus=Slate.GetUserFocusedWidget(0);
            Report+=FString::Printf(TEXT("Active window: %s\nFocused widget: %s\n"),Active ? *Active->GetTitle().ToString() : TEXT("None"),Focus ? *Focus->GetTypeAsString() : TEXT("None"));
            FWidgetPath Path;
            if (Focus && Slate.GeneratePathToWidgetUnchecked(Focus.ToSharedRef(),Path,EVisibility::All))
            {
                Report+=FString::Printf(TEXT("Focus window: %s\n"),Path.TopLevelWindow ? *Path.TopLevelWindow->GetTitle().ToString() : TEXT("None"));
                for (int32 I=0;I<Path.Widgets.Num();++I) Report+=Path.Widgets[I].Widget->GetTypeAsString()+TEXT(" / ");
                Report+=TEXT("\n");
            }
        }
        if (GEngine) for (const auto& Context:GEngine->GetWorldContexts())
        {
            UWorld* World=Context.World();if (!World || World->WorldType!=EWorldType::PIE) continue;
            Report+=FString::Printf(TEXT("World paused: %d; dilation: %.6f; game time: %.3f\n"),UGameplayStatics::IsGamePaused(World),UGameplayStatics::GetGlobalTimeDilation(World),World->GetTimeSeconds());
            for (TActorIterator<AActor> It(World);It;++It) if (auto* Presenter=It->FindComponentByClass<UReditusBattleHUDPresenterComponent>())
            {
                auto* Clock=It->FindComponentByClass<UReditusATBComponent>();auto* HUD=Presenter->HUD;
                const auto View=Presenter->GetEscapeView();
                Report+=FString::Printf(TEXT("HUD: %s; focus strict/handoff: %d/%d; alternate: %d\nEscape phase: %d; progress: %.5f; recovery: %.3f\nClock pause: %d; effective pause: %d; running: %d\nRoute: %s\n"),
                    *GetNameSafe(HUD),HUD && HUD->HasGameInputFocus(),HUD && HUD->HasGameInputFocus(true),HUD && HUD->IsAlternateCommands(),int32(View.Phase),View.Progress,View.RecoveryRemaining,
                    Clock && Clock->bPaused,Clock && Clock->IsBattleClockPaused(),Clock && Clock->IsATBRunning(),*Presenter->LastRouteStatus);
                if (Clock) for (const auto& Unit:Clock->GetUnitStates()) Report+=FString::Printf(TEXT("%s: phase %d; gauge %.4f; cycle %d\n"),*GetNameSafe(Unit.Unit),int32(Unit.Phase),Unit.Gauge,Unit.CycleToken);
            }
        }
        FString Label=Args.Num()>0 ? Args[0] : TEXT("current");
        for (TCHAR& C:Label) if (!FChar::IsAlnum(C) && C!=TEXT('_')) C=TEXT('_');
        FFileHelper::SaveStringToFile(Report,*FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Temp/ReditusRunFocus"),Label+TEXT(".txt")));
        UE_LOG(LogTemp,Display,TEXT("Reditus Run input diagnostic: %s"),*Label);
    }
    void SendBattleKey(const TArray<FString>& Args)
    {
        if (Args.Num()<2 || !FSlateApplication::IsInitialized()) return;
        const FKey Key(*Args[0]);if (Key!=EKeys::LeftShift && Key!=EKeys::RightShift && Key!=EKeys::SpaceBar) return;
        auto& Slate=FSlateApplication::Get();
        const FKeyEvent Event(Key,Slate.GetModifierKeys(),0,false,0,0);
        if (Args[1]==TEXT("down")) Slate.ProcessKeyDownEvent(Event);
        else if (Args[1]==TEXT("up")) Slate.ProcessKeyUpEvent(Event);
    }
    FAutoConsoleCommand Inspect(TEXT("Reditus.DebugRunInput"),TEXT("Editor-only focus/escape/ATB snapshot, saved under Temp/ReditusRunFocus."),FConsoleCommandWithArgsDelegate::CreateStatic(&InspectRunInput));
    FAutoConsoleCommand BattleKeyCommand(TEXT("Reditus.DebugBattleKey"),TEXT("Editor-only LeftShift/RightShift/SpaceBar down/up through Slate for repeatable input checks."),FConsoleCommandWithArgsDelegate::CreateStatic(&SendBattleKey));
}
#endif
