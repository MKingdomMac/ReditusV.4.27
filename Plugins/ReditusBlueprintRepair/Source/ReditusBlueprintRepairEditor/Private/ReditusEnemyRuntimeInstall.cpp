#include "CoreMinimal.h"
#include "Editor.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "Engine/DataTable.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Event.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace ReditusEnemyRuntimeInstallPrivate
{
    bool bLinkFailed=false;
    UBlueprint* Load(const TCHAR* Path) {return LoadObject<UBlueprint>(nullptr,Path);}
    bool Backup(UBlueprint* BP,const TCHAR* Objective)
    {
        FString Source;if (!BP || !FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(),nullptr,&Source)) return false;
        const FString Folder=FPaths::ProjectSavedDir()/TEXT("ReditusBlueprintRepair")/Objective/FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Folder,true);
        return IFileManager::Get().Copy(*(Folder/(BP->GetName()+TEXT(".uasset"))),*Source,false)==COPY_OK;
    }
    UEdGraph* Graph(UBlueprint* BP,FName Name)
    {
        TArray<UEdGraph*> Graphs;BP->GetAllGraphs(Graphs);
        for (auto* Entry:Graphs) if (Entry->GetFName()==Name) return Entry;
        return nullptr;
    }
    UEdGraphNode* Node(UEdGraph* Graph,FName Name)
    {if (Graph) for (auto* Entry:Graph->Nodes) if (Entry && Entry->GetFName()==Name) return Entry;return nullptr;}
    UEdGraphPin* Pin(UEdGraphNode* Node,FName Name) {return Node ? Node->FindPin(Name) : nullptr;}
    void Link(UEdGraphPin* A,UEdGraphPin* B)
    {if (!A || !B || !GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(A,B)) {bLinkFailed=true;UE_LOG(LogTemp,Error,TEXT("Enemy installer pin connection failed: %s.%s -> %s.%s"),A ? *GetNameSafe(A->GetOwningNode()) : TEXT("null"),A ? *A->PinName.ToString() : TEXT("null"),B ? *GetNameSafe(B->GetOwningNode()) : TEXT("null"),B ? *B->PinName.ToString() : TEXT("null"));}}
    UK2Node_CallFunction* Call(UEdGraph* Graph,UClass* Library,FName Function,FName Name,int32 X,int32 Y)
    {
        if (auto* Existing=Cast<UK2Node_CallFunction>(Node(Graph,Name))) return Existing;
        UFunction* Target=Library ? Library->FindFunctionByName(Function) : nullptr;
        if (!Target) return nullptr;
        auto* Result=NewObject<UK2Node_CallFunction>(Graph,Name,RF_Transactional);Graph->AddNode(Result,false,false);
        Result->CreateNewGuid();Result->SetFromFunction(Target);Result->AllocateDefaultPins();Result->NodePosX=X;Result->NodePosY=Y;
        return Result;
    }
    UEdGraphPin* Self(UEdGraph* Graph,FName Name)
    {
        auto* Result=Cast<UK2Node_Self>(Node(Graph,Name));
        if (!Result) {Result=NewObject<UK2Node_Self>(Graph,Name,RF_Transactional);Graph->AddNode(Result,false,false);Result->CreateNewGuid();Result->AllocateDefaultPins();}
        return Result->FindPin(UEdGraphSchema_K2::PN_Self);
    }
    bool Variable(UBlueprint* BP,FName Name,FName Category,const TCHAR* DefaultValue,FText Group)
    {
        auto* Existing=BP->NewVariables.FindByPredicate([Name](const FBPVariableDescription& V){return V.VarName==Name;});
        if (!Existing)
        {
            FEdGraphPinType Type;Type.PinCategory=Category;
            if (!FBlueprintEditorUtils::AddMemberVariable(BP,Name,Type,DefaultValue)) return false;
            Existing=BP->NewVariables.FindByPredicate([Name](const FBPVariableDescription& V){return V.VarName==Name;});
        }
        if (!Existing || Existing->VarType.PinCategory!=Category) return false;
        Existing->PropertyFlags|=CPF_Edit|CPF_BlueprintVisible;Existing->PropertyFlags&=~CPF_DisableEditOnInstance;Existing->Category=Group;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
        return true;
    }
    UEdGraphPin* Get(UEdGraph* Graph,FName Variable,FName NodeName,int32 X,int32 Y)
    {
        auto* Result=Cast<UK2Node_VariableGet>(Node(Graph,NodeName));
        if (!Result)
        {
            Result=NewObject<UK2Node_VariableGet>(Graph,NodeName,RF_Transactional);Graph->AddNode(Result,false,false);
            Result->CreateNewGuid();Result->VariableReference.SetSelfMember(Variable);Result->AllocateDefaultPins();Result->NodePosX=X;Result->NodePosY=Y;
        }
        return Result->FindPin(Variable);
    }
    void ReplaceOutput(UEdGraphPin* Previous,UEdGraphPin* Replacement)
    {
        if (!Previous || !Replacement) {bLinkFailed=true;return;}
        auto Links=Previous->LinkedTo;
        for (auto* Target:Links) {Previous->BreakLinkTo(Target);Link(Replacement,Target);}
    }
    bool Save(UBlueprint* BP)
    {
        if (bLinkFailed) return false;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status==BS_Error) return false;
        BP->MarkPackageDirty();return UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()},true);
    }
    void InstallPhases()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        bLinkFailed=false;
        auto* BP=Load(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BP_EnemyUnitBase.BP_EnemyUnitBase"));
        auto* Library=FindObject<UClass>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusEnemyRuntimeLibrary"));
        auto* PhaseClass=FindObject<UClass>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusEnemyPhaseComponent"));
        auto* Init=BP ? Graph(BP,TEXT("InitializeEnemyUnitBase")) : nullptr;
        auto* Event=BP ? Graph(BP,TEXT("EventGraph")) : nullptr;
        auto* Lookup=Node(Init,TEXT("K2Node_CallFunction_LookupEnemy"));
        UK2Node_FunctionResult* Success=nullptr;
        if (Init) for (auto* Entry:Init->Nodes)
            if (auto* Result=Cast<UK2Node_FunctionResult>(Entry))
                if (auto* Flag=Result->FindPin(TEXT("Success"))) if (Flag->DefaultValue==TEXT("true")) Success=Result;
        auto* Turn=Node(Event,TEXT("K2Node_Event_0"));
        if (!BP || !BP->SimpleConstructionScript || !Library || !PhaseClass || !Lookup || !Success || !Turn || !Backup(BP,TEXT("EnemyPhases")))
        {UE_LOG(LogTemp,Error,TEXT("Enemy phase install preflight failed; no changes made."));return;}
        bool bInstalledComponent=false;
        for (auto* Entry:BP->SimpleConstructionScript->GetAllNodes()) if (Entry->ComponentClass==PhaseClass) bInstalledComponent=true;
        if (bInstalledComponent && FindFProperty<FBoolProperty>(BP->GeneratedClass,TEXT("IsElite")) &&
            Node(Init,TEXT("Reditus_InitializeEnemyRuntime")) && Node(Event,TEXT("Reditus_LegacyPhaseTurn")) &&
            Pin(Node(Graph(BP,TEXT("GetRandomSkillByID")),TEXT("Reditus_PhaseSkillResult")),TEXT("Skill")))
        {UE_LOG(LogTemp,Display,TEXT("REDITUS_ENEMY_PHASES_ALREADY_INSTALLED: no asset edits."));return;}
        if (!Variable(BP,TEXT("IsElite"),UEdGraphSchema_K2::PC_Boolean,TEXT("false"),FText::FromString(TEXT("Enemy|Elite")))) return;
        bool bComponent=false;
        for (auto* Entry:BP->SimpleConstructionScript->GetAllNodes()) if (Entry->ComponentClass==PhaseClass) bComponent=true;
        if (!bComponent) BP->SimpleConstructionScript->AddNode(BP->SimpleConstructionScript->CreateNode(PhaseClass,TEXT("ReditusEnemyPhases")));
        if (!Node(Init,TEXT("Reditus_InitializeEnemyRuntime")))
        {
            auto* Hook=Call(Init,Library,TEXT("InitializeDefinitionRuntime"),TEXT("Reditus_InitializeEnemyRuntime"),Success->NodePosX-380,Success->NodePosY);
            if (!Hook) return;
            auto* ResultExec=Pin(Success,UEdGraphSchema_K2::PN_Execute);auto Previous=ResultExec->LinkedTo;
            for (auto* Source:Previous) {Source->BreakLinkTo(ResultExec);Link(Source,Pin(Hook,UEdGraphSchema_K2::PN_Execute));}
            Link(Pin(Hook,UEdGraphSchema_K2::PN_Then),ResultExec);
            Link(Self(Init,TEXT("Reditus_EnemyRuntimeSelf")),Pin(Hook,TEXT("Enemy")));
            Link(Pin(Lookup,TEXT("OutEnemyDefinition")),Pin(Hook,TEXT("Definition")));
        }
        if (!Node(Event,TEXT("Reditus_LegacyPhaseTurn")))
        {
            auto* Hook=Call(Event,Library,TEXT("NotifyLegacyEnemyTurn"),TEXT("Reditus_LegacyPhaseTurn"),Turn->NodePosX+300,Turn->NodePosY);
            auto* Then=Pin(Turn,UEdGraphSchema_K2::PN_Then);auto Previous=Then->LinkedTo;
            for (auto* Target:Previous) {Then->BreakLinkTo(Target);Link(Pin(Hook,UEdGraphSchema_K2::PN_Then),Target);}
            Link(Then,Pin(Hook,UEdGraphSchema_K2::PN_Execute));Link(Self(Event,TEXT("Reditus_PhaseTurnSelf")),Pin(Hook,TEXT("Enemy")));
        }
        auto* Selection=Graph(BP,TEXT("GetRandomSkillByID"));
        if (Selection && !Node(Selection,TEXT("Reditus_PhaseSkillPool")))
        {
            auto* Entry=Node(Selection,TEXT("K2Node_FunctionEntry_0"));
            auto* Template=Cast<UK2Node_FunctionResult>(Node(Selection,TEXT("K2Node_FunctionResult_ChosenEnemySkillID")));
            if (!Entry || !Template) {bLinkFailed=true;return;}
            auto* Hook=Call(Selection,Library,TEXT("TrySelectPhaseSkill"),TEXT("Reditus_PhaseSkillPool"),Entry->NodePosX+260,Entry->NodePosY-180);
            if (!Hook) return;
            auto* Branch=NewObject<UK2Node_IfThenElse>(Selection,TEXT("Reditus_PhasePoolHandled"),RF_Transactional);
            Selection->AddNode(Branch,false,false);Branch->CreateNewGuid();Branch->AllocateDefaultPins();
            Branch->NodePosX=Hook->NodePosX+350;Branch->NodePosY=Hook->NodePosY;
            auto* Result=NewObject<UK2Node_FunctionResult>(Selection,TEXT("Reditus_PhaseSkillResult"),RF_Transactional);
            Selection->AddNode(Result,false,false);Result->FunctionReference=Template->FunctionReference;Result->bIsEditable=Template->bIsEditable;
            Result->CreateNewGuid();Result->AllocateDefaultPins();Result->NodePosX=Branch->NodePosX+300;Result->NodePosY=Branch->NodePosY-100;
            Result->CreateUserDefinedPin(TEXT("Skill"),Template->FindPin(TEXT("Skill"))->PinType,EGPD_Input,false);
            auto* Then=Pin(Entry,UEdGraphSchema_K2::PN_Then);auto Previous=Then->LinkedTo;
            for (auto* Target:Previous) {Then->BreakLinkTo(Target);Link(Branch->GetElsePin(),Target);}
            Link(Then,Pin(Hook,UEdGraphSchema_K2::PN_Execute));Link(Self(Selection,TEXT("Reditus_PhaseSkillSelf")),Pin(Hook,TEXT("Enemy")));
            Link(Pin(Hook,UEdGraphSchema_K2::PN_Then),Branch->GetExecPin());Link(Pin(Hook,UEdGraphSchema_K2::PN_ReturnValue),Branch->GetConditionPin());
            Link(Branch->GetThenPin(),Pin(Result,UEdGraphSchema_K2::PN_Execute));Link(Pin(Hook,TEXT("Skill")),Pin(Result,TEXT("Skill")));
        }
        else if (Selection)
        {
            auto* Result=Cast<UK2Node_FunctionResult>(Node(Selection,TEXT("Reditus_PhaseSkillResult")));
            auto* Template=Node(Selection,TEXT("K2Node_FunctionResult_ChosenEnemySkillID"));
            if (Result && !Result->FindPin(TEXT("Skill")) && Pin(Template,TEXT("Skill")))
            {
                auto OldPins=Result->Pins;
                for (auto* Old:OldPins) if (Old && Old->PinType.PinCategory!=UEdGraphSchema_K2::PC_Exec) Result->RemoveUserDefinedPinByName(Old->PinName);
                Result->bIsEditable=Cast<UK2Node_FunctionResult>(Template)->bIsEditable;
                Result->CreateUserDefinedPin(TEXT("Skill"),Template->FindPin(TEXT("Skill"))->PinType,EGPD_Input,false);
                Link(Pin(Node(Selection,TEXT("Reditus_PhaseSkillPool")),TEXT("Skill")),Result->FindPin(TEXT("Skill")));
            }
        }
        if (Save(BP)) UE_LOG(LogTemp,Display,TEXT("REDITUS_ENEMY_PHASES_SAVED: all enemies; class Phases and table Phases; IsElite identification only."));
    }
    void InstallXP()
    {
        if (!GEditor || GEditor->PlayWorld) return;
        bLinkFailed=false;
        auto* BP=Load(TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleBase.BP_BattleBase"));
        auto* Library=FindObject<UClass>(nullptr,TEXT("/Script/Chapter1Reditus.ReditusEnemyRuntimeLibrary"));
        auto* Event=BP ? Graph(BP,TEXT("EventGraph")) : nullptr;
        if (!Library || !Event || !Backup(BP,TEXT("EnemyExperience"))) return;
        if (Node(Event,TEXT("Reditus_LevelXP")) && Node(Event,TEXT("Reditus_LevelXP_DT")) &&
            Node(Event,TEXT("Reditus_CombineXP")) && Node(Event,TEXT("Reditus_CombineXP_DT")))
        {UE_LOG(LogTemp,Display,TEXT("REDITUS_ENEMY_XP_ALREADY_INSTALLED: no asset edits; designer settings retained."));return;}
        for (const FString Suffix:{FString(),FString(TEXT("_DT"))})
            if (!Node(Event,FName(*(TEXT("K2Node_VariableGet_23")+Suffix))) ||
                !Node(Event,FName(*(TEXT("K2Node_CommutativeAssociativeBinaryOperator_4")+Suffix))) ||
                !Node(Event,FName(*(TEXT("K2Node_CommutativeAssociativeBinaryOperator_0")+Suffix))))
            {UE_LOG(LogTemp,Error,TEXT("Enemy reward graph layout changed; no edits made."));return;}
        if (!Variable(BP,TEXT("ScaleEnemyXPByLevel"),UEdGraphSchema_K2::PC_Boolean,TEXT("true"),FText::FromString(TEXT("Rewards|Experience"))) ||
            !Variable(BP,TEXT("XPPerLevelGrowth"),UEdGraphSchema_K2::PC_Float,TEXT("1.0"),FText::FromString(TEXT("Rewards|Experience")))) return;
        FKismetEditorUtilities::CompileBlueprint(BP);
        for (const FString Suffix:{FString(),FString(TEXT("_DT"))})
        {
            const FName CallName(*(TEXT("Reditus_LevelXP")+Suffix));if (Node(Event,CallName)) continue;
            auto* OldReward=Node(Event,FName(*(TEXT("K2Node_VariableGet_23")+Suffix)));
            auto* Multiply=Node(Event,FName(*(TEXT("K2Node_CommutativeAssociativeBinaryOperator_4")+Suffix)));
            auto* Add=Node(Event,FName(*(TEXT("K2Node_CommutativeAssociativeBinaryOperator_0")+Suffix)));
            auto* Scaled=Call(Event,Library,TEXT("GetEnemyExperience"),CallName,Multiply->NodePosX,Multiply->NodePosY+180);
            if (!Scaled) return;
            for (auto* Actor:Pin(OldReward,UEdGraphSchema_K2::PN_Self)->LinkedTo) Link(Actor,Pin(Scaled,TEXT("Enemy")));
            Link(Get(Event,TEXT("ScaleEnemyXPByLevel"),FName(*(TEXT("Reditus_XPEnabled")+Suffix)),Scaled->NodePosX-220,Scaled->NodePosY+140),Pin(Scaled,TEXT("bScaleByLevel")));
            Link(Get(Event,TEXT("XPPerLevelGrowth"),FName(*(TEXT("Reditus_XPGrowth")+Suffix)),Scaled->NodePosX-220,Scaled->NodePosY+80),Pin(Scaled,TEXT("GrowthPerLevel")));
            ReplaceOutput(Pin(Multiply,UEdGraphSchema_K2::PN_ReturnValue),Pin(Scaled,UEdGraphSchema_K2::PN_ReturnValue));
            auto* Combine=Call(Event,Library,TEXT("CombineExperience"),FName(*(TEXT("Reditus_CombineXP")+Suffix)),Add->NodePosX,Add->NodePosY+170);
            for (auto* Input:Pin(Add,TEXT("A"))->LinkedTo) Link(Input,Pin(Combine,TEXT("CurrentTotal")));
            Link(Pin(Scaled,UEdGraphSchema_K2::PN_ReturnValue),Pin(Combine,TEXT("AdditionalExperience")));
            ReplaceOutput(Pin(Add,UEdGraphSchema_K2::PN_ReturnValue),Pin(Combine,UEdGraphSchema_K2::PN_ReturnValue));
        }
        if (Save(BP)) UE_LOG(LogTemp,Display,TEXT("REDITUS_ENEMY_XP_SAVED: shared class/table calculation; growth 1 preserves existing XP * level; no elite bonus."));
    }
    FAutoConsoleCommand Phases(TEXT("Reditus.InstallEnemyPhases"),TEXT("Install enemy phase runtime/authoring for every enemy, plus elite identification."),FConsoleCommandDelegate::CreateStatic(&InstallPhases));
    FAutoConsoleCommand Experience(TEXT("Reditus.InstallEnemyLevelExperience"),TEXT("Replace both hard-coded level XP multiplications with editable shared scaling."),FConsoleCommandDelegate::CreateStatic(&InstallXP));
    void AuditDefinitions(const TArray<FString>& Args)
    {
        auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Enemies.DT_Enemies"));
        if (!Table) return;
        const FString Tag=Args.Num()>0 ? FPaths::MakeValidFileName(Args[0]) : TEXT("current");
        const FString Path=FPaths::ProjectSavedDir()/TEXT("Temp/ReditusEliteXP")/(TEXT("DT_Enemies_")+Tag+TEXT(".json"));
        if (FFileHelper::SaveStringToFile(Table->GetTableAsJSON(EDataTableExportFlags::UseJsonObjectsForStructs),*Path))
            UE_LOG(LogTemp,Display,TEXT("REDITUS_ENEMY_DEFINITIONS_AUDIT: %d rows at %s"),Table->GetRowNames().Num(),*Path);
    }
    FAutoConsoleCommand DefinitionAudit(TEXT("Reditus.AuditEnemyDefinitions"),TEXT("Export current enemy rows for focused migration verification; no data mutation."),FConsoleCommandWithArgsDelegate::CreateStatic(&AuditDefinitions));
}
