#include "ReditusStoryQuestLibrary.h"
#include "ReditusQuestAsset.h"
#include "ReditusQuestCatalog.h"
#include "ReditusQuestGraph.h"
#include "ReditusQuestGraphCompiler.h"
#include "ReditusStoryQuestReferences.h"
#include "AssetRegistryModule.h"
#include "Dom/JsonObject.h"
#include "EdGraphSchema_K2.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/LevelScriptBlueprint.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CastByteToEnum.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "ScopedTransaction.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/Package.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "FileHelpers.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }

namespace ReditusStoryMigration
{
    const TCHAR* ControllerPath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController");
    const TCHAR* SavePath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGSaveGame.BP_JRPGSaveGame");
    const TCHAR* InstancePath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGGameInstance.BP_JRPGGameInstance");
    FString BackupRoot;
    TSet<FString> BackedUp;
    int32 Changes=0;
    FString Failure;

    UEdGraphPin* Pin(UEdGraphNode* Node,FName Name) { return Node ? Node->FindPin(Name) : nullptr; }
    bool Fail(const FString& Message) { Failure=Message; UE_LOG(LogTemp,Error,TEXT("Story migration: %s"),*Message); return false; }
    bool Backup(UPackage* Package)
    {
        if (!Package || BackedUp.Contains(Package->GetName())) return Package!=nullptr;
        FString Filename;
        if (!FPackageName::DoesPackageExist(Package->GetName(),nullptr,&Filename)) return true;
        const FString Dest=BackupRoot/Package->GetName().Mid(1)+FPaths::GetExtension(Filename,true);
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
        if (IFileManager::Get().Copy(*Dest,*Filename,false)!=COPY_OK) return Fail(TEXT("Could not back up ")+Filename);
        BackedUp.Add(Package->GetName()); return true;
    }
    bool Save(UPackage* Package)
    {
        Package->MarkPackageDirty();
        if (!UEditorLoadingAndSavingUtils::SavePackages({Package},true)) return Fail(TEXT("Could not save ")+Package->GetName());
        return true;
    }
    bool CompileSave(UBlueprint* BP)
    {
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
        FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status==BS_Error) return Fail(TEXT("Blueprint did not compile: ")+BP->GetPathName());
        BP->GetOutermost()->GetMetaData()->SetValue(BP,TEXT("ReditusStoryCallsVersion"),TEXT("3"));
        return Save(BP->GetOutermost());
    }
    bool Link(UEdGraphPin* A,UEdGraphPin* B)
    {
        if (!A || !B) return Fail(TEXT("Missing expected pin while wiring a story call."));
        const auto* Schema=A->GetOwningNode()->GetGraph()->GetSchema();
        return Schema->TryCreateConnection(A,B) || Fail(A->GetOwningNode()->GetName()+TEXT(".")+A->PinName.ToString()+TEXT(" -> ")+B->GetOwningNode()->GetName()+TEXT(".")+B->PinName.ToString());
    }
    bool Move(UEdGraphPin* Old,UEdGraphPin* New)
    {
        if (!Old) return true;
        if (!New) return Old->LinkedTo.Num()==0 || Fail(TEXT("No destination for connected pin ")+Old->PinName.ToString());
        const auto Links=Old->LinkedTo; Old->BreakAllPinLinks();
        for (auto* Other:Links) if (!Link(New,Other)) return false;
        if (Old->Direction==EGPD_Input)
        { New->DefaultValue=Old->DefaultValue; New->DefaultTextValue=Old->DefaultTextValue; New->DefaultObject=Old->DefaultObject; }
        return true;
    }
    bool CopyInput(UEdGraphPin* Source,UEdGraphPin* Input)
    {
        if (!Source || !Input) return Fail(TEXT("Missing story input pin."));
        if (Source->Direction==EGPD_Output) return Link(Source,Input);
        if (Source->LinkedTo.Num()) return Link(Source->LinkedTo[0],Input);
        Input->DefaultValue=Source->DefaultValue; Input->DefaultObject=Source->DefaultObject; Input->DefaultTextValue=Source->DefaultTextValue;
        return true;
    }
    template<class T> T* Node(UEdGraph* Graph,int32 X,int32 Y)
    {
        auto* N=NewObject<T>(Graph,NAME_None,RF_Transactional);
        Graph->AddNode(N,false,false); N->CreateNewGuid(); N->NodePosX=X; N->NodePosY=Y; N->PostPlacedNewNode(); return N;
    }
    UK2Node_CallFunction* Call(UEdGraph* Graph,FName Function,int32 X,int32 Y)
    {
        UFunction* F=UReditusStoryQuestLibrary::StaticClass()->FindFunctionByName(Function);
        if (!F) { Fail(TEXT("Missing native function ")+Function.ToString()); return nullptr; }
        auto* N=Node<UK2Node_CallFunction>(Graph,X,Y); N->SetFromFunction(F); N->AllocateDefaultPins(); return N;
    }
    UEdGraphPin* StatusEnum(UK2Node_CallFunction* N,UEnum* Enum)
    {
        if (!Enum) { Fail(TEXT("Missing original quest status enum.")); return nullptr; }
        auto* Cast=Node<UK2Node_CastByteToEnum>(N->GetGraph(),N->NodePosX+230,N->NodePosY+130);
        Cast->Enum=Enum; Cast->bSafe=true; Cast->AllocateDefaultPins();
        return Link(Pin(N,TEXT("questStatus")),Pin(Cast,TEXT("Byte"))) ? Pin(Cast,UEdGraphSchema_K2::PN_ReturnValue) : nullptr;
    }
    bool SetQuestInput(UK2Node_CallFunction* N,UEdGraphPin* Original)
    {
        auto* Quest=Pin(N,TEXT("Quest")); if (!Quest || !Original) return Fail(TEXT("Missing quest selector."));
        if (Original->Direction==EGPD_Input && Original->LinkedTo.Num()==0)
        {
            auto* Class=Cast<UClass>(Original->DefaultObject);
            if (!Class) return true; // An unconfigured, unused legacy node stays unavailable.
            const auto Handle=UReditusStoryQuestLibrary::ResolveStoryQuest(Class);
            if (!Handle.DataTable) return Fail(TEXT("No catalog mapping for ")+Class->GetPathName());
            FString Error;
            return ReditusStoryQuestReferences::Write(Quest,Handle,Error) || Fail(Error);
        }
        auto* Resolve=Call(N->GetGraph(),TEXT("ResolveStoryQuest"),N->NodePosX-260,N->NodePosY+160);
        return Resolve && CopyInput(Original,Pin(Resolve,TEXT("OriginalQuest"))) && Link(Pin(Resolve,UEdGraphSchema_K2::PN_ReturnValue),Quest);
    }
    FName NewFunction(FName Old)
    {
        if (Old==TEXT("AddQuest")) return TEXT("AddStoryQuest");
        if (Old==TEXT("UpdateQuest")) return TEXT("UpdateStoryQuest");
        if (Old==TEXT("DeliverQuest")) return TEXT("DeliverStoryQuest");
        if (Old==TEXT("GetQuestStatus")) return TEXT("GetStoryQuestStatus");
        if (Old==TEXT("IsQuestAvailable")) return TEXT("IsStoryQuestAvailable");
        if (Old==TEXT("UpdateItemQuests")) return TEXT("RefreshStoryQuestInventory");
        if (Old==TEXT("UpdateHuntingQuests")) return TEXT("ReportStoryEnemyDefeated");
        return NAME_None;
    }
    bool ReplaceCall(UK2Node_CallFunction* Old,UClass* Controller)
    {
        UFunction* Target=Old->GetTargetFunction();
        UClass* Owner=Target ? Target->GetOuterUClass() : Old->FunctionReference.GetMemberParentClass();
        // ResolveMember commonly returns the Blueprint's skeleton class in the
        // editor. Skeleton and generated classes are siblings, not subclasses.
        if (!Owner || (!Owner->IsChildOf(Controller) && Owner->ClassGeneratedBy!=Controller->ClassGeneratedBy)) return true;
        const FName Function=NewFunction(Old->GetFunctionName()); if (Function.IsNone()) return true;
        auto* N=Call(Old->GetGraph(),Function,Old->NodePosX,Old->NodePosY);
        if (!N) return false;
        if (Pin(Old,TEXT("quest")) && !SetQuestInput(N,Pin(Old,TEXT("quest")))) return false;
        if (auto* Context=Pin(Old,UEdGraphSchema_K2::PN_Self))
            if (!CopyInput(Context,Pin(N,TEXT("WorldContextObject")))) return false;
        for (auto* P:Old->Pins)
        {
            if (!P || P->PinName==TEXT("quest") || P->PinName==UEdGraphSchema_K2::PN_Self) continue;
            // The new subsystem refreshes every active inventory objective from
            // authoritative balances; the old per-item optimization is redundant.
            if (Old->GetFunctionName()==TEXT("UpdateItemQuests") && P->PinName==TEXT("item"))
            { P->BreakAllPinLinks(); continue; }
            if (P->PinName==TEXT("questStatus"))
            {
                auto* EnumPin=StatusEnum(N,Cast<UEnum>(P->PinType.PinSubCategoryObject.Get()));
                if (!EnumPin || !Move(P,EnumPin)) return false;
            }
            else
            {
                const FName Name=P->PinName==TEXT("Show Quest Rewards") ? FName(TEXT("ShowQuestRewards")) : P->PinName;
                if (!Move(P,Pin(N,Name))) return false;
            }
        }
        Old->GetGraph()->RemoveNode(Old); ++Changes; return true;
    }

    bool ReplaceDirectReads(UEdGraph* Graph)
    {
        const auto Nodes=Graph->Nodes;
        for (auto* Raw:Nodes)
        {
            auto* Getter=Cast<UK2Node_VariableGet>(Raw); if (!Getter) continue;
            const FName Name=Getter->VariableReference.GetMemberName();
            if (Name!=TEXT("activeQuests") && Name!=TEXT("completedQuests")) continue;
            auto* Value=Pin(Getter,Name); if (!Value) continue;
            const auto Uses=Value->LinkedTo;
            for (auto* Use:Uses)
            {
                auto* Old=Cast<UK2Node_CallFunction>(Use->GetOwningNode()); if (!Old) continue;
                const bool Map=Name==TEXT("activeQuests") && Old->GetFunctionName()==TEXT("Map_Find");
                const bool Array=Name==TEXT("completedQuests") && Old->GetFunctionName()==TEXT("Array_Contains");
                if (!Map && !Array) continue;
                auto* N=Call(Graph,Map ? TEXT("GetStoryQuestProgress") : TEXT("IsStoryQuestCompleted"),Old->NodePosX,Old->NodePosY);
                if (!N || !CopyInput(Pin(Getter,UEdGraphSchema_K2::PN_Self),Pin(N,TEXT("WorldContextObject"))) ||
                    !CopyInput(Pin(Old,Map ? TEXT("Key") : TEXT("ItemToFind")),Pin(N,TEXT("OriginalQuest")))) return false;
                if (Map && !Move(Pin(Old,TEXT("Value")),Pin(N,TEXT("Value")))) return false;
                if (!Move(Pin(Old,UEdGraphSchema_K2::PN_ReturnValue),Pin(N,Map ? TEXT("Found") : UEdGraphSchema_K2::PN_ReturnValue))) return false;
                Old->BreakAllNodeLinks(); Graph->RemoveNode(Old); ++Changes;
            }
        }
        return true;
    }

    bool WrapFunction(UBlueprint* BP,FName Name)
    {
        UEdGraph* Graph=nullptr;
        for (auto* G:BP->FunctionGraphs) if (G && G->GetFName()==Name) Graph=G;
        if (!Graph) return Fail(TEXT("Missing controller function ")+Name.ToString());
        UK2Node_FunctionEntry* Entry=nullptr; UK2Node_FunctionResult* Result=nullptr;
        for (auto* N:Graph->Nodes) { if (auto* E=Cast<UK2Node_FunctionEntry>(N)) Entry=E; if (!Result) Result=Cast<UK2Node_FunctionResult>(N); }
        FName Function=NewFunction(Name);
        if (Name==TEXT("UpdateItemQuests")) Function=TEXT("RefreshStoryQuestInventory");
        if (Name==TEXT("UpdateHuntingQuests")) Function=TEXT("ReportStoryEnemyDefeated");
        if (!Entry || Function.IsNone()) return Fail(TEXT("Missing function entry."));
        auto* N=Call(Graph,Function,Entry->NodePosX+300,Entry->NodePosY);
        if (!N) return false;
        if (Pin(Entry,TEXT("quest")) && !SetQuestInput(N,Pin(Entry,TEXT("quest")))) return false;
        for (const FName Param:{FName(TEXT("stepsProgress")),FName(TEXT("overrideProgress")),FName(TEXT("ignoreNotification")),FName(TEXT("IsNotDeliverable")),FName(TEXT("killedUnit"))})
            if (Pin(Entry,Param) && !CopyInput(Pin(Entry,Param),Pin(N,Param))) return false;
        Pin(Entry,UEdGraphSchema_K2::PN_Then)->BreakAllPinLinks();
        if (Name==TEXT("IsQuestAvailable"))
        {
            if (!Result) return Fail(TEXT("Missing availability return."));
            Pin(Result,TEXT("isAvailable"))->BreakAllPinLinks();
            Pin(Result,UEdGraphSchema_K2::PN_Execute)->BreakAllPinLinks();
            if (!Link(Pin(Entry,UEdGraphSchema_K2::PN_Then),Pin(N,UEdGraphSchema_K2::PN_Execute)) ||
                !Link(Pin(N,UEdGraphSchema_K2::PN_Then),Pin(Result,UEdGraphSchema_K2::PN_Execute)) ||
                !Link(Pin(N,TEXT("isAvailable")),Pin(Result,TEXT("isAvailable")))) return false;
        }
        else
        {
            if (!Link(Pin(Entry,UEdGraphSchema_K2::PN_Then),Pin(N,UEdGraphSchema_K2::PN_Execute))) return false;
            if (Name==TEXT("GetQuestStatus"))
            {
                if (!Result) return Fail(TEXT("Missing quest status return."));
                auto* Out=Pin(Result,TEXT("questStatus"));
                UEnum* Enum=Out ? Cast<UEnum>(Out->PinType.PinSubCategoryObject.Get()) : nullptr;
                auto* Cast=StatusEnum(N,Enum); if (!Cast) return false;
                Out->BreakAllPinLinks(); Pin(Result,UEdGraphSchema_K2::PN_Execute)->BreakAllPinLinks();
                if (!Link(Cast,Out) || !Link(Pin(N,UEdGraphSchema_K2::PN_Then),Pin(Result,UEdGraphSchema_K2::PN_Execute))) return false;
            }
        }
        ++Changes; return true;
    }
    bool WrapEvents(UBlueprint* BP)
    {
        for (auto* G:BP->UbergraphPages)
        {
            const auto Nodes=G->Nodes;
            for (auto* Raw:Nodes) if (auto* Event=Cast<UK2Node_CustomEvent>(Raw))
            {
                if (Event->CustomFunctionName!=TEXT("AddQuest") && Event->CustomFunctionName!=TEXT("DeliverQuest")) continue;
                auto* N=Call(G,NewFunction(Event->CustomFunctionName),Event->NodePosX+300,Event->NodePosY);
                if (!N || !SetQuestInput(N,Pin(Event,TEXT("quest")))) return false;
                if (auto* Show=Pin(Event,TEXT("Show Quest Rewards"))) if (!CopyInput(Show,Pin(N,TEXT("ShowQuestRewards")))) return false;
                Pin(Event,UEdGraphSchema_K2::PN_Then)->BreakAllPinLinks();
                if (!Link(Pin(Event,UEdGraphSchema_K2::PN_Then),Pin(N,UEdGraphSchema_K2::PN_Execute))) return false;
                ++Changes;
            }
        }
        return true;
    }
    // The menu and the in-game loader both pass the chosen save to LoadThisGame.
    // The game instance's own LoadGameFromSlot reads BP_AudioSaveFile.
    bool HookStoryLoad(UBlueprint* BP)
    {
        UK2Node_CustomEvent* Load=nullptr;
        UK2Node_CallFunction* Read=nullptr;
        for (auto* Graph:BP->UbergraphPages) for (auto* Node:Graph->Nodes)
        {
            auto* Event=Cast<UK2Node_CustomEvent>(Node);
            if (Event && Event->CustomFunctionName==TEXT("LoadThisGame")) Load=Event;
            auto* Function=Cast<UK2Node_CallFunction>(Node);
            if (Function && Function->GetFunctionName()==TEXT("ReadStoryQuestSave"))
            {
                if (Read) return Fail(TEXT("Multiple story save readers in the game instance."));
                Read=Function;
            }
        }
        auto* Start=Pin(Load,UEdGraphSchema_K2::PN_Then);
        auto* Slot=Pin(Load,TEXT("jRPGSaveGame"));
        if (!Start || !Slot || Start->LinkedTo.Num()!=1) return Fail(TEXT("Unexpected LoadThisGame event."));
        if (Read)
        {
            auto* In=Pin(Read,UEdGraphSchema_K2::PN_Execute);
            auto* SaveObject=Pin(Read,TEXT("SaveGameObject"));
            auto* Out=Pin(Read,UEdGraphSchema_K2::PN_Then);
            if (!In || !SaveObject || !Out || In->LinkedTo.Num()!=1 || SaveObject->LinkedTo.Num()!=1 || Out->LinkedTo.Num()!=1)
                return Fail(TEXT("Unexpected quest restore wiring."));
            if (In->LinkedTo[0]==Start && SaveObject->LinkedTo[0]==Slot) return true;
            // Upgrade only the known old audio hookup. Preserve its downstream cast.
            auto* Old=Cast<UK2Node_CallFunction>(In->LinkedTo[0]->GetOwningNode());
            auto* Name=Pin(Old,TEXT("SlotName"));
            if (!Name || Name->DefaultValue!=TEXT("BP_AudioSaveFile") || Old->GetFunctionName()!=TEXT("LoadGameFromSlot")
                || SaveObject->LinkedTo[0]->GetOwningNode()!=Old)
                return Fail(TEXT("Unexpected previous quest save source."));
            In->BreakAllPinLinks();
            if (!Move(Out,Pin(Old,UEdGraphSchema_K2::PN_Then))) return false;
            FBlueprintEditorUtils::RemoveNode(BP,Read,true);
        }
        auto* Reader=Call(Load->GetGraph(),TEXT("ReadStoryQuestSave"),Load->NodePosX,Load->NodePosY);
        Load->NodePosX-=384;
        if (!Reader || !Link(Slot,Pin(Reader,TEXT("SaveGameObject"))) ||
            !Move(Start,Pin(Reader,UEdGraphSchema_K2::PN_Then)) ||
            !Link(Start,Pin(Reader,UEdGraphSchema_K2::PN_Execute))) return false;
        ++Changes;
        return true;
    }

    bool SaveHooks(UBlueprint* BP)
    {
        TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
        for (auto* G:Graphs)
        {
            const auto Nodes=G->Nodes;
            for (auto* Raw:Nodes)
            {
                if (auto* Old=Cast<UK2Node_CallFunction>(Raw))
                {
                    const FName Name=Old->GetFunctionName();
                    if (Name==TEXT("SaveGameToSlot"))
                    {
                        auto* N=Call(G,TEXT("WriteStoryQuestSave"),Old->NodePosX-500,Old->NodePosY);
                        auto* Guard=Node<UK2Node_IfThenElse>(G,Old->NodePosX-220,Old->NodePosY); Guard->AllocateDefaultPins();
                        if (!N || !CopyInput(Pin(Old,TEXT("SaveGameObject")),Pin(N,TEXT("SaveGameObject"))) ||
                            !Move(Pin(Old,UEdGraphSchema_K2::PN_Execute),Pin(N,UEdGraphSchema_K2::PN_Execute)) ||
                            !Link(Pin(N,UEdGraphSchema_K2::PN_Then),Pin(Guard,UEdGraphSchema_K2::PN_Execute)) ||
                            !Link(Pin(N,UEdGraphSchema_K2::PN_ReturnValue),Pin(Guard,UEdGraphSchema_K2::PN_Condition)) ||
                            !Link(Pin(Guard,UEdGraphSchema_K2::PN_Then),Pin(Old,UEdGraphSchema_K2::PN_Execute))) return false;
                        ++Changes;
                    }
                }
                if (auto* Event=Cast<UK2Node_CustomEvent>(Raw)) if (Event->CustomFunctionName==TEXT("OnNewGameStarted"))
                {
                    auto* N=Call(G,TEXT("ResetStoryQuests"),Event->NodePosX+250,Event->NodePosY);
                    if (!N || !Move(Pin(Event,UEdGraphSchema_K2::PN_Then),Pin(N,UEdGraphSchema_K2::PN_Then)) ||
                        !Link(Pin(Event,UEdGraphSchema_K2::PN_Then),Pin(N,UEdGraphSchema_K2::PN_Execute))) return false;
                    ++Changes;
                }
            }
        }
        return true;
    }

    void Begin(const TCHAR* Objective)
    {
        Failure.Reset(); Changes=0; BackedUp.Reset();
        BackupRoot=FPaths::ProjectSavedDir()/TEXT("ReditusStoryMigration")/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))/Objective;
        IFileManager::Get().MakeDirectory(*BackupRoot,true);
    }

    void Definitions()
    {
        if (GEditor && GEditor->PlayWorld) { Fail(TEXT("Stop Play before migrating story definitions.")); return; }
        Begin(TEXT("Definitions"));
        auto& Registry=FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
        Registry.ScanPathsSynchronous({TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Quests")},true);
        TArray<FAssetData> Assets;
        Registry.GetAssetsByPath(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Quests"),Assets,true);
        TArray<UBlueprint*> Quests;
        for (const auto& Asset:Assets) if (Asset.AssetClass==TEXT("Blueprint"))
        {
            auto* BP=Cast<UBlueprint>(Asset.GetAsset());
            auto* CDO=BP && BP->GeneratedClass ? BP->GeneratedClass->GetDefaultObject() : nullptr;
            auto* Title=CDO ? FindFProperty<FTextProperty>(CDO->GetClass(),TEXT("name")) : nullptr;
            if (!Title || Title->GetPropertyValue_InContainer(CDO).IsEmpty()) continue;
            auto* Rewards=FindFProperty<FStructProperty>(CDO->GetClass(),TEXT("questRewards"));
            if (!Rewards) { Fail(TEXT("Missing rewards: ")+BP->GetPathName()); return; }
            for (TFieldIterator<FProperty> It(Rewards->Struct); It; ++It)
                if (!It->GetName().StartsWith(TEXT("gold_")))
                {
                    FString Value; It->ExportTextItem(Value,It->ContainerPtrToValuePtr<void>(Rewards->ContainerPtrToValuePtr<void>(CDO)),nullptr,CDO,PPF_None);
                    if (!Value.IsEmpty() && Value!=TEXT("None") && Value!=TEXT("()"))
                    { Fail(TEXT("Review non-gold reward before migration: ")+BP->GetPathName()+TEXT(" ")+It->GetName()+TEXT("=")+Value); return; }
                }
            Quests.Add(BP);
        }
        FString Error; auto* Catalog=ReditusQuestGraphCompiler::DefaultCatalog(Error);
        if (!Catalog || !Backup(Catalog->GetOutermost())) { Fail(Error); return; }
        const TCHAR* MapPath=TEXT("/Game/Reditus/Story/DT_StoryQuestMigration.DT_StoryQuestMigration");
        UDataTable* Mapping=LoadObject<UDataTable>(nullptr,MapPath,nullptr,LOAD_NoWarn|LOAD_Quiet);
        if (Mapping && Mapping->GetRowStruct()!=FReditusStoryQuestMigrationRow::StaticStruct()) { Fail(TEXT("Migration table path is occupied.")); return; }
        if (!Mapping)
        {
            auto* Package=CreatePackage(TEXT("/Game/Reditus/Story/DT_StoryQuestMigration"));
            Mapping=NewObject<UDataTable>(Package,TEXT("DT_StoryQuestMigration"),RF_Public|RF_Standalone|RF_Transactional);
            Mapping->RowStruct=FReditusStoryQuestMigrationRow::StaticStruct(); FAssetRegistryModule::AssetCreated(Mapping);
        }
        if (!Backup(Mapping->GetOutermost())) return;
        TArray<UPackage*> Packages;
        for (auto* BP:Quests)
        {
            if (UReditusStoryQuestLibrary::FindMigration(BP->GeneratedClass)) continue;
            FString Relative=BP->GetOutermost()->GetName(); Relative.RemoveFromStart(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Quests/")); Relative.ReplaceInline(TEXT("/"),TEXT("_"));
            const FName ID(*(TEXT("Story_")+Relative));
            const FString PackageName=TEXT("/Game/Reditus/Graphs/Story/Q_")+Relative;
            if (FPackageName::DoesPackageExist(PackageName)) { Fail(TEXT("Destination exists without a mapping: ")+PackageName); return; }
            auto* Package=CreatePackage(*PackageName);
            auto* Quest=NewObject<UReditusQuestAsset>(Package,*FPackageName::GetLongPackageAssetName(PackageName),RF_Public|RF_Standalone|RF_Transactional);
            auto* CDO=BP->GeneratedClass->GetDefaultObject();
            Quest->QuestID=ID;
            Quest->Settings.Title=FindFProperty<FTextProperty>(CDO->GetClass(),TEXT("name"))->GetPropertyValue_InContainer(CDO);
            Quest->Settings.Description=FindFProperty<FTextProperty>(CDO->GetClass(),TEXT("description"))->GetPropertyValue_InContainer(CDO);
            Quest->Settings.IsMainQuest=FindFProperty<FBoolProperty>(CDO->GetClass(),TEXT("IsMainQuest"))->GetPropertyValue_InContainer(CDO);
            auto* Reward=FindFProperty<FStructProperty>(CDO->GetClass(),TEXT("questRewards"));
            for (TFieldIterator<FIntProperty> It(Reward->Struct); It; ++It) if (It->GetName().StartsWith(TEXT("gold_")))
                Quest->Settings.Rewards.Gold=It->GetPropertyValue_InContainer(Reward->ContainerPtrToValuePtr<void>(CDO));
            Quest->EditorGraph=NewObject<UReditusQuestEdGraph>(Quest,TEXT("QuestGraph"),RF_Transactional);
            Quest->EditorGraph->Schema=UReditusQuestGraphSchema::StaticClass();
            Quest->EditorGraph->GetSchema()->CreateDefaultNodesForGraph(*Quest->EditorGraph);
            for (auto* Raw:Quest->EditorGraph->Nodes) if (auto* Stage=Cast<UReditusQuestGraphNode>(Raw)) if (Stage->Kind==EReditusQuestGraphNodeKind::Stage)
            {
                Stage->Stage.StageID=TEXT("Story"); Stage->Stage.Description=Quest->Settings.Description;
                Stage->Stage.Objectives.Reset();
                FReditusQuestTaskDefinition Task; Task.ObjectiveID=TEXT("StoryProgress"); Task.Kind=EReditusQuestObjectiveKind::Custom;
                Task.TargetID=ID; Task.Description=Quest->Settings.Description.IsEmpty() ? Quest->Settings.Title : Quest->Settings.Description;
                Task.RequiredCount=FMath::Max(1,FindFProperty<FIntProperty>(CDO->GetClass(),TEXT("steps"))->GetPropertyValue_InContainer(CDO));
                if (auto* Hunt=FindFProperty<FClassProperty>(CDO->GetClass(),TEXT("unitToHunt")))
                    if (auto* Class=Cast<UClass>(Hunt->GetObjectPropertyValue_InContainer(CDO)))
                    { Task.Kind=EReditusQuestObjectiveKind::DefeatEnemy; Task.TargetID=FName(*Class->GetPathName()); }
                Stage->Stage.Objectives.Add(Task); Stage->RefreshPins();
            }
            if (!ReditusQuestGraphCompiler::Compile(Quest,Error)) { Fail(BP->GetName()+TEXT(": ")+Error); return; }
            FReditusStoryQuestMigrationRow Row; Row.OriginalQuest=BP->GeneratedClass; Row.Quest=Quest->RegisteredQuest;
            Mapping->AddRow(ID,Row); Mapping->MarkPackageDirty();
            Package->GetMetaData()->SetValue(Quest,TEXT("ReditusStoryMigrationVersion"),TEXT("1"));
            Package->GetMetaData()->SetValue(Quest,TEXT("OriginalQuest"),*BP->GetPathName());
            FAssetRegistryModule::AssetCreated(Quest); Packages.Add(Package); ++Changes;
        }
        // Resolve all prerequisites only after every original identity has a catalog row.
        for (auto* BP:Quests)
        {
            const auto* Row=UReditusStoryQuestLibrary::FindMigration(BP->GeneratedClass);
            auto* CatalogRow=Row && Row->Quest.DataTable ? Row->Quest.DataTable->FindRow<FReditusQuestCatalogRow>(Row->Quest.RowName,TEXT("Migration"),false) : nullptr;
            auto* Quest=CatalogRow ? CatalogRow->GraphQuest : nullptr;
            if (!Quest) continue;
            auto* CDO=BP->GeneratedClass->GetDefaultObject();
            auto* Required=FindFProperty<FArrayProperty>(CDO->GetClass(),TEXT("requiredQuests"));
            auto* Class=Required ? CastField<FClassProperty>(Required->Inner) : nullptr;
            if (!Class) continue;
            FScriptArrayHelper Values(Required,Required->ContainerPtrToValuePtr<void>(CDO));
            for (int32 I=0; I<Values.Num(); ++I)
            {
                auto* Original=Cast<UClass>(Class->GetObjectPropertyValue(Values.GetRawPtr(I)));
                auto Handle=UReditusStoryQuestLibrary::ResolveStoryQuest(Original);
                if (!Handle.DataTable) { Fail(TEXT("Missing prerequisite mapping.")); return; }
                Quest->Settings.RequiredCompletedQuests.AddUnique(Handle);
            }
            if (!ReditusQuestGraphCompiler::Compile(Quest,Error)) { Fail(Error); return; }
        }
        for (auto* P:Packages) if (!Save(P)) return;
        if (!Save(Catalog->GetOutermost()) || !Save(Mapping->GetOutermost())) return;
        UE_LOG(LogTemp,Display,TEXT("REDITUS_STORY_DEFINITIONS_SAVED: %d new graphs, %d catalog mappings. Backup: %s"),Changes,Mapping->GetRowMap().Num(),*BackupRoot);
    }

    void Callers(const TArray<FString>& Args)
    {
        if (GEditor && GEditor->PlayWorld) { Fail(TEXT("Stop Play before migrating story scripts.")); return; }
        Begin(TEXT("Callers"));
        TStrongObjectPtr<UDataTable> Mapping(UReditusStoryQuestLibrary::Registry());
        if (!Mapping.IsValid()) { Fail(TEXT("Run the definition migration first.")); return; }
        TStrongObjectPtr<UBlueprint> ControllerRoot(LoadObject<UBlueprint>(nullptr,ControllerPath));
        if (!ControllerRoot.IsValid()) { Fail(TEXT("Missing controller.")); return; }
        FString Text; TSharedPtr<FJsonObject> Audit;
        if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/current_story_audit.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Audit)) { Fail(TEXT("Current story audit is missing.")); return; }
        TArray<FString> Paths{SavePath,ControllerPath,InstancePath};
        for (const auto& B:Audit->GetArrayField(TEXT("Blueprints"))) Paths.AddUnique(B->AsObject()->GetStringField(TEXT("Path")));
        TArray<FString> SavedPaths;
        for (const FString& Path:Paths)
        {
            if (Args.Num() && !Path.Contains(Args[0])) continue;
            auto* BP=LoadObject<UBlueprint>(nullptr,*Path); if (!BP) { Fail(TEXT("Missing Blueprint ")+Path); return; }
            const FString Version=BP->GetOutermost()->GetMetaData()->GetValue(BP,TEXT("ReditusStoryCallsVersion"));
            if (Version==TEXT("3") && Path!=InstancePath) continue;
            const bool HasFoundation=!Version.IsEmpty();
            if (!Backup(BP->GetOutermost())) return;
            const FScopedTransaction Transaction(FText::FromString(TEXT("Migrate story quest calls")));
            BP->Modify(); TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
            for (auto* G:Graphs) { G->Modify(); for (auto* N:G->Nodes) if (N) N->Modify(); }
            const int32 Before=Changes;
            if (Path==SavePath)
            {
                if (!BP->NewVariables.ContainsByPredicate([](const FBPVariableDescription& V) { return V.VarName==TEXT("QuestState"); }))
                {
                    FEdGraphPinType Type; Type.PinCategory=UEdGraphSchema_K2::PC_Struct; Type.PinSubCategoryObject=FReditusQuestSaveData::StaticStruct();
                    if (!FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("QuestState"),Type)) { Fail(TEXT("Could not add QuestState to the existing save.")); return; }
                    for (auto& V:BP->NewVariables) if (V.VarName==TEXT("QuestState")) V.PropertyFlags|=CPF_SaveGame;
                    ++Changes;
                }
            }
            auto* Controller=ControllerRoot.Get();
            if (!Controller || !Controller->GeneratedClass) { Fail(TEXT("Missing controller class.")); return; }
            for (auto* G:Graphs)
            {
                const auto Nodes=G->Nodes;
                for (auto* Raw:Nodes) if (auto* N=Cast<UK2Node_CallFunction>(Raw))
                    if (!ReplaceCall(N,Controller->GeneratedClass)) { GEditor->UndoTransaction(false); return; }
                if (!ReplaceDirectReads(G)) { GEditor->UndoTransaction(false); return; }
            }
            if (Path==ControllerPath)
            {
                if (!BP->NewVariables.ContainsByPredicate([](const FBPVariableDescription& V) { return V.VarName==TEXT("StoryQuestMigration"); }))
                {
                    FEdGraphPinType Type; Type.PinCategory=UEdGraphSchema_K2::PC_Object; Type.PinSubCategoryObject=UDataTable::StaticClass();
                    if (!FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("StoryQuestMigration"),Type,FString::Printf(TEXT("DataTable'%s'"),*Mapping->GetPathName())))
                    { Fail(TEXT("Could not retain the migration table for cooking.")); return; }
                }
                if (!HasFoundation)
                {
                    for (const FName Name:{FName(TEXT("GetQuestStatus")),FName(TEXT("IsQuestAvailable")),FName(TEXT("UpdateQuest")),FName(TEXT("UpdateItemQuests")),FName(TEXT("UpdateHuntingQuests"))})
                        if (!WrapFunction(BP,Name)) { GEditor->UndoTransaction(false); return; }
                    if (!WrapEvents(BP)) { GEditor->UndoTransaction(false); return; }
                }
            }
            if (Path==InstancePath && ((!HasFoundation && !SaveHooks(BP)) || !HookStoryLoad(BP)))
            { GEditor->UndoTransaction(false); return; }
            if (Changes==Before) { CollectGarbage(RF_NoFlags); continue; }
            if (!CompileSave(BP)) { GEditor->UndoTransaction(false); return; }
            SavedPaths.Add(Path);
            UE_LOG(LogTemp,Display,TEXT("Story migration saved %s (%d changes)."),*Path,Changes-Before);
            CollectGarbage(RF_NoFlags);
        }
        auto Report=MakeShared<FJsonObject>(); Report->SetNumberField(TEXT("Changes"),Changes); Report->SetStringField(TEXT("Backup"),BackupRoot);
        TArray<TSharedPtr<FJsonValue>> Saved; for (const auto& P:SavedPaths) Saved.Add(MakeShared<FJsonValueString>(P)); Report->SetArrayField(TEXT("SavedBlueprints"),Saved);
        FString Result; FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Result));
        FFileHelper::SaveStringToFile(Result,*(BackupRoot/TEXT("report.json")));
        FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/callers_latest.json")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_STORY_CALLERS_SAVED: %d changes in %d Blueprints. Backup: %s"),Changes,SavedPaths.Num(),*BackupRoot);
    }

    TSet<FString> ExecutionLinks(UBlueprint* BP)
    {
        TSet<FString> Links;TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);
        for (auto* G:Graphs) for (auto* N:G->Nodes) if (N) for (auto* P:N->Pins)
            if (P && P->Direction==EGPD_Output && P->PinType.PinCategory==UEdGraphSchema_K2::PC_Exec)
                for (auto* Other:P->LinkedTo) if (Other)
                    Links.Add(N->NodeGuid.ToString()+TEXT(".")+P->PinName.ToString()+TEXT(" -> ")+
                        Other->GetOwningNode()->NodeGuid.ToString()+TEXT(".")+Other->PinName.ToString());
        return Links;
    }

    void RepairReferences()
    {
        if (!GEditor || GEditor->PlayWorld) { Fail(TEXT("Stop Play before repairing quest references."));return; }
        Begin(TEXT("QuestReferences"));
        TStrongObjectPtr<UDataTable> Mapping(UReditusStoryQuestLibrary::Registry());
        if (!Mapping.IsValid()) { Fail(TEXT("Missing migration registry; no references changed."));return; }
        FString Text;TSharedPtr<FJsonObject> Audit;
        if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/current_story_audit.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Audit))
        { Fail(TEXT("Missing original story audit; no references changed."));return; }
        TArray<FString> Paths;for (const auto& V:Audit->GetArrayField(TEXT("Blueprints"))) Paths.AddUnique(V->AsObject()->GetStringField(TEXT("Path")));
        TArray<FString> Affected;
        // Preflight the complete audited set before touching any graph. Only an
        // exact original migration row may repair a static missing-table handle.
        for (const auto& Path:Paths)
        {
            TStrongObjectPtr<UBlueprint> BP(LoadObject<UBlueprint>(nullptr,*Path));
            if (!BP.IsValid()) { Fail(TEXT("Missing Blueprint ")+Path);return; }
            TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);
            for (auto* G:Graphs) for (auto* Raw:G->Nodes) if (auto* CallNode=Cast<UK2Node_CallFunction>(Raw))
                if (ReditusStoryQuestReferences::IsStoryQuestCall(CallNode))
                {
                    const auto Ref=ReditusStoryQuestReferences::Inspect(Pin(CallNode,TEXT("Quest")));
                    if (Ref.Valid && (Ref.Dynamic || !Pin(CallNode,TEXT("Quest"))->SubPins.Num())) continue;
                    if (!ReditusStoryQuestReferences::RecoverMigratedQuest(Pin(CallNode,TEXT("Quest"))).DataTable)
                    { Fail(TEXT("Cannot safely infer quest reference: ")+Path+TEXT(" ")+CallNode->GetName()+TEXT(" ")+Ref.Error);return; }
                    Affected.AddUnique(Path);
                }
        }
        TArray<TSharedPtr<FJsonValue>> Saved;
        for (const auto& Path:Affected)
        {
            TStrongObjectPtr<UBlueprint> BP(LoadObject<UBlueprint>(nullptr,*Path));
            if (!BP.IsValid() || !Backup(BP->GetOutermost())) return;
            // Exports the currently loaded graph, including unsaved user edits.
            FString Before;FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*Path),TJsonWriterFactory<>::Create(&Before));
            const FString GraphFile=BackupRoot/TEXT("LoadedGraphs")/Path.Replace(TEXT("/"),TEXT("_")).Replace(TEXT(":"),TEXT("_"));
            IFileManager::Get().MakeDirectory(*FPaths::GetPath(GraphFile),true);
            if (!FFileHelper::SaveStringToFile(Before,*(GraphFile+TEXT(".before.json")))) { Fail(TEXT("Could not preserve loaded graph ")+Path);return; }
            const auto BeforeLinks=ExecutionLinks(BP.Get());
            const FScopedTransaction Transaction(FText::FromString(TEXT("Repair migrated quest references")));
            BP->Modify();TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);int32 Count=0;
            for (auto* G:Graphs)
            {
                const auto Nodes=G->Nodes;
                for (auto* Raw:Nodes) if (auto* CallNode=Cast<UK2Node_CallFunction>(Raw))
                    if (ReditusStoryQuestReferences::IsStoryQuestCall(CallNode))
                    {
                        auto* QuestPin=Pin(CallNode,TEXT("Quest"));const auto Ref=ReditusStoryQuestReferences::Inspect(QuestPin);
                        if (Ref.Valid && (Ref.Dynamic || !QuestPin->SubPins.Num())) continue;
                        G->Modify();CallNode->Modify();FString Error;
                        if (!ReditusStoryQuestReferences::Write(QuestPin,ReditusStoryQuestReferences::RecoverMigratedQuest(QuestPin),Error))
                        { Fail(Path+TEXT(": ")+Error);return; }
                        ++Count;
                    }
            }
            FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP.Get());
            FKismetEditorUtilities::CompileBlueprint(BP.Get());
            if (BP->Status==BS_Error) { Fail(TEXT("Repaired Blueprint did not compile: ")+Path);return; }
            const auto AfterLinks=ExecutionLinks(BP.Get());
            if (BeforeLinks.Difference(AfterLinks).Num() || AfterLinks.Difference(BeforeLinks).Num())
            { Fail(TEXT("Execution wiring changed; refusing to save ")+Path);return; }
            Graphs.Reset();BP->GetAllGraphs(Graphs);
            for (auto* G:Graphs) for (auto* Raw:G->Nodes) if (auto* CallNode=Cast<UK2Node_CallFunction>(Raw))
                if (ReditusStoryQuestReferences::IsStoryQuestCall(CallNode) && !ReditusStoryQuestReferences::Inspect(Pin(CallNode,TEXT("Quest"))).Valid)
                { Fail(TEXT("Quest reference lost during compilation; refusing to save ")+Path);return; }
            BP->GetOutermost()->GetMetaData()->SetValue(BP.Get(),TEXT("ReditusStoryQuestReferencesVersion"),TEXT("1"));
            if (!Save(BP->GetOutermost())) return;
            FString After;FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*Path),TJsonWriterFactory<>::Create(&After));
            FFileHelper::SaveStringToFile(After,*(GraphFile+TEXT(".after.json")));
            auto Item=MakeShared<FJsonObject>();Item->SetStringField(TEXT("Path"),Path);Item->SetNumberField(TEXT("References"),Count);
            Item->SetBoolField(TEXT("ExecutionLinksPreserved"),true);Saved.Add(MakeShared<FJsonValueObject>(Item));Changes+=Count;
            UE_LOG(LogTemp,Display,TEXT("Story quest references saved: %s (%d repaired)."),*Path,Count);
        }
        auto Report=MakeShared<FJsonObject>();Report->SetNumberField(TEXT("RepairedReferences"),Changes);
        Report->SetNumberField(TEXT("RepairedBlueprints"),Saved.Num());Report->SetArrayField(TEXT("Saved"),Saved);Report->SetStringField(TEXT("Backup"),BackupRoot);
        FString Result;FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Result));
        FFileHelper::SaveStringToFile(Result,*(BackupRoot/TEXT("report.json")));
        FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusQuestReferences/repair.json")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_STORY_REFERENCES_SAVED: %d references in %d Blueprints. Backup: %s"),Changes,Saved.Num(),*BackupRoot);
    }

    void Verify()
    {
        FString Text; TSharedPtr<FJsonObject> Audit;
        if (!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/current_story_audit.json"))) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Audit)) { Fail(TEXT("Missing story audit.")); return; }
        TStrongObjectPtr<UBlueprint> Controller(LoadObject<UBlueprint>(nullptr,ControllerPath));
        if (!Controller.IsValid()) return;
        int32 Legacy=0,Reads=0,Missing=0,Levels=0,Directors=0,Blueprints=0,InvalidReferences=0,ConstantReferences=0,DynamicReferences=0;
        TArray<TSharedPtr<FJsonValue>> Problems;
        for (const auto& Value:Audit->GetArrayField(TEXT("Blueprints")))
        {
            const FString Path=Value->AsObject()->GetStringField(TEXT("Path"));
            auto* BP=LoadObject<UBlueprint>(nullptr,*Path);
            if (!BP) { ++Missing; Problems.Add(MakeShared<FJsonValueString>(TEXT("Missing ")+Path)); continue; }
            ++Blueprints; if (Path.Contains(TEXT("PersistentLevel"))) ++Levels;
            else if (Path.Contains(TEXT(":"))) ++Directors;
            TArray<UEdGraph*> Graphs; BP->GetAllGraphs(Graphs);
            for (auto* G:Graphs) for (auto* Raw:G->Nodes) if (auto* CallNode=Cast<UK2Node_CallFunction>(Raw))
            {
                if (ReditusStoryQuestReferences::IsStoryQuestCall(CallNode))
                {
                    const auto Reference=ReditusStoryQuestReferences::Inspect(Pin(CallNode,TEXT("Quest")));
                    if (!Reference.Valid)
                    { ++InvalidReferences;Problems.Add(MakeShared<FJsonValueString>(Path+TEXT(" ")+G->GetName()+TEXT(" ")+CallNode->GetName()+TEXT(": ")+Reference.Error)); }
                    else if (Reference.Dynamic) ++DynamicReferences;
                    else ++ConstantReferences;
                }
                if (!NewFunction(CallNode->GetFunctionName()).IsNone())
                {
                    UFunction* F=CallNode->GetTargetFunction();
                    UClass* Owner=F ? F->GetOuterUClass() : CallNode->FunctionReference.GetMemberParentClass();
                    if (Owner && (Owner->IsChildOf(Controller->GeneratedClass) || Owner->ClassGeneratedBy==Controller.Get()))
                    { ++Legacy; Problems.Add(MakeShared<FJsonValueString>(Path+TEXT(" ")+G->GetName()+TEXT(" ")+CallNode->GetFunctionName().ToString())); }
                }
                // The old save fields remain as archive compatibility data. Detached
                // controller function bodies are retained for review, not execution.
                if (Path==SavePath || Path==InstancePath || Path==ControllerPath) continue;
                auto* Input=Pin(CallNode,CallNode->GetFunctionName()==TEXT("Map_Find") ? TEXT("TargetMap") : CallNode->GetFunctionName()==TEXT("Array_Contains") ? TEXT("TargetArray") : TEXT("NoSuchPin"));
                if (Input && Input->LinkedTo.Num()) if (auto* Getter=Cast<UK2Node_VariableGet>(Input->LinkedTo[0]->GetOwningNode()))
                {
                    const FName Name=Getter->VariableReference.GetMemberName();
                    if (Name==TEXT("activeQuests") || Name==TEXT("completedQuests"))
                    { ++Reads; Problems.Add(MakeShared<FJsonValueString>(Path+TEXT(" legacy map/array query"))); }
                }
            }
            CollectGarbage(RF_NoFlags);
        }
        auto Report=MakeShared<FJsonObject>();
        Report->SetNumberField(TEXT("Blueprints"),Blueprints); Report->SetNumberField(TEXT("Levels"),Levels);
        Report->SetNumberField(TEXT("SequenceDirectors"),Directors); Report->SetNumberField(TEXT("Missing"),Missing);
        Report->SetNumberField(TEXT("LegacyCalls"),Legacy); Report->SetNumberField(TEXT("LegacyGameplayQueries"),Reads);
        Report->SetNumberField(TEXT("InvalidQuestReferences"),InvalidReferences);
        Report->SetNumberField(TEXT("ValidatedConstantQuestReferences"),ConstantReferences);
        Report->SetNumberField(TEXT("DynamicQuestReferences"),DynamicReferences);
        Report->SetArrayField(TEXT("Problems"),Problems);
        FString Result; FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Result));
        FFileHelper::SaveStringToFile(Result,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusMigration/cutover_verification.json")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_STORY_CUTOVER_AUDIT: %d Blueprints, %d levels, %d directors; %d missing, %d old calls, %d old gameplay queries; %d invalid quest references, %d validated constants, %d dynamic inputs."),Blueprints,Levels,Directors,Missing,Legacy,Reads,InvalidReferences,ConstantReferences,DynamicReferences);
    }
}

static FAutoConsoleCommand StoryDefinitionMigration(TEXT("Reditus.MigrateStoryDefinitions"),
    TEXT("Back up the catalog, convert existing quest definitions to editable graphs, compile and save."),
    FConsoleCommandDelegate::CreateStatic(&ReditusStoryMigration::Definitions));
static FAutoConsoleCommand StoryCallerMigration(TEXT("Reditus.MigrateStoryCallers"),
    TEXT("Back up, replace legacy quest calls in Blueprints/levels/directors, compile and save. Optional path filter."),
    FConsoleCommandWithArgsDelegate::CreateStatic(&ReditusStoryMigration::Callers));
static FAutoConsoleCommand StoryMigrationVerify(TEXT("Reditus.VerifyStoryMigration"),
    TEXT("Read-only audit of legacy calls/queries and actual migrated quest table/row inputs across the audited assets."),
    FConsoleCommandDelegate::CreateStatic(&ReditusStoryMigration::Verify));
static FAutoConsoleCommand StoryQuestReferencesRepair(TEXT("Reditus.RepairStoryQuestReferences"),
    TEXT("Back up loaded graphs and repair missing migrated quest table references, preserving execution wiring; compile and save each affected package."),
    FConsoleCommandDelegate::CreateStatic(&ReditusStoryMigration::RepairReferences));
