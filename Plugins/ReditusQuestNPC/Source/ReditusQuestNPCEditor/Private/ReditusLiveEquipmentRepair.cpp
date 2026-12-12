#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "K2Node_BreakStruct.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_ClassDynamicCast.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_GetClassDefaults.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/BlueprintMapLibrary.h"
#include "Kismet/KismetArrayLibrary.h"
#include "Kismet/KismetMathLibrary.h"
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
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace ReditusQuestNPCEditor { TSharedRef<FJsonObject> ExportBlueprint(const TCHAR* Path); }
namespace ReditusLiveEquipmentRepair
{
    const FName FunctionName(TEXT("RefreshLiveEquipmentForCharacter"));
    const FName Version(TEXT("ReditusLiveEquipmentVersion"));
    const FName UnitController(TEXT("As BP JRPGPlayer Controller"));
    bool Good = true;
    UEdGraphPin* Pin(UEdGraphNode* Node, FName Name) { return Node ? Node->FindPin(Name) : nullptr; }
    UEdGraph* Graph(UBlueprint* BP, FName Name)
    { for (auto* G : BP->FunctionGraphs) if (G && G->GetFName() == Name) return G; return nullptr; }
    UEdGraphNode* Node(UEdGraph* G, FName Name)
    { if (G) for (auto* N : G->Nodes) if (N && N->GetFName() == Name) return N; return nullptr; }
    void Link(UEdGraphPin* A, UEdGraphPin* B)
    {
        if (!A || !B || !A->GetOwningNode()->GetGraph()->GetSchema()->TryCreateConnection(A, B))
        { Good = false; UE_LOG(LogTemp, Error, TEXT("Live equipment link failed: %s.%s -> %s.%s"),
            A ? *A->GetOwningNode()->GetName() : TEXT("None"), A ? *A->PinName.ToString() : TEXT("None"),
            B ? *B->GetOwningNode()->GetName() : TEXT("None"), B ? *B->PinName.ToString() : TEXT("None")); }
    }
    UEdGraphPin* Member(UEdGraphNode* N, const TCHAR* Prefix)
    { if (N) for (auto* P : N->Pins) if (P->PinName.ToString().StartsWith(FString(Prefix) + TEXT("_")) || P->PinName == Prefix) return P; Good = false; return nullptr; }
    template<class T> T* Add(UEdGraph* G, const TCHAR* Name, int32 X, int32 Y)
    {
        auto* N = NewObject<T>(G, Name, RF_Transactional); G->AddNode(N, false, false); N->CreateNewGuid(); N->PostPlacedNewNode(); N->NodePosX = X; N->NodePosY = Y; return N;
    }
    UK2Node_CallFunction* Call(UEdGraph* G, UClass* Owner, FName Name, const TCHAR* ID, int32 X, int32 Y)
    {
        auto* Function = Owner ? Owner->FindFunctionByName(Name) : nullptr;
        if (!Function) { Good = false; UE_LOG(LogTemp, Error, TEXT("Missing equipment function %s"), *Name.ToString()); return nullptr; }
        UK2Node_CallFunction* N = Owner == UKismetArrayLibrary::StaticClass() ?
            Add<UK2Node_CallArrayFunction>(G, ID, X, Y) : Add<UK2Node_CallFunction>(G, ID, X, Y);
        N->SetFromFunction(Function); N->AllocateDefaultPins(); return N;
    }
    template<class T> T* Variable(UEdGraph* G, FName Name, const TCHAR* ID, int32 X, int32 Y, UClass* Owner = nullptr)
    {
        auto* N = Add<T>(G, ID, X, Y);
        if (Owner) N->VariableReference.SetExternalMember(Name, Owner); else N->VariableReference.SetSelfMember(Name);
        N->AllocateDefaultPins(); return N;
    }
    UK2Node_IfThenElse* Branch(UEdGraph* G, const TCHAR* ID, int32 X, int32 Y)
    { auto* N = Add<UK2Node_IfThenElse>(G, ID, X, Y); N->AllocateDefaultPins(); return N; }
    UK2Node_BreakStruct* Break(UEdGraph* G, UScriptStruct* Struct, const TCHAR* ID, int32 X, int32 Y)
    { auto* N = Add<UK2Node_BreakStruct>(G, ID, X, Y); N->StructType = Struct; N->AllocateDefaultPins(); return N; }
    void OptionalPins(UK2Node* N, const TSet<FName>& Visible)
    {
        auto* Field = FindFProperty<FArrayProperty>(N->GetClass(), TEXT("ShowPinForProperties"));
        if (!Field) { Good = false; return; }
        FScriptArrayHelper Array(Field, Field->ContainerPtrToValuePtr<void>(N));
        for (int32 I = 0; I < Array.Num(); ++I)
        {
            auto* Item = reinterpret_cast<FOptionalPinFromProperty*>(Array.GetRawPtr(I));
            Item->bShowPin = Visible.Contains(Item->PropertyName);
        }
        N->ReconstructNode();
    }

    bool Build(UBlueprint* Controller, UClass* Unit, UClass* Library)
    {
        auto* DataMap = FindFProperty<FMapProperty>(Controller->GeneratedClass, TEXT("PlayerUnitDataID"));
        auto* Data = DataMap ? CastField<FStructProperty>(DataMap->ValueProp) : nullptr;
        auto* Definition = Library ? Library->FindFunctionByName(TEXT("GetEquipmentDefinition")) : nullptr;
        auto* Equipment = Definition ? FindFProperty<FStructProperty>(Definition, TEXT("EquipmentDefinitions")) : nullptr;
        if (!Data || !Equipment || !FindFProperty<FObjectPropertyBase>(Unit, UnitController)) return false;
        auto* G = FBlueprintEditorUtils::CreateNewGraph(Controller, FunctionName, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
        FBlueprintEditorUtils::AddFunctionGraph<UFunction>(Controller, G, true, nullptr);
        UK2Node_FunctionEntry* Entry = nullptr;
        for (auto* N : G->Nodes) if (auto* E = Cast<UK2Node_FunctionEntry>(N)) Entry = E;
        if (!Entry) return false;
        Entry->AddExtraFlags(FUNC_Public | FUNC_BlueprintCallable);
        Entry->MetaData.Category = FText::FromString(TEXT("Equipment|Live Battle"));
        FEdGraphPinType Name; Name.PinCategory = UEdGraphSchema_K2::PC_Name;
        Entry->CreateUserDefinedPin(TEXT("CharacterID"), Name, EGPD_Output, false);
        auto* Self = Add<UK2Node_Self>(G, TEXT("LiveEquipment_Self"), -250, 350); Self->AllocateDefaultPins();
        auto* Map = Variable<UK2Node_VariableGet>(G, TEXT("PlayerUnitDataID"), TEXT("LiveEquipment_Data"), 0, 250);
        auto* Find = Call(G, UBlueprintMapLibrary::StaticClass(), TEXT("Map_Find"), TEXT("LiveEquipment_FindData"), 230, 250);
        Link(Pin(Map, TEXT("PlayerUnitDataID")), Pin(Find, TEXT("TargetMap"))); Link(Pin(Entry, TEXT("CharacterID")), Pin(Find, TEXT("Key")));
        auto* ValidData = Branch(G, TEXT("LiveEquipment_HasData"), 260, 0);
        Link(Pin(Entry, TEXT("then")), ValidData->GetExecPin()); Link(Pin(Find, TEXT("ReturnValue")), ValidData->GetConditionPin());
        auto* Row = Break(G, Data->Struct, TEXT("LiveEquipment_PartyRow"), 480, 400);
        Link(Pin(Find, TEXT("Value")), Pin(Row, Data->Struct->GetFName()));
        auto* Actors = Call(G, UGameplayStatics::StaticClass(), TEXT("GetAllActorsOfClass"), TEXT("LiveEquipment_Actors"), 520, 0);
        Pin(Actors, TEXT("ActorClass"))->DefaultObject = Unit;
        Link(Pin(Self, TEXT("self")), Pin(Actors, TEXT("WorldContextObject"))); Link(ValidData->GetThenPin(), Pin(Actors, TEXT("execute")));
        auto* Loop = Add<UK2Node_MacroInstance>(G, TEXT("LiveEquipment_ForEach"), 800, 0);
        Loop->SetMacroGraph(LoadObject<UEdGraph>(nullptr, TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros:ForEachLoop"))); Loop->AllocateDefaultPins();
        Link(Pin(Actors, TEXT("then")), Pin(Loop, TEXT("Exec"))); Link(Pin(Actors, TEXT("OutActors")), Pin(Loop, TEXT("Array")));
        auto* Cast = Add<UK2Node_DynamicCast>(G, TEXT("LiveEquipment_Unit"), 1040, 0); Cast->TargetType = Unit; Cast->AllocateDefaultPins();
        Link(Pin(Loop, TEXT("LoopBody")), Pin(Cast, TEXT("execute"))); Link(Pin(Loop, TEXT("Array Element")), Pin(Cast, TEXT("Object")));
        UEdGraphPin* Actor = Cast->GetCastResultPin();
        auto* ID = Variable<UK2Node_VariableGet>(G, TEXT("CharacterID"), TEXT("LiveEquipment_CharacterID"), 1050, 250, Unit);
        auto* Owner = Variable<UK2Node_VariableGet>(G, UnitController, TEXT("LiveEquipment_Owner"), 1050, 430, Unit);
        Link(Actor, Pin(ID, TEXT("self"))); Link(Actor, Pin(Owner, TEXT("self")));
        auto* SameID = Call(G, UKismetMathLibrary::StaticClass(), TEXT("EqualEqual_NameName"), TEXT("LiveEquipment_SameID"), 1300, 250);
        auto* SameOwner = Call(G, UKismetMathLibrary::StaticClass(), TEXT("EqualEqual_ObjectObject"), TEXT("LiveEquipment_SameOwner"), 1300, 430);
        Link(Pin(ID, TEXT("CharacterID")), Pin(SameID, TEXT("A"))); Link(Pin(Entry, TEXT("CharacterID")), Pin(SameID, TEXT("B")));
        Link(Pin(Owner, UnitController), Pin(SameOwner, TEXT("A"))); Link(Pin(Self, TEXT("self")), Pin(SameOwner, TEXT("B")));
        auto* Match = Call(G, UKismetMathLibrary::StaticClass(), TEXT("BooleanAND"), TEXT("LiveEquipment_Matches"), 1530, 260);
        Link(Pin(SameID, TEXT("ReturnValue")), Pin(Match, TEXT("A"))); Link(Pin(SameOwner, TEXT("ReturnValue")), Pin(Match, TEXT("B")));
        auto* Only = Branch(G, TEXT("LiveEquipment_OnlyThisCharacter"), 1540, 0);
        Link(Pin(Cast, TEXT("then")), Only->GetExecPin()); Link(Pin(Match, TEXT("ReturnValue")), Only->GetConditionPin());
        auto* Stats = Call(G, Library, TEXT("GetPlayerUnitStatsFromID"), TEXT("LiveEquipment_Stats"), 1800, -750);
        Link(Only->GetThenPin(), Pin(Stats, TEXT("execute")));
        // ID-created units do not populate the old class-based stat curves.
        // Use the exact calculator used by InitializePlayerUnitID instead.
        Link(Pin(Entry, TEXT("CharacterID")), Pin(Stats, TEXT("CharacterID")));
        Link(Pin(Find, TEXT("Value")), Pin(Stats, TEXT("playerUnitData")));
        auto* StatsField = FindFProperty<FStructProperty>(Library->FindFunctionByName(TEXT("GetPlayerUnitStatsFromID")), TEXT("playerUnitStats"));
        if (!StatsField) return false;
        auto* StatRow = Break(G, StatsField->Struct, TEXT("LiveEquipment_StatValues"), 1800, -400);
        Link(Pin(Stats, TEXT("playerUnitStats")), Pin(StatRow, StatsField->Struct->GetFName()));
        auto* StatsFound = Branch(G, TEXT("LiveEquipment_StatsFound"), 2090, -750);
        Link(Pin(Stats, TEXT("then")), StatsFound->GetExecPin()); Link(Pin(Stats, TEXT("Found")), StatsFound->GetConditionPin());
        UEdGraphPin* StatEnd = StatsFound->GetThenPin();
        struct FStatField { const TCHAR* Key; const TCHAR* Value; };
        const FStatField StatFields[] = {
            {TEXT("maxHP"), TEXT("maxHP")}, {TEXT("maxMP"), TEXT("maxMP")}, {TEXT("maxAttack"), TEXT("Attack")},
            {TEXT("defense"), TEXT("defense")}, {TEXT("speed"), TEXT("speed")}, {TEXT("hit"), TEXT("hit")},
            {TEXT("maxMagicalAttack"), TEXT("MagicalAttack")}, {TEXT("magicalDefense"), TEXT("magicDefense")},
            {TEXT("Critical"), TEXT("criticalhit")}, {TEXT("MaxOverdrivePoints"), TEXT("maxOverdrivepoints")},
            {TEXT("MaxExhaustionPoints"), TEXT("MaxExhaustionPoints")}};
        int32 StatX = 2340;
        for (const auto& Field : StatFields)
        {
            const FString StatID = FString(TEXT("LiveEquipment_Stat_")) + Field.Key;
            auto* Set = Variable<UK2Node_VariableSet>(G, Field.Key, *StatID, StatX, -750, Unit);
            Link(StatEnd, Pin(Set, TEXT("execute"))); Link(Actor, Pin(Set, TEXT("self"))); Link(Member(StatRow, Field.Value), Pin(Set, Field.Key));
            StatEnd = Pin(Set, TEXT("then")); StatX += 240;
        }
        auto* Skills = Variable<UK2Node_VariableGet>(G, TEXT("availableBattleSkills"), TEXT("LiveEquipment_Skills"), 1810, 260, Unit);
        Link(Actor, Pin(Skills, TEXT("self")));
        auto* Clear = Call(G, UKismetArrayLibrary::StaticClass(), TEXT("Array_Clear"), TEXT("LiveEquipment_ClearSkills"), 2060, 0);
        Link(StatEnd, Pin(Clear, TEXT("execute"))); Link(StatsFound->GetElsePin(), Pin(Clear, TEXT("execute")));
        Link(Pin(Skills, TEXT("availableBattleSkills")), Pin(Clear, TEXT("TargetArray")));
        auto* Rebuild = Call(G, Unit, TEXT("SetBattleSkills"), TEXT("LiveEquipment_RebuildSkills"), 2300, 0);
        Link(Pin(Clear, TEXT("then")), Pin(Rebuild, TEXT("execute"))); Link(Actor, Pin(Rebuild, TEXT("self")));
        auto* Ranged = Variable<UK2Node_VariableSet>(G, TEXT("IsRangedUnit"), TEXT("LiveEquipment_SetRanged"), 2550, 0, Unit);
        Link(Pin(Rebuild, TEXT("then")), Pin(Ranged, TEXT("execute"))); Link(Actor, Pin(Ranged, TEXT("self")));
        Link(Member(Row, TEXT("EffectiveIsRangeUnit")), Pin(Ranged, TEXT("IsRangedUnit")));
        auto* IsRanged = Branch(G, TEXT("LiveEquipment_IsRanged"), 2810, 0);
        Link(Pin(Ranged, TEXT("then")), IsRanged->GetExecPin()); Link(Pin(Ranged, TEXT("Output_Get")), IsRanged->GetConditionPin());
        auto* Class = Call(G, UGameplayStatics::StaticClass(), TEXT("GetObjectClass"), TEXT("LiveEquipment_GetClass"), 2540, 350);
        Link(Actor, Pin(Class, TEXT("Object")));
        auto* TypedClass = Add<UK2Node_ClassDynamicCast>(G, TEXT("LiveEquipment_PlayerClass"), 2650, 600);
        TypedClass->TargetType = Unit; TypedClass->SetPurity(true); TypedClass->AllocateDefaultPins();
        Link(Pin(Class, TEXT("ReturnValue")), Pin(TypedClass, TEXT("Class")));
        auto* Defaults = Add<UK2Node_GetClassDefaults>(G, TEXT("LiveEquipment_CharacterDefaults"), 2810, 350); Defaults->AllocateDefaultPins();
        Defaults->FindClassPin()->DefaultObject = Unit; Defaults->PinDefaultValueChanged(Defaults->FindClassPin());
        Link(TypedClass->GetCastResultPin(), Defaults->FindClassPin());
        OptionalPins(Defaults, {TEXT("AttackAnimation"), TEXT("projectile"), TEXT("AttackWeaponParticleEffectPlayer")});
        auto* Gun = Variable<UK2Node_VariableSet>(G, TEXT("AttackAnimation"), TEXT("LiveEquipment_RangedAnimation"), 3070, -100, Unit);
        Pin(Gun, TEXT("AttackAnimation"))->DefaultValue = TEXT("NewEnumerator2");
        auto* Normal = Variable<UK2Node_VariableSet>(G, TEXT("AttackAnimation"), TEXT("LiveEquipment_DefaultAnimation"), 3070, 130, Unit);
        Link(Actor, Pin(Gun, TEXT("self"))); Link(Actor, Pin(Normal, TEXT("self")));
        Link(IsRanged->GetThenPin(), Pin(Gun, TEXT("execute"))); Link(IsRanged->GetElsePin(), Pin(Normal, TEXT("execute")));
        Link(Pin(Defaults, TEXT("AttackAnimation")), Pin(Normal, TEXT("AttackAnimation")));
        auto* Lookup = Call(G, Library, TEXT("GetEquipmentDefinition"), TEXT("LiveEquipment_WeaponDefinition"), 3340, 0);
        Link(Pin(Gun, TEXT("then")), Pin(Lookup, TEXT("execute"))); Link(Pin(Normal, TEXT("then")), Pin(Lookup, TEXT("execute")));
        Link(Member(Row, TEXT("Weapon")), Pin(Lookup, TEXT("EquipmentID")));
        auto* Weapon = Break(G, Equipment->Struct, TEXT("LiveEquipment_WeaponRow"), 3360, 340);
        Link(Pin(Lookup, TEXT("EquipmentDefinitions")), Pin(Weapon, Equipment->Struct->GetFName()));
        auto* Found = Branch(G, TEXT("LiveEquipment_ValidWeapon"), 3630, 0);
        Link(Pin(Lookup, TEXT("then")), Found->GetExecPin()); Link(Pin(Lookup, TEXT("Found")), Found->GetConditionPin());
        auto* FX = Variable<UK2Node_VariableSet>(G, TEXT("AttackWeaponParticleEffectPlayer"), TEXT("LiveEquipment_WeaponFX"), 3880, -80, Unit);
        auto* BaseFX = Variable<UK2Node_VariableSet>(G, TEXT("AttackWeaponParticleEffectPlayer"), TEXT("LiveEquipment_BaseFX"), 3880, 170, Unit);
        Link(Actor, Pin(FX, TEXT("self"))); Link(Actor, Pin(BaseFX, TEXT("self")));
        Link(Found->GetThenPin(), Pin(FX, TEXT("execute"))); Link(Found->GetElsePin(), Pin(BaseFX, TEXT("execute")));
        Link(Member(Weapon, TEXT("WeaponParticleEffect")), Pin(FX, TEXT("AttackWeaponParticleEffectPlayer")));
        Link(Pin(Defaults, TEXT("AttackWeaponParticleEffectPlayer")), Pin(BaseFX, TEXT("AttackWeaponParticleEffectPlayer")));
        auto* ClassValid = Call(G, UKismetSystemLibrary::StaticClass(), TEXT("IsValidClass"), TEXT("LiveEquipment_HasLegacyProjectile"), 3880, 420);
        Link(Member(Weapon, TEXT("LegacyProjectileClass")), Pin(ClassValid, TEXT("Class")));
        auto* Legacy = Branch(G, TEXT("LiveEquipment_ChooseProjectile"), 4180, -80);
        Link(Pin(FX, TEXT("then")), Legacy->GetExecPin()); Link(Pin(ClassValid, TEXT("ReturnValue")), Legacy->GetConditionPin());
        auto* Projectile = Variable<UK2Node_VariableSet>(G, TEXT("projectile"), TEXT("LiveEquipment_Projectile"), 4450, -140, Unit);
        auto* BaseProjectile = Variable<UK2Node_VariableSet>(G, TEXT("projectile"), TEXT("LiveEquipment_BaseProjectile"), 4450, 170, Unit);
        Link(Actor, Pin(Projectile, TEXT("self"))); Link(Actor, Pin(BaseProjectile, TEXT("self")));
        Link(Legacy->GetThenPin(), Pin(Projectile, TEXT("execute"))); Link(Legacy->GetElsePin(), Pin(BaseProjectile, TEXT("execute"))); Link(Pin(BaseFX, TEXT("then")), Pin(BaseProjectile, TEXT("execute")));
        Link(Member(Weapon, TEXT("LegacyProjectileClass")), Pin(Projectile, TEXT("projectile"))); Link(Pin(Defaults, TEXT("projectile")), Pin(BaseProjectile, TEXT("projectile")));
        return Good;
    }

    void Repair()
    {
        if (!GEditor || GEditor->PlayWorld) { UE_LOG(LogTemp, Error, TEXT("Stop Play before repairing live equipment.")); return; }
        TStrongObjectPtr<UBlueprint> Controller(LoadObject<UBlueprint>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGPlayerController.BP_JRPGPlayerController")));
        TStrongObjectPtr<UClass> Unit(LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C")));
        TStrongObjectPtr<UClass> Library(LoadClass<UObject>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGFunctionLibrary.BP_JRPGFunctionLibrary_C")));
        if (!Controller.IsValid() || !Unit.IsValid() || !Library.IsValid()) return;
        auto* BP = Controller.Get();
        const FString Installed = BP->GetOutermost()->GetMetaData()->GetValue(BP, Version);
        if (Installed == TEXT("2")) { UE_LOG(LogTemp, Display, TEXT("REDITUS_LIVE_EQUIPMENT_ALREADY_REPAIRED")); return; }
        const bool Upgrade = Installed == TEXT("1");
        if (auto* Partial = Graph(BP, FunctionName))
        {
            bool OnlyGeneratedNodes = true;
            for (auto* N : Partial->Nodes)
                if (N && !Cast<UK2Node_FunctionEntry>(N) && !Cast<UK2Node_FunctionResult>(N) && !N->GetName().StartsWith(TEXT("LiveEquipment_"))) OnlyGeneratedNodes = false;
            if (!OnlyGeneratedNodes) { UE_LOG(LogTemp, Error, TEXT("Live equipment function has custom edits; inspect before changing it.")); return; }
        }
        FString File; if (!FPackageName::DoesPackageExist(BP->GetOutermost()->GetName(), nullptr, &File)) return;
        const FString Backup = FPaths::ProjectSavedDir() / TEXT("ReditusBridgeEquipment") / FDateTime::Now().ToString(TEXT("Patch_%Y%m%d_%H%M%S"));
        IFileManager::Get().MakeDirectory(*Backup, true);
        FString Before; FJsonSerializer::Serialize(ReditusQuestNPCEditor::ExportBlueprint(*BP->GetPathName()), TJsonWriterFactory<>::Create(&Before));
        if (IFileManager::Get().Copy(*(Backup / TEXT("BP_JRPGPlayerController.uasset")), *File, false) != COPY_OK || !FFileHelper::SaveStringToFile(Before, *(Backup / TEXT("controller.loaded.json")))) return;
        BP->Modify(); Good = true;
        if (auto* Partial = Graph(BP, FunctionName)) FBlueprintEditorUtils::RemoveGraph(BP, Partial, EGraphRemoveFlags::MarkTransient);
        if (!Build(BP, Unit.Get(), Library.Get())) { UE_LOG(LogTemp, Error, TEXT("Live equipment graph validation failed. Original loaded graph is backed up at %s"), *Backup); return; }
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status == BS_Error) return;
        auto* Modify = Graph(BP, TEXT("Equipment Modifications"));
        auto* Entry = Node(Modify, TEXT("K2Node_FunctionEntry_1"));
        if (!Upgrade) for (const TCHAR* ID : {TEXT("K2Node_CallFunction_13"), TEXT("K2Node_CallFunction_16")})
        {
            auto* End = Node(Modify, ID); auto* Out = Pin(End, TEXT("then"));
            if (!Out || Out->LinkedTo.Num()) { Good = false; break; }
            auto* Hook = Call(Modify, BP->GeneratedClass, FunctionName, ID == FString(TEXT("K2Node_CallFunction_13")) ? TEXT("LiveEquipment_RefreshBase") : TEXT("LiveEquipment_RefreshWeapon"), End->NodePosX + 270, End->NodePosY);
            Link(Out, Pin(Hook, TEXT("execute"))); Link(Pin(Entry, TEXT("playerUnit")), Pin(Hook, TEXT("CharacterID")));
        }
        if (!Good) return;
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP); FKismetEditorUtilities::CompileBlueprint(BP);
        if (BP->Status == BS_Error) return;
        BP->GetOutermost()->GetMetaData()->SetValue(BP, Version, TEXT("2")); BP->MarkPackageDirty();
        if (UEditorLoadingAndSavingUtils::SavePackages({BP->GetOutermost()}, true))
            UE_LOG(LogTemp, Display, TEXT("REDITUS_LIVE_EQUIPMENT_SAVED: editable shared refresh after equipment recalculation. Backup: %s"), *Backup);
    }

    // UE4's Python call_method treats Blueprint function locals as inputs.
    // This editor-only probe invokes the normal function exactly as a BP call
    // does, with its optional accessory flags left at their default false.
    void DebugEquip(const TArray<FString>& Args)
    {
        if (!GEditor || !GEditor->PlayWorld || (Args.Num() != 1 && Args.Num() != 2)) return;
        auto* PC = UGameplayStatics::GetPlayerController(GEditor->PlayWorld, 0);
        auto* F = PC ? PC->FindFunction(Args.Num() == 2 ? TEXT("WearEquipmentOnUnit") : TEXT("RefreshLiveEquipmentForCharacter")) : nullptr;
        auto* Character = F ? FindFProperty<FNameProperty>(F, TEXT("characterID")) : nullptr;
        auto* Equipment = F ? FindFProperty<FNameProperty>(F, TEXT("equipment")) : nullptr;
        if (!Character || !Character->HasAnyPropertyFlags(CPF_Parm) || (Args.Num() == 2 && (!Equipment || !Equipment->HasAnyPropertyFlags(CPF_Parm)))) return;
        FStructOnScope Params(F);
        Character->SetPropertyValue_InContainer(Params.GetStructMemory(), FName(*Args[0]));
        if (Equipment) Equipment->SetPropertyValue_InContainer(Params.GetStructMemory(), FName(*Args[1]));
        PC->ProcessEvent(F, Params.GetStructMemory());
        UE_LOG(LogTemp, Display, TEXT("REDITUS_DEBUG_LIVE_EQUIP: %s / %s"), *Args[0], Args.Num() == 2 ? *Args[1] : TEXT("refresh"));
    }

    void DebugAnimation(const TArray<FString>& Args)
    {
        if (!GEditor || !GEditor->PlayWorld || Args.Num() != 1) return;
        auto* UnitClass = LoadClass<AActor>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
        if (!UnitClass) return;
        const auto Object = [](UObject* Owner, FName Name) -> UObject*
        { auto* P = Owner ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr; return P ? P->GetObjectPropertyValue_InContainer(Owner) : nullptr; };
        const auto Number = [](UObject* Owner, FName Name) -> int64
        { auto* P = Owner ? FindFProperty<FNumericProperty>(Owner->GetClass(), Name) : nullptr; return P ? P->GetSignedIntPropertyValue(P->ContainerPtrToValuePtr<void>(Owner)) : -1; };
        TArray<AActor*> Units; UGameplayStatics::GetAllActorsOfClass(GEditor->PlayWorld, UnitClass, Units);
        for (auto* Unit : Units)
        {
            auto* ID = FindFProperty<FNameProperty>(UnitClass, TEXT("CharacterID"));
            if (!ID || ID->GetPropertyValue_InContainer(Unit) != FName(*Args[0])) continue;
            UObject* Instance = Object(Object(Unit, TEXT("Pixel2D")), TEXT("AnimScriptInstance"));
            auto Report = MakeShared<FJsonObject>();
            Report->SetStringField(TEXT("unit"), Unit->GetPathName());
            Report->SetStringField(TEXT("animation_instance"), GetPathNameSafe(Instance));
            Report->SetNumberField(TEXT("actor_attack_animation"), Number(Unit, TEXT("AttackAnimation")));
            Report->SetNumberField(TEXT("instance_attack_animation"), Number(Instance, TEXT("AttackAnim")));
            Report->SetNumberField(TEXT("max_hp"), Number(Unit, TEXT("maxHP")));
            Report->SetNumberField(TEXT("max_mp"), Number(Unit, TEXT("maxMP")));
            FString Text; FJsonSerializer::Serialize(Report, TJsonWriterFactory<>::Create(&Text));
            FFileHelper::SaveStringToFile(Text, *(FPaths::ProjectSavedDir() / TEXT("Temp/ReditusBridgeEquipment/native_animation.json")));
            return;
        }
    }
}

static FAutoConsoleCommand ReditusLiveEquipmentRepairCommand(TEXT("Reditus.RepairLiveEquipment"),
    TEXT("Back up the loaded controller, add an editable live equipment refresh, compile and save."),
    FConsoleCommandDelegate::CreateStatic(&ReditusLiveEquipmentRepair::Repair));
static FAutoConsoleCommand ReditusDebugLiveEquipmentCommand(TEXT("Reditus.DebugLiveEquip"),
    TEXT("PIE-only equipment verification: CharacterID [EquipmentID]. Calls normal equip, or only refreshes when no equipment ID is provided."),
    FConsoleCommandWithArgsDelegate::CreateStatic(&ReditusLiveEquipmentRepair::DebugEquip));
static FAutoConsoleCommand ReditusDebugLiveAnimationCommand(TEXT("Reditus.DebugLiveEquipmentAnimation"),
    TEXT("PIE-only readback of CharacterID's live Pixel2D animation selection and stat caps."),
    FConsoleCommandWithArgsDelegate::CreateStatic(&ReditusLiveEquipmentRepair::DebugAnimation));
