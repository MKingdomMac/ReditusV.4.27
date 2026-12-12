#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "Engine/World.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptBlueprint.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_AddDelegate.h"
#include "K2Node_CallDelegate.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/MetaData.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }
namespace ReditusExploreTravelRepair
{
    const TCHAR* ControllerPath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController");
    const TCHAR* InstancePath=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGGameInstance.BP_JRPGGameInstance");
    const TCHAR* MountainPath=TEXT("/Game/maps/Mountain2.Mountain2:PersistentLevel.Mountain2");
    const FName Version(TEXT("ReditusExploreTravelVersion"));
    UEdGraphPin* Pin(UEdGraphNode* N,FName Name) { return N ? N->FindPin(Name) : nullptr; }
    UEdGraphNode* Find(UBlueprint* BP,const TCHAR* Name)
    {
        for (auto* G:BP->UbergraphPages) for (auto* N:G->Nodes) if (N && N->GetName()==Name) return N;
        return nullptr;
    }
    bool Link(UEdGraphPin* A,UEdGraphPin* B)
    { return A && B && A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A,B); }
    bool Copy(UEdGraphPin* From,UEdGraphPin* To)
    {
        if (!From || !To) return false;
        if (From->LinkedTo.Num()) { for (auto* Other:From->LinkedTo) if (!Link(Other,To)) return false; }
        else { To->DefaultValue=From->DefaultValue;To->DefaultObject=From->DefaultObject; }
        return true;
    }
    template<class T> T* Add(UEdGraph* G,int32 X,int32 Y)
    {
        G->Modify();auto* N=NewObject<T>(G,NAME_None,RF_Transactional);G->AddNode(N,false,false);N->CreateNewGuid();N->PostPlacedNewNode();
        N->NodePosX=X;N->NodePosY=Y;N->NodeComment=TEXT("Map travel: restore the current party and wait for the possessed explore pawn");return N;
    }
    template<class T> T* Variable(UEdGraph* G,FName Name,int32 X,int32 Y,UClass* Owner=nullptr)
    {
        auto* N=Add<T>(G,X,Y);
        if (Owner) N->VariableReference.SetExternalMember(Name,Owner);else N->VariableReference.SetSelfMember(Name);
        N->AllocateDefaultPins();return N;
    }
    UK2Node_CallFunction* Valid(UEdGraph* G,int32 X,int32 Y)
    {
        auto* N=Add<UK2Node_CallFunction>(G,X,Y);N->SetFromFunction(UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("IsValid")));N->AllocateDefaultPins();return N;
    }
    UK2Node_IfThenElse* Branch(UEdGraph* G,int32 X,int32 Y)
    { auto* N=Add<UK2Node_IfThenElse>(G,X,Y);N->AllocateDefaultPins();return N; }
    bool InsertAfter(UEdGraphNode* Source,UEdGraphNode* New)
    {
        auto* Out=Pin(Source,UEdGraphSchema_K2::PN_Then);auto* In=Pin(New,UEdGraphSchema_K2::PN_Execute);
        auto* Next=Pin(New,UEdGraphSchema_K2::PN_Then);if (!Out || !In || !Next) return false;
        const auto Links=Out->LinkedTo;Source->Modify();Out->BreakAllPinLinks();
        if (!Link(Out,In)) return false;for (auto* P:Links) if (!Link(Next,P)) return false;return true;
    }
    bool NotifyAfter(UBlueprint* BP,UEdGraphNode* Source)
    {
        if (!Source) return false;
        auto* Property=FindFProperty<FMulticastDelegateProperty>(BP->GeneratedClass,TEXT("OnPossessedCharacter"));if (!Property) return false;
        auto* N=Add<UK2Node_CallDelegate>(Source->GetGraph(),Source->NodePosX+240,Source->NodePosY);
        N->SetFromProperty(Property,true,BP->GeneratedClass);N->AllocateDefaultPins();return InsertAfter(Source,N);
    }
    bool RestoreBeforeSpawn(UBlueprint* BP)
    {
        auto* Spawn=Find(BP,TEXT("K2Node_CallFunction_61"));auto* Tail=Find(BP,TEXT("K2Node_VariableSet_59"));
        auto* In=Pin(Spawn,UEdGraphSchema_K2::PN_Execute);auto* Out=Pin(Spawn,UEdGraphSchema_K2::PN_Then);
        auto* End=Pin(Tail,UEdGraphSchema_K2::PN_Then);
        if (!In || !Out || !End || In->LinkedTo.Num()!=1 || Out->LinkedTo.Num()!=1 || End->LinkedTo.Num()) return false;
        auto* Previous=In->LinkedTo[0];auto* Next=Out->LinkedTo[0];Spawn->Modify();Tail->Modify();
        In->BreakAllPinLinks();Out->BreakAllPinLinks();return Link(Previous,Next) && Link(End,In);
    }
    bool RememberFacing(UBlueprint* BP,UClass* ControllerClass,UClass* CharacterClass)
    {
        auto* Tail=Find(BP,TEXT("K2Node_VariableSet_20"));auto* Existing=Find(BP,TEXT("K2Node_VariableGet_68"));
        auto* End=Pin(Tail,UEdGraphSchema_K2::PN_Then);auto* Source=Pin(Existing,UEdGraphSchema_K2::PN_Self);
        if (!End || End->LinkedTo.Num() || !Source || !Source->LinkedTo.Num()) return false;
        auto* G=Tail->GetGraph();const int32 X=Tail->NodePosX+250,Y=Tail->NodePosY;
        auto* PCValid=Valid(G,X,Y+220);auto* PCGuard=Branch(G,X,Y);
        auto* Explore=Variable<UK2Node_VariableGet>(G,TEXT("exploreCharacter"),X+250,Y+220,ControllerClass);
        auto* PawnValid=Valid(G,X+500,Y+220);auto* PawnGuard=Branch(G,X+500,Y);
        auto* Direction=Variable<UK2Node_VariableGet>(G,TEXT("E_PlayerDirection"),X+750,Y+220,CharacterClass);
        auto* Set=Variable<UK2Node_VariableSet>(G,TEXT("E_PlayerDirection"),X+750,Y);
        return Copy(Source,Pin(PCValid,TEXT("Object"))) && Link(PCValid->GetReturnValuePin(),PCGuard->GetConditionPin()) &&
            Link(End,PCGuard->GetExecPin()) && Copy(Source,Pin(Explore,UEdGraphSchema_K2::PN_Self)) &&
            Link(Pin(Explore,TEXT("exploreCharacter")),Pin(PawnValid,TEXT("Object"))) && Link(PawnValid->GetReturnValuePin(),PawnGuard->GetConditionPin()) &&
            Link(PCGuard->GetThenPin(),PawnGuard->GetExecPin()) && Link(Pin(Explore,TEXT("exploreCharacter")),Pin(Direction,UEdGraphSchema_K2::PN_Self)) &&
            Link(PawnGuard->GetThenPin(),Pin(Set,UEdGraphSchema_K2::PN_Execute)) && Link(Pin(Direction,TEXT("E_PlayerDirection")),Pin(Set,TEXT("E_PlayerDirection")));
    }
    bool WaitForExplorePawn(UBlueprint* BP,UClass* ControllerClass)
    {
        auto* Transform=Find(BP,TEXT("K2Node_CallFunction_13"));auto* GISet=Find(BP,TEXT("K2Node_VariableSet_4"));auto* Intro=Find(BP,TEXT("K2Node_IfThenElse_1"));
        auto* MoveIn=Pin(Transform,UEdGraphSchema_K2::PN_Execute);auto* Startup=Pin(GISet,UEdGraphSchema_K2::PN_Then);
        auto* Property=FindFProperty<FMulticastDelegateProperty>(ControllerClass,TEXT("OnPossessedCharacter"));
        auto* DoOnce=LoadObject<UEdGraph>(nullptr,TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros:DoOnce"));
        if (!MoveIn || MoveIn->LinkedTo.Num()!=1 || !Startup || Startup->LinkedTo.Num()!=1 || !Property || !DoOnce ||
            FBlueprintEditorUtils::FindNewVariableIndex(BP,TEXT("Explore Character"))==INDEX_NONE) return false;
        FEdGraphPinType Bool;Bool.PinCategory=UEdGraphSchema_K2::PC_Boolean;
        if (!FBlueprintEditorUtils::AddMemberVariable(BP,TEXT("ReditusReturningToMap"),Bool,TEXT("false"))) return false;
        auto* G=Transform->GetGraph();const int32 X=Transform->NodePosX-1050,Y=Transform->NodePosY+650;
        auto* PC=Variable<UK2Node_VariableGet>(G,TEXT("jrpgcontroller"),X-250,Y+250);
        auto* Explore=Variable<UK2Node_VariableGet>(G,TEXT("exploreCharacter"),X,Y+300,ControllerClass);
        auto* Event=Add<UK2Node_CustomEvent>(G,X-250,Y);Event->CustomFunctionName=TEXT("ReditusExplorePawnReady");Event->AllocateDefaultPins();
        auto* Bind=Add<UK2Node_AddDelegate>(G,GISet->NodePosX+450,GISet->NodePosY);
        Bind->SetFromProperty(Property,false,ControllerClass);Bind->AllocateDefaultPins();
        auto* Capture=Variable<UK2Node_VariableSet>(G,TEXT("ReditusReturningToMap"),GISet->NodePosX+200,GISet->NodePosY);
        auto* PCValid=Valid(G,X,Y+150);auto* PCGuard=Branch(G,X,Y);
        auto* PawnValid=Valid(G,X+240,Y+150);auto* PawnGuard=Branch(G,X+240,Y);
        auto* Cache=Variable<UK2Node_VariableSet>(G,TEXT("Explore Character"),X+480,Y);
        auto* Returning=Variable<UK2Node_VariableGet>(G,TEXT("ReditusReturningToMap"),X+480,Y+170);auto* ReturnGuard=Branch(G,X+720,Y);
        auto* Once=Add<UK2Node_MacroInstance>(G,X+960,Y);Once->SetMacroGraph(DoOnce);Once->AllocateDefaultPins();
        auto* OriginalReturn=MoveIn->LinkedTo[0];auto* OriginalStartup=Startup->LinkedTo[0];
        Transform->Modify();GISet->Modify();MoveIn->BreakAllPinLinks();Startup->BreakAllPinLinks();
        return Copy(Pin(Intro,TEXT("Condition")),Pin(Capture,TEXT("ReditusReturningToMap"))) &&
            Link(Startup,Pin(Capture,UEdGraphSchema_K2::PN_Execute)) && Link(Pin(Capture,UEdGraphSchema_K2::PN_Then),Pin(Bind,UEdGraphSchema_K2::PN_Execute)) &&
            Link(Pin(Bind,UEdGraphSchema_K2::PN_Then),OriginalStartup) && Link(Pin(PC,TEXT("jrpgcontroller")),Pin(Bind,UEdGraphSchema_K2::PN_Self)) &&
            Link(Pin(Event,TEXT("OutputDelegate")),Pin(Bind,TEXT("Delegate"))) && Link(Pin(PC,TEXT("jrpgcontroller")),Pin(PCValid,TEXT("Object"))) &&
            Link(PCValid->GetReturnValuePin(),PCGuard->GetConditionPin()) && Link(Pin(Event,UEdGraphSchema_K2::PN_Then),PCGuard->GetExecPin()) &&
            Link(OriginalReturn,PCGuard->GetExecPin()) && Link(Pin(PC,TEXT("jrpgcontroller")),Pin(Explore,UEdGraphSchema_K2::PN_Self)) &&
            Link(Pin(Explore,TEXT("exploreCharacter")),Pin(PawnValid,TEXT("Object"))) && Link(PawnValid->GetReturnValuePin(),PawnGuard->GetConditionPin()) &&
            Link(PCGuard->GetThenPin(),PawnGuard->GetExecPin()) && Link(PawnGuard->GetThenPin(),Pin(Cache,UEdGraphSchema_K2::PN_Execute)) &&
            Link(Pin(Explore,TEXT("exploreCharacter")),Pin(Cache,TEXT("Explore Character"))) && Link(Pin(Cache,UEdGraphSchema_K2::PN_Then),ReturnGuard->GetExecPin()) &&
            Link(Pin(Returning,TEXT("ReditusReturningToMap")),ReturnGuard->GetConditionPin()) && Link(ReturnGuard->GetThenPin(),Pin(Once,TEXT("execute"))) &&
            Link(Pin(Once,TEXT("Completed")),MoveIn);
    }
    bool Preserve(UBlueprint* BP,const FString& Root)
    {
        FString File;if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&File)) return false;
        const FString Dest=Root/BP->GetOutermost()->GetName().Mid(1)+FPaths::GetExtension(File,true);
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Dest),true);
        if (IFileManager::Get().Copy(*Dest,*File,false)!=COPY_OK) return false;
        if (FPaths::GetExtension(File)==TEXT("umap"))
        {
            FString Built;if (FPackageName::DoesPackageExist(BP->GetOutermost()->GetName()+TEXT("_BuiltData"),nullptr,&Built))
                if (IFileManager::Get().Copy(*(FPaths::ChangeExtension(Dest,TEXT(""))+TEXT("_BuiltData.uasset")),*Built,false)!=COPY_OK) return false;
        }
        FString Text;FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*BP->GetPathName()),TJsonWriterFactory<>::Create(&Text));
        return FFileHelper::SaveStringToFile(Text,*(Dest+TEXT(".loaded.json")));
    }
    bool CompileSave(UBlueprint* BP)
    {
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status==BS_Error) return false;
        BP->GetOutermost()->GetMetaData()->SetValue(BP,Version,TEXT("1"));BP->MarkPackageDirty();
        return UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()},true);
    }
    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp,Error,TEXT("Stop Play before repairing explore travel."));return; }
        TStrongObjectPtr<UBlueprint> Controller(LoadObject<UBlueprint>(nullptr,ControllerPath));
        TStrongObjectPtr<UBlueprint> Instance(LoadObject<UBlueprint>(nullptr,InstancePath));TStrongObjectPtr<UBlueprint> Mountain(LoadObject<UBlueprint>(nullptr,MountainPath));
        TStrongObjectPtr<UClass> Character(LoadClass<UObject>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/PlayerPawns/BP_JRPGCharacterBase.BP_JRPGCharacterBase_C")));
        if (!Controller.IsValid() || !Instance.IsValid() || !Mountain.IsValid() || !Character.IsValid()) { UE_LOG(LogTemp,Error,TEXT("Missing expected explore travel assets."));return; }
        auto Done=[](UBlueprint* BP) { return FString(BP->GetOutermost()->GetMetaData()->GetValue(BP,Version))==TEXT("1"); };
        if (Done(Controller.Get()) && Done(Instance.Get()) && Done(Mountain.Get())) { UE_LOG(LogTemp,Display,TEXT("REDITUS_EXPLORE_TRAVEL_ALREADY_REPAIRED: no assets changed."));return; }
        const FString Backup=FPaths::ProjectSavedDir()/TEXT("ReditusTravel")/FDateTime::Now().ToString(TEXT("Patch_%Y%m%d_%H%M%S"));
        for (auto* BP:{Controller.Get(),Instance.Get(),Mountain.Get()}) if (!Preserve(BP,Backup)) { UE_LOG(LogTemp,Error,TEXT("Could not preserve loaded travel work; no graph changes started."));return; }
        const FScopedTransaction Transaction(FText::FromString(TEXT("Repair explore pawn initialization on map travel")));
        for (auto* BP:{Controller.Get(),Instance.Get(),Mountain.Get()}) { BP->Modify();for (auto* G:BP->UbergraphPages) { G->Modify();for (auto* N:G->Nodes) if (N) N->Modify(); } }
        if (!Done(Controller.Get()) && (!NotifyAfter(Controller.Get(),Find(Controller.Get(),TEXT("K2Node_CallFunction_338"))) ||
            !NotifyAfter(Controller.Get(),Find(Controller.Get(),TEXT("K2Node_CallFunction_130"))) || !CompileSave(Controller.Get())))
        { UE_LOG(LogTemp,Error,TEXT("Explore controller repair could not compile/save. Backup: %s"),*Backup);return; }
        if (!Done(Instance.Get()) && (!RestoreBeforeSpawn(Instance.Get()) || !RememberFacing(Instance.Get(),Controller->GeneratedClass,Character.Get()) || !CompileSave(Instance.Get())))
        { UE_LOG(LogTemp,Error,TEXT("Explore travel restore/facing repair could not compile/save. Backup: %s"),*Backup);return; }
        if (!Done(Mountain.Get()) && (!WaitForExplorePawn(Mountain.Get(),Controller->GeneratedClass) || !CompileSave(Mountain.Get())))
        { UE_LOG(LogTemp,Error,TEXT("Mountain2 ready-event repair could not compile/save. Backup: %s"),*Backup);return; }
        auto Report=MakeShared<FJsonObject>();Report->SetStringField(TEXT("Backup"),Backup);Report->SetBoolField(TEXT("Saved"),true);FString Text;
        FJsonSerializer::Serialize(Report,TJsonWriterFactory<>::Create(&Text));FFileHelper::SaveStringToFile(Text,*(FPaths::ProjectSavedDir()/TEXT("Temp/ReditusTravel/repair.json")));
        UE_LOG(LogTemp,Display,TEXT("REDITUS_EXPLORE_TRAVEL_SAVED: controller ready notifications, restored roster before spawn, retained animation facing, Mountain2 ready gate. Backup: %s"),*Backup);
    }
    void Export(const TArray<FString>& Args)
    {
        auto Document=MakeShared<FJsonObject>();TArray<TSharedPtr<FJsonValue>> Blueprints;
        for (const FString& Path:Args) Blueprints.Add(MakeShared<FJsonValueObject>(ReditusQuestNPCEditor::ExportBlueprint(*Path)));
        Document->SetArrayField(TEXT("Blueprints"),Blueprints);FString Text;
        FJsonSerializer::Serialize(Document,TJsonWriterFactory<>::Create(&Text));
        const FString File=FPaths::ProjectSavedDir()/TEXT("Temp/ReditusTravel/current_graphs.json");
        if (FFileHelper::SaveStringToFile(Text,*File)) { UE_LOG(LogTemp,Display,TEXT("REDITUS_TRAVEL_GRAPHS_EXPORTED: %d Blueprints."),Args.Num()); }
        else { UE_LOG(LogTemp,Error,TEXT("Could not export travel graphs.")); }
    }
}
static FAutoConsoleCommand ReditusExploreTravelExport(TEXT("Reditus.ExportExploreTravelGraphs"),
    TEXT("Read-only export of explicitly supplied Blueprint object paths, including current unsaved graph edits."),
    FConsoleCommandWithArgsDelegate::CreateStatic(&ReditusExploreTravelRepair::Export));
static FAutoConsoleCommand ReditusExploreTravelRepairCommand(TEXT("Reditus.RepairExploreTravel"),
    TEXT("Back up loaded user graphs, repair explore pawn readiness/roster restoration and preserve travel facing; compile/save each affected asset."),
    FConsoleCommandDelegate::CreateStatic(&ReditusExploreTravelRepair::Repair));
