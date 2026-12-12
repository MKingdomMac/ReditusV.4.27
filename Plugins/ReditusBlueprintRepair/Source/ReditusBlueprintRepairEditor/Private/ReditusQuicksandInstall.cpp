#include "CoreMinimal.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "EdGraphSchema_K2.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Self.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace ReditusQuicksandInstallPrivate
{
    UEdGraphNode* Node(UBlueprint* BP, const TCHAR* Guid)
    {
        TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
        for (auto* G : Graphs) for (auto* N : G->Nodes)
            if (N && N->NodeGuid.ToString(EGuidFormats::Digits) == Guid) return N;
        return nullptr;
    }
    UK2Node_CallFunction* Call(UEdGraph* G, UFunction* F, int32 X, int32 Y)
    {
        auto* N = NewObject<UK2Node_CallFunction>(G, NAME_None, RF_Transactional);
        G->AddNode(N, false, false); N->CreateNewGuid(); N->SetFromFunction(F); N->AllocateDefaultPins();
        N->NodePosX = X; N->NodePosY = Y; N->NodeComment = TEXT("Quicksand: existing waypoint inventory / existing defeat flow"); return N;
    }
    bool Self(UK2Node_CallFunction* N, FName Input)
    {
        auto* G = N->GetGraph(); auto* S = NewObject<UK2Node_Self>(G, NAME_None, RF_Transactional);
        G->AddNode(S, false, false); S->CreateNewGuid(); S->AllocateDefaultPins(); S->NodePosX = N->NodePosX - 180; S->NodePosY = N->NodePosY + 80;
        return G->GetSchema()->TryCreateConnection(S->FindPin(UEdGraphSchema_K2::PN_Self), N->FindPin(Input));
    }
    bool ReplaceInput(UEdGraphPin* Input, UEdGraphPin* Value)
    {
        if (!Input || !Value) return false;
        Input->BreakAllPinLinks(); return Input->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(Value, Input);
    }
    FName PartyID(UDataTable* Table, UClass* Legacy)
    {
        if (!Table || !Legacy || !Table->GetRowStruct()) return NAME_None;
        FName Found;
        for (const auto& Row : Table->GetRowMap())
            for (TFieldIterator<FProperty> It(Table->GetRowStruct()); It; ++It)
            {
                FString Text; It->ExportTextItem(Text, It->ContainerPtrToValuePtr<void>(Row.Value), nullptr, nullptr, PPF_None);
                if (Text.Contains(Legacy->GetPathName()))
                { if (!Found.IsNone() && Found != Row.Key) return NAME_None; Found = Row.Key; }
            }
        if (!Found.IsNone()) return Found;
        // The current DT_PartyMembers no longer stores legacy classes. Its authored IDs
        // retain the standard BP_<ID>PlayerUnit asset stem; accept only a row that exists.
        if (!Legacy->GetPathName().StartsWith(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/"))) return NAME_None;
        FString Stem = Legacy->GetName();
        if (!Stem.RemoveFromStart(TEXT("BP_")) || !Stem.RemoveFromEnd(TEXT("_C")) || !Stem.RemoveFromEnd(TEXT("PlayerUnit"))) return NAME_None;
        const FName Candidate(*Stem);
        return Table->FindRowUnchecked(Candidate) ? Candidate : NAME_None;
    }
    void InstallQuicksand()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before repairing QuickSand.")); return; }
        auto* Controller = LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController"));
        auto* World = LoadObject<UWorld>(nullptr, TEXT("/Game/maps/QuickSand.QuickSand"));
        auto* Level = World && World->PersistentLevel ? World->PersistentLevel->GetLevelScriptBlueprint(true) : nullptr;
        auto* Library = LoadClass<UObject>(nullptr, TEXT("/Script/Chapter1Reditus.ReditusQuicksandLibrary"));
        auto* Party = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers"));
        UFunction* Count = Library ? Library->FindFunctionByName(TEXT("GetWaypointCount")) : nullptr;
        UFunction* Replay = Library ? Library->FindFunctionByName(TEXT("SpawnMissingWaypointDevices")) : nullptr;
        UFunction* Contact = Library ? Library->FindFunctionByName(TEXT("IsPlayerTouchingQuicksand")) : nullptr;
        UFunction* Depart = Controller && Controller->GeneratedClass ? Controller->GeneratedClass->FindFunctionByName(TEXT("TemporarilyRemovePartyMember")) : nullptr;
        UFunction* Return = Controller && Controller->GeneratedClass ? Controller->GeneratedClass->FindFunctionByName(TEXT("RestoreDepartedPartyMember")) : nullptr;
        if (!Controller || !Level || !Count || !Replay || !Contact || !Party || !Depart || !Return) { UE_LOG(LogTemp, Error, TEXT("Build Development Editor and reopen Unreal before repairing QuickSand; existing temporary-party helpers are required.")); return; }
        const FName Version(TEXT("ReditusQuicksandVersion"));
        if (Controller->GetOutermost()->GetMetaData()->GetValue(Controller, Version) == FString(TEXT("1")) &&
            Level->GetOutermost()->GetMetaData()->GetValue(Level, Version) == FString(TEXT("1")))
        { UE_LOG(LogTemp, Display, TEXT("REDITUS_QUICKSAND_ALREADY_INSTALLED")); return; }
        auto* Spawn = Node(Controller, TEXT("31A1C46A4D76F6DEC3FEEB84524795DE"));
        auto* Set = Node(Controller, TEXT("313B598743C9774241A009B9498EA2EC"));
        auto* Branch = Node(Controller, TEXT("6A2EC9D141D8F8E706E492B3CDB69A58"));
        auto* Compare = Cast<UK2Node_CallFunction>(Node(Controller, TEXT("03EB1FE948F780AD73A83482F09A1B34")));
        auto* Use = Node(Controller, TEXT("DB9FA99F428A4F45021B71AFC421298E"));
        auto* Amount = Node(Controller, TEXT("F12B0D484FB48D1DAFF40DB810F186C4"));
        auto* Details = Node(Controller, TEXT("837BE28D48255FBBF82F9C92D973655E"));
        auto* Restore = Node(Controller, TEXT("8471191542E4A66FF07B808CFDD997AA"));
        auto* RemoveAll = Node(Controller, TEXT("2914A7014D417CE654BBB8BA78992F7A"));
        auto* Overlap = Cast<UK2Node_CallFunction>(Node(Level, TEXT("68C964E44AB1DED1DFC5B3AB32324F74")));
        if (!Spawn || !Set || !Branch || !Compare || !Use || !Amount || !Details || !Restore || !RemoveAll || !Overlap ||
            Compare->FunctionReference.GetMemberName() != TEXT("NotEqual_IntInt") || Overlap->FunctionReference.GetMemberName() != TEXT("IsOverlappingActor") ||
            !Use->FindPin(TEXT("ItemID")) || !Details->FindPin(TEXT("item")) || !RemoveAll->FindPin(TEXT("item")) || !RemoveAll->FindPin(TEXT("amount")) || Spawn->FindPin(UEdGraphSchema_K2::PN_Execute)->LinkedTo.Num() != 1 ||
            !Set->FindPin(UEdGraphSchema_K2::PN_Then)->LinkedTo.Contains(Branch->FindPin(UEdGraphSchema_K2::PN_Execute)) ||
            !Branch->FindPin(UEdGraphSchema_K2::PN_Then)->LinkedTo.Contains(Use->FindPin(UEdGraphSchema_K2::PN_Execute)))
        { UE_LOG(LogTemp, Error, TEXT("Quicksand nodes differ from the audit; no edits made.")); return; }
        TArray<TPair<UK2Node_CallFunction*, FName>> PartyCalls;
        TArray<UEdGraph*> Graphs; Level->GetAllGraphs(Graphs);
        for (auto* G : Graphs) for (auto* N : G->Nodes) if (auto* C = Cast<UK2Node_CallFunction>(N))
        {
            const FName Function = C->FunctionReference.GetMemberName();
            if (Function != TEXT("AddCharacterIDToActiveParty") && Function != TEXT("RemoveFromParty")) continue;
            auto* Old = C->FindPin(TEXT("playerUnit")); auto* ID = C->FindPin(TEXT("CharacterID"));
            if (!Old || !Old->DefaultObject || !ID || ID->LinkedTo.Num() || (!ID->DefaultValue.IsEmpty() && ID->DefaultValue != TEXT("None"))) continue;
            const FName Match = PartyID(Party, Cast<UClass>(Old->DefaultObject));
            if (Match.IsNone()) { UE_LOG(LogTemp, Error, TEXT("An authored party class has no unique registry ID; no edits made.")); return; }
            PartyCalls.Emplace(C, Match);
        }
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBlueprintRepair/Quicksand") / FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        for (auto* P : {Controller->GetOutermost(), Level->GetOutermost()})
        {
            FString Source;
            if (!FPackageName::DoesPackageExist(P->GetName(), nullptr, &Source)) return;
            const FString Dest = Backup / P->GetName().Mid(1) + FPaths::GetExtension(Source, true);
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest), true);
            if (IFileManager::Get().Copy(*Dest, *Source, false) != COPY_OK) { UE_LOG(LogTemp, Error, TEXT("Could not back up QuickSand; no edits made.")); return; }
        }
        Controller->Modify(); Level->Modify(); bool OK = true;
        auto* G = Branch->GetGraph(); auto* Schema = G->GetSchema();
        auto* Actual = Call(G, Count, Compare->NodePosX - 250, Compare->NodePosY);
        OK = Self(Actual, TEXT("Controller"));
        Compare->SetFromFunction(UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Greater_IntInt"))); Compare->ReconstructNode();
        OK = ReplaceInput(Compare->FindPin(TEXT("A")), Actual->GetReturnValuePin()) && OK;
        Compare->FindPin(TEXT("B"))->DefaultValue = TEXT("0");
        auto* Previous = Spawn->FindPin(UEdGraphSchema_K2::PN_Execute)->LinkedTo[0];
        Spawn->FindPin(UEdGraphSchema_K2::PN_Execute)->BreakAllPinLinks();
        Branch->FindPin(UEdGraphSchema_K2::PN_Execute)->BreakAllPinLinks(); Branch->FindPin(UEdGraphSchema_K2::PN_Then)->BreakAllPinLinks();
        OK = Schema->TryCreateConnection(Previous, Branch->FindPin(UEdGraphSchema_K2::PN_Execute)) && OK;
        OK = Schema->TryCreateConnection(Branch->FindPin(UEdGraphSchema_K2::PN_Then), Spawn->FindPin(UEdGraphSchema_K2::PN_Execute)) && OK;
        OK = Schema->TryCreateConnection(Set->FindPin(UEdGraphSchema_K2::PN_Then), Use->FindPin(UEdGraphSchema_K2::PN_Execute)) && OK;
        Use->FindPin(TEXT("ItemID"))->DefaultValue = TEXT("WaypointItem"); Details->FindPin(TEXT("item"))->DefaultValue = TEXT("WaypointItem");
        auto* Spent = Call(G, AActor::StaticClass()->FindFunctionByName(TEXT("K2_DestroyActor")), Use->NodePosX + 220, Use->NodePosY + 180);
        auto* UsedItem = Use->FindPin(UEdGraphSchema_K2::PN_Self);
        if (!UsedItem || !UsedItem->LinkedTo.Num()) OK = false;
        else OK = Schema->TryCreateConnection(UsedItem->LinkedTo[0], Spent->FindPin(UEdGraphSchema_K2::PN_Self)) && OK;
        const auto AfterUse = Use->FindPin(UEdGraphSchema_K2::PN_Then)->LinkedTo;
        Use->FindPin(UEdGraphSchema_K2::PN_Then)->BreakAllPinLinks();
        OK = Schema->TryCreateConnection(Use->FindPin(UEdGraphSchema_K2::PN_Then), Spent->GetExecPin()) && OK;
        for (auto* P : AfterUse) OK = Schema->TryCreateConnection(Spent->GetThenPin(), P) && OK;
        auto* Remaining = Call(G, Count, Amount->NodePosX - 220, Amount->NodePosY + 150); OK = Self(Remaining, TEXT("Controller")) && OK;
        OK = ReplaceInput(Amount->FindPin(TEXT("amount")), Remaining->GetReturnValuePin()) && OK;
        auto* AllRemaining = Call(RemoveAll->GetGraph(), Count, RemoveAll->NodePosX - 250, RemoveAll->NodePosY + 150); OK = Self(AllRemaining, TEXT("Controller")) && OK;
        RemoveAll->FindPin(TEXT("item"))->DefaultValue = TEXT("WaypointItem");
        OK = ReplaceInput(RemoveAll->FindPin(TEXT("amount")), AllRemaining->GetReturnValuePin()) && OK;
        auto* ReplayCall = Call(Restore->GetGraph(), Replay, Restore->NodePosX + 230, Restore->NodePosY + 150); OK = Self(ReplayCall, TEXT("Controller")) && OK;
        Restore->FindPin(UEdGraphSchema_K2::PN_Then)->BreakAllPinLinks();
        OK = Restore->GetGraph()->GetSchema()->TryCreateConnection(Restore->FindPin(UEdGraphSchema_K2::PN_Then), ReplayCall->GetExecPin()) && OK;
        auto* Touch = Call(Overlap->GetGraph(), Contact, Overlap->NodePosX, Overlap->NodePosY + 250);
        // Original self is the player's QuickSandDead collision component; Other is the landscape.
        auto* OldSurface = Overlap->FindPin(TEXT("Other"));
        if (!OldSurface || !OldSurface->LinkedTo.Num()) OK = false;
        else
        {
            auto* LS = Overlap->GetGraph()->GetSchema();
            OK = LS->TryCreateConnection(OldSurface->LinkedTo[0], Touch->FindPin(TEXT("HazardSurface"))) && OK;
            const auto Dest = Overlap->GetReturnValuePin()->LinkedTo; Overlap->GetReturnValuePin()->BreakAllPinLinks();
            for (auto* P : Dest) OK = LS->TryCreateConnection(Touch->GetReturnValuePin(), P) && OK;
        }
        for (const auto& Pair : PartyCalls)
        {
            const bool Removing = Pair.Key->FunctionReference.GetMemberName() == TEXT("RemoveFromParty");
            Pair.Key->FindPin(TEXT("CharacterID"))->DefaultValue = Pair.Value.ToString();
            if (auto* Old = Pair.Key->FindPin(TEXT("playerUnit"))) { Old->DefaultObject = nullptr; Old->DefaultValue.Reset(); }
            Pair.Key->SetFromFunction(Removing ? Depart : Return); Pair.Key->ReconstructNode();
            if (auto* ID = Pair.Key->FindPin(TEXT("CharacterID"))) ID->DefaultValue = Pair.Value.ToString(); else OK = false;
        }
        if (!OK) { UE_LOG(LogTemp, Error, TEXT("Quicksand wiring failed; no assets saved. Backup: %s"), *Backup); return; }
        TArray<UPackage*> Packages;
        for (auto* BP : {Controller, static_cast<UBlueprint*>(Level)})
        {
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
            if (BP->Status == BS_Error) { UE_LOG(LogTemp, Error, TEXT("Quicksand Blueprint compile failed; no assets saved. Backup: %s"), *Backup); return; }
            BP->GetOutermost()->GetMetaData()->SetValue(BP, Version, TEXT("1")); BP->MarkPackageDirty(); Packages.Add(BP->GetOutermost());
        }
        if (!UEditorLoadingAndSavingUtils::SavePackages(Packages, true)) return;
        UE_LOG(LogTemp, Display, TEXT("REDITUS_QUICKSAND_SAVED: real waypoint count/consumption, duplicate-safe replay, foot contact into original death branch, %d authored party IDs. Backup: %s"), PartyCalls.Num(), *Backup);
    }
    FAutoConsoleCommand QuicksandInstall(TEXT("Reditus.RepairQuicksand"),
        TEXT("Back up QuickSand/controller; repair existing marker, hazard and party pins; compile/save. Does not replace AI or level geometry."), FConsoleCommandDelegate::CreateStatic(&InstallQuicksand));
}
