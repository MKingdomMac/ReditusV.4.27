#include "ReditusDefenseEncounter.h"
#include "ReditusOverworldEncounterComponent.h"
#include "../UI/ReditusPartyRosterView.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Components/ActorComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/UObjectIterator.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PawnMovementComponent.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"

namespace
{
    TArray<FName> Names(const UObject* Object,FName Field)
    {
        TArray<FName> Out;
        const auto* P=IsValid(Object) ? FindFProperty<FArrayProperty>(Object->GetClass(),Field) : nullptr;
        const auto* Inner=P ? CastField<FNameProperty>(P->Inner) : nullptr;
        if (!Inner) return Out;
        FScriptArrayHelper A(P,P->ContainerPtrToValuePtr<void>(Object));
        for (int32 I=0;I<A.Num();++I) Out.Add(Inner->GetPropertyValue(A.GetRawPtr(I)));
        return Out;
    }
    UObject* ObjectValue(const UObject* Object,FName Field)
    {
        const auto* P=IsValid(Object) ? FindFProperty<FObjectPropertyBase>(Object->GetClass(),Field) : nullptr;
        return P ? P->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }
    void StopRetiredIcons(UWorld* World)
    {
        // Repossessing the party can retire a squad pawn from Blueprint as
        // well as from the loop below. Check after both have finished. A
        // detached icon retains its AlwaysTick timer until Slate releases it.
        if (!World || World->bIsTearingDown) return;
        for (TObjectIterator<UUserWidget> It;It;++It)
        {
            if (!IsValid(*It) || It->GetClass()->GetFName()!=TEXT("MinimapInternal_Icon_C") || It->GetWorld()!=World) continue;
            UObject* Icon=ObjectValue(*It,TEXT("MapIconComp"));
            if (Icon && !IsValid(Icon)) It->CancelLatentActions();
        }
    }
    bool ReadDefenseFlag(const UObject* Object,FName Field)
    {
        const auto* P=IsValid(Object) ? FindFProperty<FBoolProperty>(Object->GetClass(),Field) : nullptr;
        return P && P->GetPropertyValue_InContainer(Object);
    }
    FProperty* Field(const UStruct* Struct,const TCHAR* Stem)
    {
        FString Wanted(Stem);Wanted.ReplaceInline(TEXT(" "),TEXT(""));
        for (TFieldIterator<FProperty> It(Struct);It;++It)
        {
            FString N=It->GetName();N.ReplaceInline(TEXT(" "),TEXT(""));
            if (N.Equals(Wanted,ESearchCase::IgnoreCase) || N.StartsWith(Wanted+TEXT("_"),ESearchCase::IgnoreCase)) return *It;
        }
        return nullptr;
    }
    UDataTable* Members()
    { return LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers")); }
    UClass* ExploreClass(FName ID)
    {
        auto* Table=Members();const auto* Row=Table ? Table->GetRowMap().FindRef(ID) : nullptr;
        if (!Row) return nullptr;
        auto* P=Field(Table->GetRowStruct(),TEXT("ExploreCharacter"));
        if (auto* Soft=CastField<FSoftClassProperty>(P)) return Cast<UClass>(Soft->GetPropertyValue_InContainer(Row).LoadSynchronous());
        if (auto* Class=CastField<FClassProperty>(P)) return Cast<UClass>(Class->GetObjectPropertyValue_InContainer(Row));
        return nullptr;
    }
    void Call(UObject* Object,FName FunctionName)
    {
        if (auto* Function=IsValid(Object) ? Object->FindFunction(FunctionName) : nullptr)
        { FStructOnScope Args(Function);Object->ProcessEvent(Function,Args.GetStructMemory()); }
    }
    int32 DataIndex(FScriptMapHelper& Data,const FNameProperty* Key,FName ID)
    {
        for (int32 I=0;I<Data.GetMaxIndex();++I) if (Data.IsValidIndex(I) && Key->GetPropertyValue(Data.GetKeyPtr(I))==ID) return I;
        return INDEX_NONE;
    }
    // Fixed squads may contain authored guest units which have never joined the roster.
    // Supply a temporary record for a guest, without editing inventory or a member's loadout.
    bool SeedGuest(APlayerController* Player,FName ID)
    {
        auto* P=FindFProperty<FMapProperty>(Player->GetClass(),TEXT("PlayerUnitDataID"));
        auto* Key=P ? CastField<FNameProperty>(P->KeyProp) : nullptr;
        auto* Value=P ? CastField<FStructProperty>(P->ValueProp) : nullptr;
        if (!Key || !Value) return false;
        FScriptMapHelper Data(P,P->ContainerPtrToValuePtr<void>(Player));
        if (DataIndex(Data,Key,ID)!=INDEX_NONE) return false;
        FStructOnScope Row(Value->Struct);
        auto* Table=Members();const auto* Definition=Table ? Table->GetRowMap().FindRef(ID) : nullptr;
        auto* Stats=Table ? CastField<FStructProperty>(Field(Table->GetRowStruct(),TEXT("FirstLevelStats"))) : nullptr;
        if (Definition && Stats)
        {
            const void* Initial=Stats->ContainerPtrToValuePtr<void>(Definition);
            for (const auto& Pair:{TPair<const TCHAR*,const TCHAR*>(TEXT("currentHP"),TEXT("maxHP")),TPair<const TCHAR*,const TCHAR*>(TEXT("curentMP"),TEXT("maxMP"))})
            {
                auto* Target=CastField<FIntProperty>(Field(Value->Struct,Pair.Key));
                auto* Source=CastField<FIntProperty>(Field(Stats->Struct,Pair.Value));
                if (Target && Source) Target->SetPropertyValue_InContainer(Row.GetStructMemory(),Source->GetPropertyValue_InContainer(Initial));
            }
        }
        if (Definition)
        {
            // The exploration character is shared by melee and ranged units.
            // The unit's starting equipment selects its attack in the battle Blueprint.
            for (const TCHAR* Slot : {TEXT("Weapon"),TEXT("Armor"),TEXT("Helm"),TEXT("Boots")})
            {
                const FString SourceName=FString(TEXT("Starting"))+Slot+TEXT("ID");
                auto* Source=Field(Table->GetRowStruct(),*SourceName);
                auto* Target=Field(Value->Struct,Slot);
                if (!Source || !Target) continue;
                FName Item=NAME_None;
                if (auto* Name=CastField<FNameProperty>(Source)) Item=Name->GetPropertyValue_InContainer(Definition);
                else if (auto* Text=CastField<FStrProperty>(Source)) Item=FName(*Text->GetPropertyValue_InContainer(Definition));
                if (Item.IsNone()) continue;
                if (auto* Name=CastField<FNameProperty>(Target)) Name->SetPropertyValue_InContainer(Row.GetStructMemory(),Item);
                else if (auto* Text=CastField<FStrProperty>(Target)) Text->SetPropertyValue_InContainer(Row.GetStructMemory(),Item.ToString());
                if (FCString::Strcmp(Slot,TEXT("Weapon"))!=0) continue;
                // These cached fields normally come from the equipment menu.
                // A temporary guest never goes through that menu.
                auto* Gear=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Equipment.DT_Equipment"));
                const auto* Weapon=Gear ? Gear->GetRowMap().FindRef(Item) : nullptr;
                if (!Weapon) continue;
                auto* Ranged=CastField<FBoolProperty>(Field(Gear->GetRowStruct(),TEXT("IsRangedUnit")));
                auto* UsesRange=CastField<FBoolProperty>(Field(Value->Struct,TEXT("EffectiveIsRangeUnit")));
                if (Ranged && UsesRange) UsesRange->SetPropertyValue_InContainer(Row.GetStructMemory(),Ranged->GetPropertyValue_InContainer(Weapon));
                auto* Element=Field(Gear->GetRowStruct(),TEXT("AttackElement"));
                auto* Effective=Field(Value->Struct,TEXT("EffectiveAttackElement"));
                if (Element && Effective && Effective->SameType(Element))
                    Effective->CopyCompleteValue(Effective->ContainerPtrToValuePtr<void>(Row.GetStructMemory()),Element->ContainerPtrToValuePtr<void>(Weapon));
            }
        }
        Data.AddPair(&ID,Row.GetStructMemory());
        return true;
    }
}

void UReditusDefenseDraft::Initialize(const TArray<FName>& Reserves,const TArray<FName>& Active,int32 Maximum)
{
    Squads.Empty();Squads.SetNum(3);Eligible.Empty();MaximumSquadSize=FMath::Max(1,Maximum);
    for (FName ID:Reserves) if (!ID.IsNone() && !Active.Contains(ID)) Eligible.AddUnique(ID);
}
bool UReditusDefenseDraft::Assign(FName Unit,int32 SquadIndex)
{
    if (!Squads.IsValidIndex(SquadIndex) || !Eligible.Contains(Unit) || Squads[SquadIndex].Units.Num()>=MaximumSquadSize) return false;
    for (const auto& Squad:Squads) if (Squad.Units.Contains(Unit)) return false;
    Squads[SquadIndex].Units.Add(Unit);return true;
}
bool UReditusDefenseDraft::Remove(FName Unit)
{
    bool Removed=false;for (auto& Squad:Squads) Removed=Squad.Units.Remove(Unit)>0 || Removed;return Removed;
}
bool UReditusDefenseDraft::Validate(FText& Reason) const
{
    if (AdditionalUnitsNeeded()>0)
    {
        Reason=FText::Format(NSLOCTEXT("ReditusDefense","Shortage","You need {0} more eligible reserve unit(s) to field three squads."),FText::AsNumber(AdditionalUnitsNeeded()));return false;
    }
    if (Squads.Num()!=3) { Reason=NSLOCTEXT("ReditusDefense","ThreeSquads","Exactly three squads are required.");return false; }
    TSet<FName> Used;
    for (const auto& Squad:Squads)
    {
        if (!Squad.Units.Num() || Squad.Units.Num()>MaximumSquadSize)
        { Reason=NSLOCTEXT("ReditusDefense","SquadSize","Assign at least one unit to each squad, within the maximum size.");return false; }
        for (FName ID:Squad.Units)
        {
            if (!Eligible.Contains(ID) || Used.Contains(ID))
            { Reason=NSLOCTEXT("ReditusDefense","Duplicate","Each eligible reserve unit can be assigned once. Active party units cannot be drafted.");return false; }
            Used.Add(ID);
        }
    }
    Reason=FText::GetEmpty();return true;
}

AReditusDefenseEncounter::AReditusDefenseEncounter()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("DefenseOrigin"));
    FixedSquads.SetNum(3);Routes.SetNum(3);
    for (int32 I=0;I<3;++I) FixedSquads[I].StartTransform.SetLocation(FVector(0,(I-1)*500.f,0));
}
void AReditusDefenseEncounter::BeginPlay()
{
    Super::BeginPlay();
    if (StageAttackers && SetupMode==EReditusDefenseSetupMode::FixedSquads)
    {
        HoldRoutes();
        for (auto& Entry:Attackers) if (auto* Enemy=Entry.Actor.Get())
        {
            Enemy->SetActorHiddenInGame(true);
            // BP_BattleBase looks up a table override at each formation slot,
            // even for legacy class-based groups. Preserve any authored rows.
            auto* Battle=ObjectValue(Enemy,TEXT("battle"));
            auto* Slots=Battle ? FindFProperty<FArrayProperty>(Battle->GetClass(),TEXT("enemySpawnLocations")) : nullptr;
            auto* Overrides=FindFProperty<FArrayProperty>(Enemy->GetClass(),TEXT("TableEnemySpawns"));
            if (Slots && Overrides && CastField<FStructProperty>(Overrides->Inner))
            {
                FScriptArrayHelper Positions(Slots,Slots->ContainerPtrToValuePtr<void>(Battle));
                FScriptArrayHelper Rows(Overrides,Overrides->ContainerPtrToValuePtr<void>(Enemy));
                if (Rows.Num()<Positions.Num()) Rows.Resize(Positions.Num());
            }
        }
    }
    if (AutoStart) GetWorldTimerManager().SetTimer(AutoStartTimer,FTimerDelegate::CreateWeakLambda(this,[this]
    {
        if (State!=EReditusDefenseState::Unstarted) { GetWorldTimerManager().ClearTimer(AutoStartTimer);return; }
        auto* PC=UGameplayStatics::GetPlayerController(this,0);
        if (PC && PC->GetPawn() && !ReadDefenseFlag(PC,TEXT("isInputBlocked"))) RequestStart(PC);
    }),0.5f,true);
}
AReditusDefenseEncounter* AReditusDefenseEncounter::FindFor(const UObject* Context)
{
    auto* World=IsValid(Context) ? Context->GetWorld() : nullptr;
    if (!World) return nullptr;
    for (TActorIterator<AReditusDefenseEncounter> It(World);It;++It)
        if (It->HasLocalRoster()) return *It;
    return nullptr;
}
bool AReditusDefenseEncounter::HasLocalRoster() const
{ return State==EReditusDefenseState::Running || RestorePending; }
bool AReditusDefenseEncounter::Exploring() const
{
    const auto* P=IsValid(Player) ? FindFProperty<FByteProperty>(Player->GetClass(),TEXT("gameState")) : nullptr;
    return Player && (!P || (P->Enum && P->GetPropertyValue_InContainer(Player)==P->Enum->GetValueByNameString(TEXT("NewEnumerator0"))));
}
bool AReditusDefenseEncounter::RequestStart(APlayerController* InPlayer)
{
    if (State!=EReditusDefenseState::Unstarted) return false;
    Player=InPlayer ? InPlayer : UGameplayStatics::GetPlayerController(this,0);
    if (!Player || !Exploring()) { Status=NSLOCTEXT("ReditusDefense","ExploreFirst","Start the defense while exploring the map.");return false; }
    if (auto* Other=FindFor(Player)) if (Other!=this) { Status=NSLOCTEXT("ReditusDefense","AlreadyRunning","Another defense encounter is already running.");return false; }
    OriginalCursor=Player->bShowMouseCursor;
    MaximumSquadSize=FMath::Clamp(MaximumSquadSize,1,4);
    if (SetupMode==EReditusDefenseSetupMode::FixedSquads) return StartDefense();
    HoldRoutes();
    Draft=NewObject<UReditusDefenseDraft>(this);
    Draft->Initialize(UReditusPartyRosterView::GetReserveCharacterIDs(Player),Names(Player,TEXT("ActivePartyCharacterIDs")),MaximumSquadSize);
    if (FixedSquads.Num()==3) for (int32 I=0;I<3;++I) Draft->Squads[I].StartTransform=FixedSquads[I].StartTransform;
    State=EReditusDefenseState::Setup;Draft->Validate(Status);
    Screen=CreateWidget<UReditusDefenseWidget>(Player);
    if (Screen)
    {
        Screen->Encounter=this;Screen->AddToViewport(500);
        FInputModeUIOnly Mode;Mode.SetWidgetToFocus(Screen->TakeWidget());Player->SetInputMode(Mode);Player->bShowMouseCursor=true;
    }
    return true;
}
bool AReditusDefenseEncounter::CanStart(FText& Reason) const
{
    if (!Player || (State!=EReditusDefenseState::Unstarted && State!=EReditusDefenseState::Setup)) return false;
    const auto* Squads=&FixedSquads;
    if (SetupMode==EReditusDefenseSetupMode::ReserveDraft)
    {
        if (!Draft || !Draft->Validate(Reason)) return false;
        Squads=&Draft->Squads;
        const auto EligibleNow=UReditusPartyRosterView::GetReserveCharacterIDs(Player);
        for (const auto& Squad:*Squads) for (FName ID:Squad.Units) if (!EligibleNow.Contains(ID))
        { Reason=NSLOCTEXT("ReditusDefense","RosterChanged","The reserve roster changed. Cancel setup and draft again.");return false; }
    }
    if (Squads->Num()!=3) { Reason=NSLOCTEXT("ReditusDefense","ThreeSquads","Exactly three squads are required.");return false; }
    TSet<FName> Used;
    for (const auto& Squad:*Squads)
    {
        if (!Squad.Units.Num() || Squad.Units.Num()>FMath::Max(1,MaximumSquadSize))
        { Reason=NSLOCTEXT("ReditusDefense","SquadSize","Assign at least one unit to each squad, within the maximum size.");return false; }
        for (FName ID:Squad.Units)
        {
            auto* Class=ExploreClass(ID);
            if (Used.Contains(ID) || !Class || !Class->IsChildOf(APawn::StaticClass()))
            { Reason=FText::Format(NSLOCTEXT("ReditusDefense","InvalidUnit","{0} is duplicated or has no valid exploration pawn in DT_PartyMembers."),FText::FromName(ID));return false; }
            Used.Add(ID);
        }
    }
    if (!IsValid(Objective) || Routes.Num()!=3)
    { Reason=NSLOCTEXT("ReditusDefense","NeedObjective","Assign an objective and exactly three routes.");return false; }
    TSet<AActor*> Seen;
    for (const auto& Route:Routes)
    {
        if (!Route.Attackers.Num() || Route.AdvanceSpeed<=0)
        { Reason=NSLOCTEXT("ReditusDefense","NeedAttackers","Assign at least one attacker and a positive advance speed to each route.");return false; }
        for (auto* Point:Route.Waypoints) if (!IsValid(Point))
        { Reason=NSLOCTEXT("ReditusDefense","InvalidWaypoint","Replace missing route waypoints before starting.");return false; }
        for (auto* Enemy:Route.Attackers)
        {
            if (!IsValid(Enemy) || Seen.Contains(Enemy) || Enemy==Objective)
            { Reason=NSLOCTEXT("ReditusDefense","InvalidAttacker","Each route needs valid, unique attackers.");return false; }
            Seen.Add(Enemy);
        }
    }
    Reason=FText::GetEmpty();return true;
}
APawn* AReditusDefenseEncounter::SpawnMember(FName ID,const FTransform& Position)
{
    auto* Pawn=GetWorld()->SpawnActorDeferred<APawn>(ExploreClass(ID),Position,this,nullptr,ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
    if (!Pawn) return nullptr;
    Pawn->AutoPossessPlayer=EAutoReceiveInput::Disabled;Pawn->AutoPossessAI=EAutoPossessAI::Disabled;
    if (auto* IDField=FindFProperty<FNameProperty>(Pawn->GetClass(),TEXT("CharacterID"))) IDField->SetPropertyValue_InContainer(Pawn,ID);
    Pawn->FinishSpawning(Position);
    Pawn->SetActorEnableCollision(false);
    if (auto* Character=Cast<ACharacter>(Pawn)) Character->GetCharacterMovement()->DisableMovement();
    return Pawn;
}
bool AReditusDefenseEncounter::SpawnSquads(FText& Error)
{
    SquadPawns.SetNumZeroed(3);
    for (int32 I=0;I<3;++I)
    {
        const auto& Squad=Assignments[I];
        const FTransform Start=Squad.StartTransform*GetActorTransform();
        for (int32 J=0;J<Squad.Units.Num();++J)
        {
            const FName ID=Squad.Units[J];
            if (SeedGuest(Player,ID)) TemporaryUnitData.Add(ID);
            FTransform Position=Start;Position.AddToTranslation(Start.GetRotation().RotateVector(FVector(-J*85.f,J%2*65.f,0)));
            auto* Pawn=SpawnMember(ID,Position);
            if (!Pawn) { Error=FText::Format(NSLOCTEXT("ReditusDefense","SpawnFailed","Could not spawn {0}. The defense was not started."),FText::FromName(ID));return false; }
            if (J==0) SquadPawns[I]=Pawn;
            else { MemberPawns.Add(Pawn);MemberSquads.Add(I); }
        }
    }
    return true;
}
bool AReditusDefenseEncounter::StartDefense()
{
    if (!CanStart(Status)) { if (Screen) Screen->Refresh();return false; }
    Assignments=SetupMode==EReditusDefenseSetupMode::FixedSquads ? FixedSquads : Draft->Squads;
    OriginalPawn=Player->GetPawn();OriginalTransform=OriginalPawn ? OriginalPawn->GetActorTransform() : FTransform::Identity;
    OriginalPawnHidden=OriginalPawn && OriginalPawn->IsHidden();OriginalPawnCollision=OriginalPawn && OriginalPawn->GetActorEnableCollision();
    // Keep every normal party pawn and its display state; do not rebuild either roster.
    for (TActorIterator<APawn> It(GetWorld());It;++It)
        if (*It==OriginalPawn || It->GetClass()->GetName().Contains(TEXT("Character")))
        {
            if (*It!=OriginalPawn && !Names(Player,TEXT("ActivePartyCharacterIDs")).Contains(
                FindFProperty<FNameProperty>(It->GetClass(),TEXT("CharacterID")) ? FindFProperty<FNameProperty>(It->GetClass(),TEXT("CharacterID"))->GetPropertyValue_InContainer(*It) : NAME_None)) continue;
            OriginalFollowers.Add(*It);FollowerWasHidden.Add(It->IsHidden());FollowerHadCollision.Add(It->GetActorEnableCollision());
        }
    if (!SpawnSquads(Status)) { RestorePlayer();return false; }
    for (const auto& Pawn:OriginalFollowers) if (Pawn.IsValid())
    {
        Pawn->SetActorHiddenInGame(true);Pawn->SetActorEnableCollision(false);
        if (auto* Character=Cast<ACharacter>(Pawn.Get())) Character->GetCharacterMovement()->DisableMovement();
    }
    if (!Attackers.Num()) HoldRoutes();
    if (StageAttackers)
        for (auto& Entry:Attackers) if (auto* Enemy=Entry.Actor.Get()) Enemy->SetActorHiddenInGame(false);
    for (auto& Entry:Attackers) if (auto* Enemy=Entry.Actor.Get())
    {
        Enemy->SetActorEnableCollision(Entry.Collision);
        if (auto* Contact=Enemy->FindComponentByClass<UReditusOverworldEncounterComponent>()) Contact->AutoStartRearEncounter=Entry.RearAutoStart;
    }
    if (StageAttackers && IsValid(Objective) && Objective->ActorHasTag(TEXT("DefenseCasualty")))
        Objective->SetActorHiddenInGame(false);
    State=EReditusDefenseState::Running;SelectedSquad=INDEX_NONE;
    CloseScreen();Player->SetInputMode(FInputModeGameOnly());Player->bShowMouseCursor=OriginalCursor;
    EnableInput(Player);
    if (InputComponent)
    {
        Player->PopInputComponent(InputComponent);InputComponent->Priority=1000;
        InputComponent->BindKey(EKeys::One,IE_Pressed,this,&AReditusDefenseEncounter::SelectFirst);
        InputComponent->BindKey(EKeys::Two,IE_Pressed,this,&AReditusDefenseEncounter::SelectSecond);
        InputComponent->BindKey(EKeys::Three,IE_Pressed,this,&AReditusDefenseEncounter::SelectThird);
        if (StageAttackers)
        {
            InputComponent->BindKey(EKeys::Gamepad_DPad_Left,IE_Pressed,this,&AReditusDefenseEncounter::SelectFirst);
            InputComponent->BindKey(EKeys::Gamepad_DPad_Up,IE_Pressed,this,&AReditusDefenseEncounter::SelectSecond);
            InputComponent->BindKey(EKeys::Gamepad_DPad_Right,IE_Pressed,this,&AReditusDefenseEncounter::SelectThird);
        }
        InputComponent->BindKey(EKeys::Tab,IE_Pressed,this,&AReditusDefenseEncounter::IgnorePartySwitch);
    }
    SwitchSquad(0);UpdateInput();
    Status=NSLOCTEXT("ReditusDefense","Defend","Defend the objective on all three routes.");
    if (StageAttackers && Objective->ActorHasTag(TEXT("DefenseCasualty")))
        Status=NSLOCTEXT("ReditusDefense","Switch","Switch with 1, 2, 3 or D-pad left, up, right.");
    if (ShowSquadControls) { Screen=CreateWidget<UReditusDefenseWidget>(Player);if (Screen) { Screen->Encounter=this;Screen->AddToViewport(100); } }
    OnDefenseStarted.Broadcast();return true;
}
void AReditusDefenseEncounter::AdoptPawn(APawn* Pawn)
{
    if (!IsValid(Player) || !IsValid(Pawn)) return;
    const bool Changed=Player->GetPawn()!=Pawn || ObjectValue(Player,TEXT("exploreCharacter"))!=Pawn;
    for (TFieldIterator<FObjectPropertyBase> It(Player->GetClass());It;++It)
    {
        UObject* Existing=It->GetObjectPropertyValue_InContainer(Player);
        UObject* Replacement=nullptr;
        if (It->GetFName()==TEXT("exploreCharacter") && Pawn->IsA(It->PropertyClass)) Replacement=Pawn;
        else if (auto* OldComponent=Cast<UActorComponent>(Existing))
        {
            if (OldComponent->GetOwner()!=OriginalPawn && !SquadPawns.Contains(Cast<APawn>(OldComponent->GetOwner()))) continue;
            if (auto* Same=ObjectValue(Pawn,It->GetFName())) Replacement=Same;
            if (!Replacement) Replacement=Pawn->GetComponentByClass(OldComponent->GetClass());
        }
        if (Replacement && Replacement->IsA(It->PropertyClass))
        {
            if (!OriginalReferences.Contains(It->GetFName())) OriginalReferences.Add(It->GetFName(),Existing);
            It->SetObjectPropertyValue_InContainer(Player,Replacement);
        }
    }
    if (Player->GetPawn()!=Pawn) Player->Possess(Pawn);
    if (Changed && SquadPawns.Contains(Pawn)) Call(Pawn,TEXT("SetAI")); // Authored false default: player controlled.
    Pawn->SetActorHiddenInGame(false);Pawn->SetActorEnableCollision(true);
    if (SquadPawns.Contains(Pawn)) if (auto* Character=Cast<ACharacter>(Pawn))
        if (Character->GetCharacterMovement()->MovementMode==MOVE_None) Character->GetCharacterMovement()->SetDefaultMovementMode();
}
bool AReditusDefenseEncounter::SwitchSquad(int32 Index)
{
    if (State!=EReditusDefenseState::Running || !Exploring() || BattleAttacker!=INDEX_NONE || !SquadPawns.IsValidIndex(Index) || !IsValid(SquadPawns[Index])) return false;
    if (SquadPawns.IsValidIndex(SelectedSquad) && SquadPawns[SelectedSquad])
    {
        SquadPawns[SelectedSquad]->SetActorEnableCollision(false);
        if (auto* Character=Cast<ACharacter>(SquadPawns[SelectedSquad])) Character->GetCharacterMovement()->DisableMovement();
    }
    SelectedSquad=Index;LeaderTransform=SquadPawns[Index]->GetActorTransform();
    AdoptPawn(SquadPawns[Index]);OnSquadChanged.Broadcast(Index);return true;
}
void AReditusDefenseEncounter::UpdateInput()
{
    if (!Player || !InputComponent) return;
    const bool Need=State==EReditusDefenseState::Running && Exploring() && BattleAttacker==INDEX_NONE;
    if (Need && !InputPushed) Player->PushInputComponent(InputComponent);
    else if (!Need && InputPushed) Player->PopInputComponent(InputComponent);
    InputPushed=Need;
}
void AReditusDefenseEncounter::ParkReturn()
{
    auto* Returned=IsValid(Player) ? Player->GetPawn() : nullptr;
    if (!IsValid(Returned) || SquadPawns.Contains(Returned)) return;
    if (!StageAttackers || !IsValid(OriginalPawn)) OriginalPawn=Returned;
    // Keep the game-created return pawn and retire its earlier hidden copy.
    // Only dynamic copies of the same party member can be replaced here.
    if (AwaitingPartyReturn && Returned!=OriginalPawn && OriginalPawn->IsHidden() &&
        !OriginalPawn->GetController() && !OriginalPawn->HasAnyFlags(RF_WasLoaded) &&
        Returned->GetClass()==OriginalPawn->GetClass() && ObjectValue(Player,TEXT("exploreCharacter"))==Returned)
    {
        OriginalPawn->Destroy();
        StopRetiredIcons(GetWorld());
        OriginalPawn=Returned;
    }
    AwaitingPartyReturn=false;
    Returned->SetActorHiddenInGame(true);Returned->SetActorEnableCollision(false);
    if (auto* Character=Cast<ACharacter>(Returned)) Character->GetCharacterMovement()->DisableMovement();
}
void AReditusDefenseEncounter::Tick(float Delta)
{
    Super::Tick(Delta);UpdateInput();
    // The field station is also usable before the opening scene is authored.
    // Leave reserve drafts, auto-start encounters and cinematics alone.
    if (StageAttackers && !AutoStart && State==EReditusDefenseState::Unstarted &&
        SetupMode==EReditusDefenseSetupMode::FixedSquads && IsValid(Objective) && Objective->ActorHasTag(TEXT("DefenseCasualty")))
    {
        Player=GetWorld()->GetFirstPlayerController();
        auto* Pawn=Player ? Player->GetPawn() : nullptr;
        if (!IsValid(Pawn) || !Exploring() || ReadDefenseFlag(Player,TEXT("isInputBlocked")) ||
            Player->IsMoveInputIgnored() || Player->GetViewTarget()!=Pawn ||
            FVector::DistSquared(Pawn->GetActorLocation(),Objective->GetActorLocation())>FMath::Square(400.f))
        {
            if (Screen) CloseScreen();
            return;
        }
        if (!IsValid(Screen))
        {
            Screen=CreateWidget<UReditusDefenseWidget>(Player);
            if (Screen) Screen->Encounter=this;
        }
        if (Screen && !Screen->IsInViewport()) Screen->AddToViewport(100);
        if (Player->WasInputKeyJustPressed(EKeys::E) || Player->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
            RequestStart(Player);
        return;
    }
    if (RestorePending && Exploring()) { RestorePlayer();return; }
    if (State!=EReditusDefenseState::Running) return;
    if (!IsValid(Objective)) { FailDefense(INDEX_NONE,nullptr);return; }
    // RefreshRearAmbush is also called by the wide back-attack probe. Only
    // the actual StartBattle latch is evidence of combat. Check it before
    // pausing because the Blueprint may already have changed game state.
    if (BattleAttacker==INDEX_NONE)
        for (const auto& Entry:Attackers)
            if (!Entry.Defeated && ReadDefenseFlag(Entry.Actor.Get(),TEXT("isStartingBattle")) && BeginAttackerBattle(Entry.Actor.Get())) break;
    const bool OnMap=Exploring() && BattleAttacker==INDEX_NONE;
    if (OnMap && StageAttackers && IsValid(Screen) && !Screen->IsInViewport()) Screen->AddToViewport(100);
    // The existing battle return can recreate the normal party pawn. Park that
    // replacement while local squads remain active, then restore it on cleanup.
    if (OnMap) ParkReturn();
    // The exploration Blueprint destroys the active pawn upon entering combat.
    // Recreate only that squad's leader at contact, keeping its runtime stats.
    if (OnMap && SquadPawns.IsValidIndex(SelectedSquad))
    {
        auto*& Leader=SquadPawns[SelectedSquad];
        if (!IsValid(Leader))
        {
            if (!IsValid(Player->GetPawn())) return;
            Leader=SpawnMember(Assignments[SelectedSquad].Units[0],LeaderTransform);
            if (!Leader) { FailDefense(SelectedSquad,nullptr);return; }
        }
        LeaderTransform=Leader->GetActorTransform();
    }
    for (auto* Pawn:SquadPawns) if (IsValid(Pawn))
    {
        Pawn->SetActorHiddenInGame(!OnMap);
        if (!OnMap) { Pawn->SetActorEnableCollision(false);if (auto* Character=Cast<ACharacter>(Pawn)) Character->GetCharacterMovement()->DisableMovement(); }
    }
    if (OnMap && SquadPawns.IsValidIndex(SelectedSquad)) AdoptPawn(SquadPawns[SelectedSquad]);
    for (int32 I=0;I<MemberPawns.Num();++I)
    {
        auto* Member=MemberPawns[I];auto* Leader=SquadPawns.IsValidIndex(MemberSquads[I]) ? SquadPawns[MemberSquads[I]] : nullptr;
        if (!IsValid(Member) || !IsValid(Leader)) continue;
        Member->SetActorHiddenInGame(!OnMap);
        const FVector Offset=FVector(-80.f*(1+I%3),I%2 ? 55.f : -55.f,0);
        Member->SetActorLocation(FMath::VInterpTo(Member->GetActorLocation(),Leader->GetActorLocation()+Offset,Delta,6.f));
    }
    for (int32 I=0;I<Attackers.Num();++I)
    {
        if (PauseRoutesDuringBattle && (!OnMap || BattleAttacker!=INDEX_NONE)) break;
        auto& Entry=Attackers[I];if (Entry.Defeated || I==BattleAttacker) continue;
        auto* Enemy=Entry.Actor.Get();
        if (!Enemy) { Entry.Defeated=true;continue; }
        // Staged attackers travel by waypoint without an AI controller.
        // Let only the controlled squad engage, through EnemyNPC's own event.
        if (StageAttackers && OnMap && BattleAttacker==INDEX_NONE && Player && !ReadDefenseFlag(Player,TEXT("isInputBlocked")))
        {
            auto* Leader=Player->GetPawn();
            if (IsValid(Leader) && SquadPawns.Contains(Leader) &&
                FVector::DistSquared2D(Leader->GetActorLocation(),Enemy->GetActorLocation())<=FMath::Square(110.f) &&
                FMath::Abs(Leader->GetActorLocation().Z-Enemy->GetActorLocation().Z)<120.f)
            {
                Call(Enemy,TEXT("StartBattle"));
                if (ReadDefenseFlag(Enemy,TEXT("isStartingBattle")) && BeginAttackerBattle(Enemy)) continue;
            }
        }
        if (FVector::DistSquared2D(Enemy->GetActorLocation(),Objective->GetActorLocation())<=FMath::Square(ObjectiveReachRadius))
        { FailDefense(Entry.Route,Enemy);break; }
        const auto& Route=Routes[Entry.Route];
        float Travel=FMath::Max(0.f,Delta)*Route.AdvanceSpeed;
        while (Travel>0 && State==EReditusDefenseState::Running)
        {
            const bool Final=Entry.NextWaypoint>=Route.Waypoints.Num();
            const auto* Point=Final ? Objective : Route.Waypoints[Entry.NextWaypoint];
            if (!IsValid(Point)) { FailDefense(Entry.Route,Enemy);break; }
            FVector Target=Point->GetActorLocation();Target.Z=Enemy->GetActorLocation().Z;
            const FVector Offset=Target-Enemy->GetActorLocation();const float Distance=Offset.Size2D();
            const float Radius=Final ? ObjectiveReachRadius : WaypointReachRadius;
            if (Distance<=Radius)
            {
                if (Final) { FailDefense(Entry.Route,Enemy);break; }
                ++Entry.NextWaypoint;continue;
            }
            const float Step=FMath::Min(Travel,Distance-Radius+0.01f);
            const FVector Direction=Offset.GetSafeNormal2D();
            const FVector From=Enemy->GetActorLocation(),To=From+Direction*Step;
            FVector Goal=Objective->GetActorLocation();Goal.Z=From.Z;
            if (FVector::DistSquared(FMath::ClosestPointOnSegment(Goal,From,To),Goal)<=FMath::Square(ObjectiveReachRadius))
            { Enemy->SetActorLocation(FMath::ClosestPointOnSegment(Goal,From,To),false);FailDefense(Entry.Route,Enemy);break; }
            Enemy->SetActorLocation(To,false);
            if (auto* Pawn=Cast<APawn>(Enemy)) if (Pawn->GetMovementComponent()) Pawn->GetMovementComponent()->Velocity=Direction*Route.AdvanceSpeed;
            Travel-=Step;
            if (Step<=0) break;
        }
    }
    FinishIfClear();
}
bool AReditusDefenseEncounter::BeginAttackerBattle(AActor* Attacker)
{
    if (State!=EReditusDefenseState::Running || BattleAttacker!=INDEX_NONE) return false;
    const int32 Index=Attackers.IndexOfByPredicate([Attacker](const FAttacker& A) { return A.Actor.Get()==Attacker && !A.Defeated; });
    if (Index==INDEX_NONE) return false;
    auto* Battle=Cast<AActor>(ObjectValue(Attacker,TEXT("battle")));
    auto* Event=Battle ? FindFProperty<FMulticastDelegateProperty>(Battle->GetClass(),TEXT("OnBattleOver")) : nullptr;
    if (!Event) return false;
    BattleActor=Battle;BattleAttacker=Index;
    FScriptDelegate Delegate;Delegate.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusDefenseEncounter,BattleEnded));
    Event->AddDelegate(Delegate,Battle);
    return true;
}
void AReditusDefenseEncounter::BattleEnded(uint8 Result)
{
    const int32 Index=BattleAttacker;BattleAttacker=INDEX_NONE;
    AwaitingPartyReturn=StageAttackers;
    if (BattleActor)
    {
        if (auto* Event=FindFProperty<FMulticastDelegateProperty>(BattleActor->GetClass(),TEXT("OnBattleOver")))
        { FScriptDelegate Delegate;Delegate.BindUFunction(this,GET_FUNCTION_NAME_CHECKED(AReditusDefenseEncounter,BattleEnded));Event->RemoveDelegate(Delegate,BattleActor); }
    }
    BattleActor=nullptr;
    if (State!=EReditusDefenseState::Running || !Attackers.IsValidIndex(Index)) return;
    // Authored E_BattleResult: NewEnumerator0 = Victory. Other outcomes lose this defense.
    auto* Enum=LoadObject<UEnum>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/E_BattleResult.E_BattleResult"));
    if (Enum && Result==Enum->GetValueByNameString(TEXT("NewEnumerator0")))
    { Attackers[Index].Defeated=true;FinishIfClear(); }
    else FailDefense(Attackers[Index].Route,Attackers[Index].Actor.Get());
}
void AReditusDefenseEncounter::MarkAttackerDefeated(AActor* Enemy)
{
    if (State!=EReditusDefenseState::Running || !Enemy) return;
    for (auto& Entry:Attackers) if (Entry.Actor.Get()==Enemy) { Entry.Defeated=true;Enemy->SetActorHiddenInGame(true);Enemy->SetActorEnableCollision(false); }
    FinishIfClear();
}
void AReditusDefenseEncounter::FinishIfClear()
{
    if (State!=EReditusDefenseState::Running || !Attackers.Num() || BattleAttacker!=INDEX_NONE) return;
    for (const auto& Enemy:Attackers) if (!Enemy.Defeated) return;
    State=EReditusDefenseState::Succeeded;Status=NSLOCTEXT("ReditusDefense","Success","All three routes defended.");
    StopRoutes();RestorePending=true;OnDefenseSucceeded.Broadcast();
}
void AReditusDefenseEncounter::FailDefense(int32 RouteIndex,AActor* Enemy)
{
    if (State!=EReditusDefenseState::Running) return;
    State=EReditusDefenseState::Failed;
    Status=FText::Format(NSLOCTEXT("ReditusDefense","Failed","Defense failed: an attacker broke through route {0}, or its squad was defeated."),FText::AsNumber(RouteIndex+1));
    StopRoutes();RestorePending=true;OnDefenseFailed.Broadcast(RouteIndex,Enemy);
    if (BattleAttacker!=INDEX_NONE && BattleActor) Call(BattleActor,TEXT("Flee"));
}
void AReditusDefenseEncounter::StopRoutes()
{
    if (StageAttackers && IsValid(Objective) && Objective->ActorHasTag(TEXT("DefenseCasualty")))
        Objective->SetActorHiddenInGame(true);
    for (auto& Enemy:Attackers) if (auto* Pawn=Cast<APawn>(Enemy.Actor.Get()))
    {
        if (StageAttackers) Pawn->SetActorHiddenInGame(true);
        if (auto* Move=Pawn->GetMovementComponent()) Move->StopMovementImmediately();
        Pawn->SetActorEnableCollision(false);
        if (auto* Contact=Pawn->FindComponentByClass<UReditusOverworldEncounterComponent>()) Contact->AutoStartRearEncounter=false;
        // Defeated/failed defense attackers stay stopped; normal ambient NPCs were never changed.
    }
}
void AReditusDefenseEncounter::HoldRoutes()
{
    if (Attackers.Num()) return;
    for (int32 I=0;I<Routes.Num();++I) for (auto* Enemy:Routes[I].Attackers)
    {
        if (!IsValid(Enemy) || Attackers.ContainsByPredicate([Enemy](const FAttacker& A) { return A.Actor.Get()==Enemy; })) continue;
        FAttacker Entry;Entry.Actor=Enemy;Entry.Route=I;Entry.Collision=Enemy->GetActorEnableCollision();
        if (auto* Character=Cast<ACharacter>(Enemy))
        {
            auto* Move=Character->GetCharacterMovement();Entry.HadMovement=true;Entry.MovementMode=Move->MovementMode;Entry.CustomMovementMode=Move->CustomMovementMode;
            Move->DisableMovement();
        }
        if (auto* Contact=Enemy->FindComponentByClass<UReditusOverworldEncounterComponent>())
        { Entry.HadRear=true;Entry.RearAutoStart=Contact->AutoStartRearEncounter;Contact->AutoStartRearEncounter=false; }
        Enemy->SetActorEnableCollision(false);
        if (auto* Pawn=Cast<APawn>(Enemy)) if (auto* AI=Cast<AAIController>(Pawn->GetController()))
        { AI->StopMovement();if (auto* Brain=AI->GetBrainComponent()) { Entry.BrainWasRunning=Brain->IsRunning();Brain->StopLogic(TEXT("Defense setup holds routes until launch")); } }
        Attackers.Add(Entry);
    }
}
void AReditusDefenseEncounter::ReleaseHeldRoutes()
{
    for (const auto& Entry:Attackers) if (auto* Enemy=Entry.Actor.Get())
    {
        Enemy->SetActorEnableCollision(Entry.Collision);
        if (Entry.HadMovement) if (auto* Character=Cast<ACharacter>(Enemy)) Character->GetCharacterMovement()->SetMovementMode(EMovementMode(Entry.MovementMode),Entry.CustomMovementMode);
        if (Entry.HadRear) if (auto* Contact=Enemy->FindComponentByClass<UReditusOverworldEncounterComponent>()) Contact->AutoStartRearEncounter=Entry.RearAutoStart;
        if (Entry.BrainWasRunning) if (auto* Pawn=Cast<APawn>(Enemy)) if (auto* AI=Cast<AAIController>(Pawn->GetController())) if (auto* Brain=AI->GetBrainComponent()) Brain->RestartLogic();
    }
    Attackers.Empty();
}
void AReditusDefenseEncounter::CloseScreen()
{ if (Screen) { Screen->RemoveFromParent();Screen=nullptr; } }
void AReditusDefenseEncounter::CancelSetup()
{
    if (State!=EReditusDefenseState::Setup) return;
    CloseScreen();Draft=nullptr;State=EReditusDefenseState::Unstarted;Status=FText::GetEmpty();
    ReleaseHeldRoutes();
    if (Player) { Player->SetInputMode(FInputModeGameOnly());Player->bShowMouseCursor=OriginalCursor; }
}
void AReditusDefenseEncounter::RestorePlayer()
{
    RestorePending=false;
    if (Player && InputComponent) Player->PopInputComponent(InputComponent);InputPushed=false;
    if (IsValid(Player))
    {
        if (AwaitingPartyReturn && GetWorld() && !GetWorld()->bIsTearingDown) ParkReturn();
        for (const auto& Pair:OriginalReferences) if (Pair.Value.IsValid()) if (auto* P=FindFProperty<FObjectPropertyBase>(Player->GetClass(),Pair.Key))
            P->SetObjectPropertyValue_InContainer(Player,Pair.Value.Get());
        if (!IsValid(OriginalPawn))
        {
            if (SquadPawns.Contains(Player->GetPawn()))
            {
                Player->UnPossess();
                if (GetWorld() && !GetWorld()->bIsTearingDown) Call(Player,TEXT("SetExploreCharacter"));
            }
            if (IsValid(Player->GetPawn()) && !SquadPawns.Contains(Player->GetPawn())) OriginalPawn=Player->GetPawn();
        }
        if (IsValid(OriginalPawn))
        {
            OriginalPawn->SetActorTransform(OriginalTransform);OriginalPawn->SetActorHiddenInGame(OriginalPawnHidden);OriginalPawn->SetActorEnableCollision(OriginalPawnCollision);
            Player->Possess(OriginalPawn);
            AdoptPawn(OriginalPawn);
            if (auto* Character=Cast<ACharacter>(OriginalPawn)) Character->GetCharacterMovement()->SetDefaultMovementMode();
        }
        for (int32 I=0;I<OriginalFollowers.Num();++I) if (OriginalFollowers[I].IsValid())
        {
            OriginalFollowers[I]->SetActorHiddenInGame(FollowerWasHidden[I]);OriginalFollowers[I]->SetActorEnableCollision(FollowerHadCollision[I]);
            if (auto* Character=Cast<ACharacter>(OriginalFollowers[I].Get())) Character->GetCharacterMovement()->SetDefaultMovementMode();
        }
        auto* P=FindFProperty<FMapProperty>(Player->GetClass(),TEXT("PlayerUnitDataID"));auto* Key=P ? CastField<FNameProperty>(P->KeyProp) : nullptr;
        if (Key)
        {
            FScriptMapHelper Data(P,P->ContainerPtrToValuePtr<void>(Player));
            for (FName ID:TemporaryUnitData) { const int32 I=DataIndex(Data,Key,ID);if (I!=INDEX_NONE) Data.RemoveAt(I); }
        }
        Player->bShowMouseCursor=OriginalCursor;Player->SetInputMode(FInputModeGameOnly());
    }
    for (auto* Pawn:MemberPawns) if (IsValid(Pawn)) Pawn->Destroy();
    for (auto* Pawn:SquadPawns) if (IsValid(Pawn)) Pawn->Destroy();
    if (StageAttackers) StopRetiredIcons(GetWorld());
    SquadPawns.Empty();MemberPawns.Empty();MemberSquads.Empty();TemporaryUnitData.Empty();OriginalReferences.Empty();
    OriginalFollowers.Empty();FollowerWasHidden.Empty();FollowerHadCollision.Empty();
    if (Screen && (State==EReditusDefenseState::Succeeded || State==EReditusDefenseState::Failed))
    {
        Screen->Refresh();FTimerHandle NoticeTimer;
        GetWorldTimerManager().SetTimer(NoticeTimer,FTimerDelegate::CreateWeakLambda(this,[this] { CloseScreen(); }),6.f,false);
    }
    else CloseScreen();
}
void AReditusDefenseEncounter::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearAllTimersForObject(this);
    if (State==EReditusDefenseState::Setup) CancelSetup();
    if (SquadPawns.Num() || RestorePending) RestorePlayer();
    CloseScreen();
    Super::EndPlay(Reason);
}
TArray<FName> AReditusDefenseEncounter::GetSquadUnits(int32 Index) const
{
    const auto& Squads=State==EReditusDefenseState::Setup && Draft ? Draft->Squads : Assignments;
    return Squads.IsValidIndex(Index) ? Squads[Index].Units : TArray<FName>();
}
int32 AReditusDefenseEncounter::GetRemainingAttackers(int32 Route) const
{ int32 Count=0;for (const auto& Enemy:Attackers) if (Enemy.Route==Route && !Enemy.Defeated) ++Count;return Count; }
TArray<FName> UReditusDefenseLibrary::GetBattlePartyIDs(UObject* Controller)
{
    if (auto* Defense=AReditusDefenseEncounter::FindFor(Controller))
        if (Controller==Defense->GetDefensePlayer()) return Defense->GetSquadUnits(Defense->SelectedSquad);
    return Names(Controller,TEXT("ActivePartyCharacterIDs"));
}
bool UReditusDefenseLibrary::HasEncounterRoster(UObject* Context)
{ return AReditusDefenseEncounter::FindFor(Context)!=nullptr; }
