#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_MakeStruct.h"
#include "K2Node_VariableGet.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/StrongObjectPtr.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }
namespace ReditusBridgeResumeRepair
{
    bool Good;
    template<class T> T* Add(UEdGraph* G, const TCHAR* Name, int32 X, int32 Y)
    {
        auto* N = NewObject<T>(G, Name, RF_Transactional); G->AddNode(N, false, false);
        N->CreateNewGuid(); N->PostPlacedNewNode(); N->NodePosX = X; N->NodePosY = Y; return N;
    }
    UEdGraphPin* Pin(UEdGraphNode* N, FName Name) { return N ? N->FindPin(Name) : nullptr; }
    void Link(UEdGraphPin* A, UEdGraphPin* B)
    { if (!A || !B || !A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A, B)) Good = false; }
    UK2Node_VariableGet* Get(UEdGraph* G, FName Name, const TCHAR* ID, int32 X, int32 Y, UClass* Owner = nullptr)
    {
        auto* N = Add<UK2Node_VariableGet>(G, ID, X, Y);
        if (Owner) N->VariableReference.SetExternalMember(Name, Owner); else N->VariableReference.SetSelfMember(Name);
        N->AllocateDefaultPins(); return N;
    }
    UK2Node_CallFunction* Call(UEdGraph* G, UClass* Owner, FName Name, const TCHAR* ID, int32 X, int32 Y)
    {
        auto* F = Owner ? Owner->FindFunctionByName(Name) : nullptr;
        if (!F) { Good = false; return nullptr; }
        auto* N = Add<UK2Node_CallFunction>(G, ID, X, Y); N->SetFromFunction(F); N->AllocateDefaultPins(); return N;
    }
    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        TStrongObjectPtr<UBlueprint> BP(LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController")));
        UClass* Base = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleBase.BP_BattleBase_C"));
        UClass* Enemy = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase_C"));
        UClass* ATB = FindObject<UClass>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusATBComponent"));
        auto* Effect = FindObject<UScriptStruct>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusATBTimingEffect"));
        if (!BP.IsValid() || !Base || !Enemy || !ATB || !Effect) return;
        const FName Version(TEXT("ReditusBridgeResumeVersion")), Function(TEXT("RegisterCurrentBattleATBUnits"));
        if (FString(BP->GetOutermost()->GetMetaData()->GetValue(BP.Get(), Version)) == TEXT("1"))
        { UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_RESUME_ALREADY_REPAIRED")); return; }
        for (auto* G : BP->FunctionGraphs) if (G->GetFName() == Function) return;
        UEdGraphNode* Start = nullptr; UEdGraphNode* Before = nullptr;
        for (auto* G : BP->UbergraphPages) for (auto* N : G->Nodes)
        { if (N->GetName() == TEXT("K2Node_CallFunction_224")) Start = N; if (N->GetName() == TEXT("K2Node_CallFunction_389")) Before = N; }
        auto* Input = Pin(Start, TEXT("execute")); auto* Output = Pin(Before, TEXT("then"));
        if (!Input || !Output || Input->LinkedTo.Num() != 1 || Input->LinkedTo[0] != Output) return;
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBridgeEquipment") / FDateTime::Now().ToString(TEXT("Resume_%Y%m%d_%H%M%S"));
        FString File, Text; if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &File)) return;
        IFileManager::Get().MakeDirectory(*Backup, true);
        FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*BP->GetPathName()), TJsonWriterFactory<>::Create(&Text));
        if (IFileManager::Get().Copy(*(Backup / TEXT("BP_BattleController.uasset")), *File, false) != COPY_OK ||
            !FFileHelper::SaveStringToFile(Text, *(Backup / TEXT("controller.loaded.json")))) return;
        BP->Modify(); Good = true;
        auto* G = FBlueprintEditorUtils::CreateNewGraph(BP.Get(), Function, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
        FBlueprintEditorUtils::AddFunctionGraph<UFunction>(BP.Get(), G, true, nullptr);
        UK2Node_FunctionEntry* Entry = nullptr;
        for (auto* N : G->Nodes) if (auto* E = Cast<UK2Node_FunctionEntry>(N)) Entry = E;
        if (!Entry) return;
        Entry->AddExtraFlags(FUNC_Public | FUNC_BlueprintCallable); Entry->MetaData.Category = FText::FromString(TEXT("Reditus|Story|Bridge Rescue"));
        auto* Battle = Get(G, TEXT("currentBattle"), TEXT("BridgeResume_Battle"), 0, 220);
        auto* Units = Get(G, TEXT("AllUnits"), TEXT("BridgeResume_Units"), 250, 220, Base);
        auto* Clock = Get(G, TEXT("ReditusATB"), TEXT("BridgeResume_Clock"), 520, 350);
        Link(Pin(Battle, TEXT("currentBattle")), Pin(Units, TEXT("self")));
        auto* Loop = Add<UK2Node_MacroInstance>(G, TEXT("BridgeResume_ForEach"), 500, 0);
        Loop->SetMacroGraph(LoadObject<UEdGraph>(nullptr, TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros:ForEachLoop"))); Loop->AllocateDefaultPins();
        Link(Pin(Entry, TEXT("then")), Pin(Loop, TEXT("Exec"))); Link(Pin(Units, TEXT("AllUnits")), Pin(Loop, TEXT("Array")));
        auto* Register = Call(G, ATB, TEXT("RegisterUnit"), TEXT("BridgeResume_Register"), 800, 0);
        Link(Pin(Loop, TEXT("LoopBody")), Pin(Register, TEXT("execute"))); Link(Pin(Loop, TEXT("Array Element")), Pin(Register, TEXT("Unit")));
        Link(Pin(Clock, TEXT("ReditusATB")), Pin(Register, TEXT("self")));
        auto* Cast = Add<UK2Node_DynamicCast>(G, TEXT("BridgeResume_Enemy"), 1050, 0); Cast->TargetType = Enemy; Cast->AllocateDefaultPins();
        Link(Pin(Register, TEXT("then")), Pin(Cast, TEXT("execute"))); Link(Pin(Loop, TEXT("Array Element")), Pin(Cast, TEXT("Object")));
        auto* Timing = Call(G, ATB, TEXT("AddOrUpdateTimingEffect"), TEXT("BridgeResume_EnemyTiming"), 1540, 0);
        Link(Pin(Cast, TEXT("then")), Pin(Timing, TEXT("execute"))); Link(Cast->GetCastResultPin(), Pin(Timing, TEXT("Unit"))); Link(Pin(Clock, TEXT("ReditusATB")), Pin(Timing, TEXT("self")));
        auto* Make = Add<UK2Node_MakeStruct>(G, TEXT("BridgeResume_Timing"), 1270, 330); Make->StructType = Effect; Make->AllocateDefaultPins();
        Pin(Make, TEXT("SourceID"))->DefaultValue = TEXT("EnemyPacing");
        auto* Pace = Get(G, TEXT("Effect Gauge Multiplier"), TEXT("BridgeResume_Pacing"), 1000, 550);
        Link(Pin(Pace, TEXT("Effect Gauge Multiplier")), Pin(Make, TEXT("GaugeMultiplier"))); Link(Pin(Make, Effect->GetFName()), Pin(Timing, TEXT("Effect")));
        if (!Good) { UE_LOG(LogTemp, Error, TEXT("Bridge resume graph link failed")); return; }
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP.Get()); FKismetEditorUtilities::CompileBlueprint(BP.Get());
        if (BP->Status == BS_Error) return;
        auto* Hook = Call(Start->GetGraph(), BP->GeneratedClass, Function, TEXT("BridgeResume_BeforeStartATB"), Start->NodePosX - 260, Start->NodePosY - 170);
        Output->BreakLinkTo(Input); Link(Output, Pin(Hook, TEXT("execute"))); Link(Pin(Hook, TEXT("then")), Input);
        if (!Good) return;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP.Get()); FKismetEditorUtilities::CompileBlueprint(BP.Get());
        if (BP->Status == BS_Error) return;
        BP->GetOutermost()->GetMetaData()->SetValue(BP.Get(), Version, TEXT("1")); BP->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()}, true))
            UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_RESUME_SAVED: refresh live roster before StartATB; backup %s"), *Backup);
    }

    void GuardLegacyHUD()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        TStrongObjectPtr<UBlueprint> BP(LoadObject<UBlueprint>(nullptr, TEXT("/Game/Sequence/AugustusAlmostDead.AugustusAlmostDead:SequenceDirector")));
        if (!BP.IsValid()) return;
        const FName Version(TEXT("ReditusBridgeHUDGuardVersion"));
        if (FString(BP->GetOutermost()->GetMetaData()->GetValue(BP.Get(), Version)) == TEXT("1"))
        { UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_HUD_GUARD_ALREADY_REPAIRED")); return; }
        UEdGraphNode* First = nullptr; UEdGraphNode* Last = nullptr; UEdGraphNode* Next = nullptr; UEdGraphNode* UI = nullptr;
        for (auto* G : BP->UbergraphPages) for (auto* N : G->Nodes)
        {
            if (N->GetName() == TEXT("K2Node_CallFunction_5")) First = N;
            if (N->GetName() == TEXT("K2Node_CallFunction_8")) Last = N;
            if (N->GetName() == TEXT("K2Node_CallFunction_16")) Next = N;
            if (N->GetName() == TEXT("K2Node_VariableGet_21")) UI = N;
        }
        auto* In = Pin(First, TEXT("execute")); auto* End = Pin(Last, TEXT("then")); auto* Continue = Pin(Next, TEXT("execute")); auto* Object = Pin(UI, TEXT("battleUI"));
        if (!In || In->LinkedTo.Num() != 1 || !End || End->LinkedTo.Num() != 1 || End->LinkedTo[0] != Continue || !Object) return;
        FString File, Text; if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &File)) return;
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBridgeEquipment") / FDateTime::Now().ToString(TEXT("SequenceGuard_%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup, true);
        FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*BP->GetPathName()), TJsonWriterFactory<>::Create(&Text));
        if (IFileManager::Get().Copy(*(Backup / TEXT("AugustusAlmostDead.uasset")), *File, false) != COPY_OK ||
            !FFileHelper::SaveStringToFile(Text, *(Backup / TEXT("director.loaded.json")))) return;
        BP->Modify(); Good = true;
        auto* G = First->GetGraph(); auto* Before = In->LinkedTo[0];
        auto* Valid = Call(G, UKismetSystemLibrary::StaticClass(), TEXT("IsValid"), TEXT("BridgeResume_ValidLegacyHUD"), First->NodePosX - 500, First->NodePosY + 180);
        auto* Guard = Add<UK2Node_IfThenElse>(G, TEXT("BridgeResume_OnlyLegacyHUD"), First->NodePosX - 260, First->NodePosY); Guard->AllocateDefaultPins();
        Link(Object, Pin(Valid, TEXT("Object"))); Link(Pin(Valid, TEXT("ReturnValue")), Guard->GetConditionPin());
        Before->BreakLinkTo(In); Link(Before, Guard->GetExecPin()); Link(Guard->GetThenPin(), In); Link(Guard->GetElsePin(), Continue);
        if (!Good) return;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP.Get()); FKismetEditorUtilities::CompileBlueprint(BP.Get());
        if (BP->Status == BS_Error) return;
        BP->GetOutermost()->GetMetaData()->SetValue(BP.Get(), Version, TEXT("1")); BP->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()}, true))
            UE_LOG(LogTemp, Display, TEXT("REDITUS_BRIDGE_HUD_GUARD_SAVED: skip obsolete HUD cleanup when native HUD is in use; backup %s"), *Backup);
    }
}
static FAutoConsoleCommand BridgeResumeRepairCommand(TEXT("Reditus.RepairBridgeResume"), TEXT("Back up, compile and save an editable ATB roster refresh at battle resume."),
    FConsoleCommandDelegate::CreateStatic(&ReditusBridgeResumeRepair::Repair));
static FAutoConsoleCommand BridgeHUDGuardCommand(TEXT("Reditus.GuardBridgeLegacyHUD"), TEXT("Back up and guard the bridge sequence's obsolete HUD cleanup without changing its equipment or dialogue logic."),
    FConsoleCommandDelegate::CreateStatic(&ReditusBridgeResumeRepair::GuardLegacyHUD));
