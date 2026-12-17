#include "ReditusPartyRosterView.h"
#include "ReditusTechMasteryLibrary.h"
#include "ReditusPartyCardSizing.h"
#include "../Overworld/ReditusDefenseEncounter.h"

#include "Blueprint/UserWidget.h"
#include "Containers/Ticker.h"
#include "Engine/DataTable.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#if __has_include("../ATB/ReditusATBComponent.h")
#include "../ATB/ReditusATBComponent.h"
#define REDITUS_PARTY_RESERVE_HAS_ATB 1
#else
#define REDITUS_PARTY_RESERVE_HAS_ATB 0
#endif

namespace ReditusPartyRosterViewPrivate
{
    const TCHAR* PartyMembersPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers");
    const TCHAR* RobotCoresPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_RobotCores.DT_RobotCores");
    const TCHAR* ItemsPath = TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_ItemRegistry.DT_ItemRegistry");

    template<typename FieldType>
    const FieldType* FindRowField(const UStruct* Struct, const TCHAR* Stem)
    {
        if (!Struct) return nullptr;
        if (const auto* Exact = ::FindFProperty<FieldType>(Struct, FName(Stem))) return Exact;
        const FString Prefix = FString(Stem) + TEXT("_");
        for (TFieldIterator<FProperty> It(Struct); It; ++It)
            if (It->GetName().StartsWith(Prefix))
                return CastField<FieldType>(*It);
        return nullptr;
    }

    UObject* ObjectValue(const UObject* Object, FName Field)
    {
        const auto* Property = IsValid(Object) ? ::FindFProperty<FObjectPropertyBase>(Object->GetClass(), Field) : nullptr;
        return Property ? Property->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }

    TArray<FName> Names(UObject* Object, FName Field)
    {
        TArray<FName> Out;
        const auto* Property = IsValid(Object) ? ::FindFProperty<FArrayProperty>(Object->GetClass(), Field) : nullptr;
        const auto* Inner = Property ? CastField<FNameProperty>(Property->Inner) : nullptr;
        if (!Inner) return Out;
        FScriptArrayHelper Array(Property, Property->ContainerPtrToValuePtr<void>(Object));
        for (int32 Index = 0; Index < Array.Num(); ++Index)
        {
            const FName ID = Inner->GetPropertyValue(Array.GetRawPtr(Index));
            if (!ID.IsNone()) Out.AddUnique(ID);
        }
        return Out;
    }

    int32 IntValue(const UObject* Object, FName Field, int32 Default)
    {
        const auto* Property = IsValid(Object) ? ::FindFProperty<FIntProperty>(Object->GetClass(), Field) : nullptr;
        return Property ? Property->GetPropertyValue_InContainer(Object) : Default;
    }

    TArray<FName> Active(UObject* Object) { return Names(Object, TEXT("ActivePartyCharacterIDs")); }
    TArray<FName> Unlocked(UObject* Object) { return Names(Object, TEXT("UnlockedPartyCharacterIDs")); }
    TArray<FName> StoryQueue(UObject* Object) { return Names(Object, TEXT("PendingStoryCharacterIDs")); }

#if REDITUS_PARTY_RESERVE_HAS_ATB
    UReditusATBComponent* BattleReserveClock(AActor* BattleController)
    {
        auto* Clock = IsValid(BattleController) ? BattleController->FindComponentByClass<UReditusATBComponent>() : nullptr;
        return Clock && Clock->IsATBRunning() ? Clock : nullptr;
    }
#endif

    UDataTable* Table(const TCHAR* Path)
    {
        static TMap<FName, TWeakObjectPtr<UDataTable>> Tables;
        auto& Cached = Tables.FindOrAdd(FName(Path));
        if (auto* Found = Cached.Get()) return Found;
        auto* Found = LoadObject<UDataTable>(nullptr, Path);
        Cached = Found;
        return Found;
    }

    const uint8* Row(const UDataTable* Data, FName ID)
    {
        return Data && !ID.IsNone() ? Data->GetRowMap().FindRef(ID) : nullptr;
    }

    const uint8* MapValue(UObject* Object, const FMapProperty* Map, FName ID)
    {
        const auto* Key = Map ? CastField<FNameProperty>(Map->KeyProp) : nullptr;
        if (!Key || ID.IsNone()) return nullptr;
        FScriptMapHelper Entries(Map, Map->ContainerPtrToValuePtr<void>(Object));
        for (int32 Index = 0; Index < Entries.GetMaxIndex(); ++Index)
            if (Entries.IsValidIndex(Index) && Key->GetPropertyValue(Entries.GetKeyPtr(Index)) == ID)
                return Entries.GetValuePtr(Index);
        return nullptr;
    }

    const FMapProperty* MapProperty(const UObject* Object, const TCHAR* Name)
    {
        return IsValid(Object) ? ::FindFProperty<FMapProperty>(Object->GetClass(), FName(Name)) : nullptr;
    }

    bool IsRobot(const UDataTable* Data, const uint8* Member)
    {
        if (!Member) return false;
        const auto* Field = FindRowField<FProperty>(Data->GetRowStruct(), TEXT("UnitClass"));
        if (const auto* Enum = CastField<FEnumProperty>(Field))
        {
            const auto* Storage = Enum->GetUnderlyingProperty();
            const int64 Value = Storage->GetSignedIntPropertyValue(Enum->ContainerPtrToValuePtr<void>(Member));
            return Enum->GetEnum()->GetNameStringByValue(Value) == TEXT("NewEnumerator6");
        }
        if (const auto* Byte = CastField<FByteProperty>(Field))
            return Byte->Enum && Byte->Enum->GetNameStringByValue(Byte->GetPropertyValue_InContainer(Member)) == TEXT("NewEnumerator6");
        return false;
    }

    int32 CoreCount(UObject* Controller, FName Item)
    {
        const auto* Inventory = MapProperty(Controller, TEXT("usableItems"));
        const auto* Amount = Inventory ? CastField<FIntProperty>(Inventory->ValueProp) : nullptr;
        const auto* Value = MapValue(Controller, Inventory, Item);
        return Amount && Value ? Amount->GetPropertyValue(Value) : 0;
    }

    const FBoolProperty* HasGivenCoreField(const FMapProperty* Data)
    {
        const auto* Value = Data ? CastField<FStructProperty>(Data->ValueProp) : nullptr;
        return Value ? FindRowField<FBoolProperty>(Value->Struct, TEXT("HasGivenCore")) : nullptr;
    }

    bool CanDestroyRobot(UObject* Controller, FName ID, const TArray<FName>& ActiveIDs, const TArray<FName>& UnlockedIDs)
    {
        const auto* Members = Table(PartyMembersPath);
        return UnlockedIDs.Contains(ID) && (!ActiveIDs.Contains(ID) || ActiveIDs.Num() > 1)
            && IsRobot(Members, Row(Members, ID)) && MapValue(Controller, MapProperty(Controller, TEXT("PlayerUnitDataID")), ID);
    }

    FText DisplayName(const UDataTable* Data, FName ID)
    {
        if (const auto* Value = Row(Data, ID))
        {
            if (const auto* Field = FindRowField<FTextProperty>(Data->GetRowStruct(), TEXT("DisplayName")))
            {
                const FText Name = Field->GetPropertyValue_InContainer(Value);
                if (!Name.IsEmpty()) return Name;
            }
        }
        return FText::FromString(FName::NameToDisplayString(ID.ToString(), false));
    }

    void Notice(UObject* Controller, const FText& Title, const FText& Content)
    {
        const auto* World = IsValid(Controller) ? Controller->GetWorld() : nullptr;
        auto* Viewport = World ? World->GetGameViewport() : nullptr;
        if (!Viewport) return;
        const TSharedRef<SWidget> Overlay =
            SNew(SOverlay)
            + SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(30.f, 58.f))
            [
                SNew(SBorder)
                .BorderBackgroundColor(FLinearColor(0.10f, 0.075f, 0.047f, 0.94f))
                .Padding(FMargin(18.f, 11.f))
                [
                    SNew(SVerticalBox)
                    + SVerticalBox::Slot().AutoHeight()
                    [
                        SNew(STextBlock).Text(Title).ColorAndOpacity(FLinearColor(1.f, 0.82f, 0.48f))
                    ]
                    + SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f, 0.f, 0.f)
                    [
                        SNew(STextBlock).Text(Content).WrapTextAt(350.f)
                    ]
                ]
            ];
        Overlay->SetVisibility(EVisibility::HitTestInvisible);
        Viewport->AddViewportWidgetContent(Overlay, 110);
        const TWeakObjectPtr<UGameViewportClient> WeakViewport(Viewport);
        FTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([WeakViewport, Overlay](float)
        {
            if (auto* GameViewport = WeakViewport.Get()) GameViewport->RemoveViewportWidgetContent(Overlay);
            return false;
        }), 4.5f);
    }
}

int32 UReditusPartyRosterView::GetReserveCapacity(UObject* Controller)
{
    using namespace ReditusPartyRosterViewPrivate;
    const int32 Saved = IntValue(Controller, TEXT("ReserveCapacityOverride"), -1);
    return Saved >= 0 ? Saved : FMath::Max(0, IntValue(Controller, TEXT("StartingReserveCapacity"), 4));
}

TArray<FName> UReditusPartyRosterView::GetReserveCharacterIDs(UObject* Controller)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto ActiveIDs = Active(Controller);
    auto ReserveIDs = Unlocked(Controller);
    ReserveIDs.RemoveAll([&ActiveIDs](FName ID) { return ActiveIDs.Contains(ID); });
    return ReserveIDs;
}

bool UReditusPartyRosterView::CanAddActiveCharacter(UObject* Controller, FName CharacterID)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto ActiveIDs = Active(Controller);
    return ActiveIDs.Num() < ReditusPartyCardSizing::ActiveSlots && !ActiveIDs.Contains(CharacterID) &&
        Row(Table(PartyMembersPath), CharacterID);
}

bool UReditusPartyRosterView::CanRecruitRobot(UObject* Controller)
{
    using namespace ReditusPartyRosterViewPrivate;
    if (!IsValid(Controller)) return false;
    const auto Reserves = GetReserveCharacterIDs(Controller);
    const int32 Capacity = GetReserveCapacity(Controller);
    if (Reserves.Num() < Capacity) return true;
    if (Reserves.Num() != Capacity || !Capacity || Active(Controller).Num() >= ReditusPartyCardSizing::ActiveSlots)
        return false;
    const auto* Units = MapProperty(Controller, TEXT("PlayerUnitDataID"));
    return Reserves.ContainsByPredicate([&](FName ID) {
        return MapValue(Controller, Units, ID) && CanAddActiveCharacter(Controller, ID);
    });
}

FName UReditusPartyRosterView::PendingRobot(UObject* Controller, TArray<FName>& Candidates)
{
    using namespace ReditusPartyRosterViewPrivate;
    Candidates.Reset();
    if (!IsValid(Controller) || Active(Controller).Num() >= ReditusPartyCardSizing::ActiveSlots) return NAME_None;
    // UnlockCharacterID appends a new ID only on success. The newest robot
    // waits for a reserve place until the player picks an existing ally.
    // Derive this from saved IDs so reloading between scenes keeps the choice.
    auto IDs = GetReserveCharacterIDs(Controller);
    if (IDs.Num() != GetReserveCapacity(Controller) + 1 || IDs.Num() < 2) return NAME_None;
    const FName Recruit = IDs.Pop();
    const auto* Members = Table(PartyMembersPath);
    const auto* Units = MapProperty(Controller, TEXT("PlayerUnitDataID"));
    if (!IsRobot(Members, Row(Members, Recruit)) || !MapValue(Controller, Units, Recruit)) return NAME_None;
    for (FName ID : IDs)
        if (Row(Members, ID) && MapValue(Controller, Units, ID)) Candidates.Add(ID);
    return Candidates.Num() ? Recruit : NAME_None;
}

bool UReditusPartyRosterView::PromoteForRobot(UObject* Controller, FName Recruit, FName Selected)
{
    using namespace ReditusPartyRosterViewPrivate;
    TArray<FName> Choices;
    if (Recruit.IsNone() || PendingRobot(Controller, Choices) != Recruit || !Choices.Contains(Selected)) return false;
    auto* Add = Controller->FindFunction(TEXT("AddCharacterIDToActiveParty"));
    auto* ID = Add ? FindFProperty<FNameProperty>(Add, TEXT("CharacterID")) : nullptr;
    if (!ID) return false;
    FStructOnScope Args(Add);
    ID->SetPropertyValue_InContainer(Args.GetStructMemory(), Selected);
    Controller->ProcessEvent(Add, Args.GetStructMemory());
    return Active(Controller).Contains(Selected) && GetReserveCharacterIDs(Controller).Contains(Recruit);
}

bool UReditusPartyRosterView::CanEnterBattleFromReserve(AActor* BattleController, FName CharacterID)
{
    if (UReditusDefenseLibrary::HasEncounterRoster(BattleController)) return false;
    using namespace ReditusPartyRosterViewPrivate;
    auto* Player = ObjectValue(BattleController, TEXT("jRPGPlayerController"));
    auto* Outgoing = Cast<AActor>(ObjectValue(BattleController, TEXT("Unit To Destroy")));
    if (!IsValid(Outgoing) || !GetReserveCharacterIDs(Player).Contains(CharacterID)
        || !MapValue(Player, MapProperty(Player, TEXT("PlayerUnitDataID")), CharacterID))
        return false;
    const auto* OutgoingID = ::FindFProperty<FNameProperty>(Outgoing->GetClass(), TEXT("CharacterID"));
    const auto* BattleOver = ::FindFProperty<FBoolProperty>(BattleController->GetClass(), TEXT("isBattleOver"));
    if (!OutgoingID || !Active(Player).Contains(OutgoingID->GetPropertyValue_InContainer(Outgoing)) ||
        (BattleOver && BattleOver->GetPropertyValue_InContainer(BattleController))) return false;
#if REDITUS_PARTY_RESERVE_HAS_ATB
    if (const auto* Clock = BattleReserveClock(BattleController)) return Clock->CanIssueCommands(Outgoing);
#endif
    return true;
}

bool UReditusPartyRosterView::ShouldResumeLegacyReserveTurn(AActor* BattleController)
{
#if REDITUS_PARTY_RESERVE_HAS_ATB
    if (ReditusPartyRosterViewPrivate::BattleReserveClock(BattleController)) return false;
#endif
    return IsValid(ReditusPartyRosterViewPrivate::ObjectValue(BattleController, TEXT("Unit To Destroy")));
}

bool UReditusPartyRosterView::FinishBattleReserveTurn(AActor* BattleController, AActor* Outgoing, AActor* Incoming)
{
#if REDITUS_PARTY_RESERVE_HAS_ATB
    if (auto* Clock = ReditusPartyRosterViewPrivate::BattleReserveClock(BattleController))
    {
        Clock->RegisterUnit(Incoming);
        Clock->UnregisterUnit(Outgoing);
        return true;
    }
#else
    (void)BattleController;
    (void)Outgoing;
    (void)Incoming;
#endif
    return false;
}

void UReditusPartyRosterView::InspectPartyJoin(UObject* Controller, FName CharacterID, bool& bCanJoin,
    bool& bWaitForReserve, bool& bRobotRosterFull, bool& bUseActiveSlot, int32& ExtraCapacityRequired)
{
    using namespace ReditusPartyRosterViewPrivate;
    bCanJoin = bWaitForReserve = bRobotRosterFull = bUseActiveSlot = false;
    ExtraCapacityRequired = 0;
    if (!IsValid(Controller) || CharacterID.IsNone()) return;
    const auto* Members = Table(PartyMembersPath);
    const auto* Member = Row(Members, CharacterID);
    if (!Member) return;

    const auto ActiveIDs = Active(Controller);
    const auto UnlockedIDs = Unlocked(Controller);
    if (ActiveIDs.Contains(CharacterID) || UnlockedIDs.Contains(CharacterID))
    {
        bCanJoin = true;
        return;
    }
    const auto Reserves = GetReserveCharacterIDs(Controller);
    if (Reserves.Num() < GetReserveCapacity(Controller))
    {
        bCanJoin = true;
        return;
    }
    if (IsRobot(Members, Member))
    {
        bCanJoin = CanRecruitRobot(Controller);
        bRobotRosterFull = !bCanJoin;
        return;
    }
    if (ActiveIDs.Num() < ReditusPartyCardSizing::ActiveSlots)
    {
        bCanJoin = bUseActiveSlot = true;
        return;
    }
    for (FName Reserve : Reserves)
        if (CanDestroyRobot(Controller, Reserve, ActiveIDs, UnlockedIDs))
        {
            bWaitForReserve = true;
            return;
        }
    bCanJoin = true;
    ExtraCapacityRequired = Reserves.Num() + 1;
}

FName UReditusPartyRosterView::GetStoryCharacterReadyToJoin(UObject* Controller)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto Queue = StoryQueue(Controller);
    if (Queue.Num() == 0) return NAME_None;
    bool bCanJoin, bWait, bRobotFull, bUseActive;
    int32 ExtraCapacity;
    InspectPartyJoin(Controller, Queue[0], bCanJoin, bWait, bRobotFull, bUseActive, ExtraCapacity);
    return bCanJoin ? Queue[0] : NAME_None;
}

void UReditusPartyRosterView::InspectRobotRemoval(UObject* Controller, FName CharacterID, bool& bCanDestroy,
    bool& bWasActive, FName& CoreItem, int32& PreviousCoreCount)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto ActiveIDs = Active(Controller);
    bCanDestroy = CanDestroyRobot(Controller, CharacterID, ActiveIDs, Unlocked(Controller));
    bWasActive = ActiveIDs.Contains(CharacterID);
    CoreItem = NAME_None;
    PreviousCoreCount = 0;
    if (!bCanDestroy) return;

    const auto* UnitData = MapProperty(Controller, TEXT("PlayerUnitDataID"));
    const auto* Value = MapValue(Controller, UnitData, CharacterID);
    const auto* AlreadyGiven = HasGivenCoreField(UnitData);
    if (!Value || !AlreadyGiven || AlreadyGiven->GetPropertyValue_InContainer(Value)) return;
    const auto* Members = Table(PartyMembersPath);
    const auto* Core = FindRowField<FNameProperty>(Members->GetRowStruct(), TEXT("CoreDropID"));
    if (!Core) return;

    const FName Item = Core->GetPropertyValue_InContainer(Row(Members, CharacterID));
    if (Row(Table(RobotCoresPath), Item) && Row(Table(ItemsPath), Item)
        && CoreCount(Controller, Item) < MAX_int32)
    {
        CoreItem = Item;
        PreviousCoreCount = CoreCount(Controller, Item);
    }
}

bool UReditusPartyRosterView::WasCoreAdded(UObject* Controller, FName CoreItem, int32 PreviousCoreCount)
{
    return !CoreItem.IsNone() && ReditusPartyRosterViewPrivate::CoreCount(Controller, CoreItem) > PreviousCoreCount;
}

void UReditusPartyRosterView::ShowPartyJoinNotice(UObject* Controller, FName CharacterID, bool bStoryJoin)
{
    using namespace ReditusPartyRosterViewPrivate;
    const FText Title = NSLOCTEXT("ReditusParty", "ReserveFull", "Reserve full");
    const FText Body = bStoryJoin ?
        FText::Format(NSLOCTEXT("ReditusParty", "StoryWait", "{0} is waiting to join. Open Party and make room in Reserve."), GetDisplayName(CharacterID)) :
        FText::Format(NSLOCTEXT("ReditusParty", "RobotFull", "Make room in Party to recruit {0}."), GetDisplayName(CharacterID));
    Notice(Controller, Title, Body);
}

void UReditusPartyRosterView::ShowRecoveredCore(UObject* Controller, FName CoreItem)
{
    if (CoreItem.IsNone()) return;
    ReditusPartyRosterViewPrivate::Notice(Controller, NSLOCTEXT("ReditusParty", "Obtained", "Item Obtained"),
        FText::Format(NSLOCTEXT("ReditusParty", "ItemAmount", "{0} \u00D71"), GetCoreDisplayName(CoreItem)));
}

void UReditusPartyRosterView::AwardVictoryRobotCores(AActor* BattleController)
{
    using namespace ReditusPartyRosterViewPrivate;
    UObject* Controller = ObjectValue(BattleController, TEXT("jRPGPlayerController"));
    UObject* Battle = ObjectValue(BattleController, TEXT("currentBattle"));
    if (!IsValid(Controller) || !IsValid(Battle)) return;

    // Run once after XP and regular item grants, before the reward screen reads the drops.
    // Check surviving participants, including robots missed by older level-up screens.
    const auto* Units = FindFProperty<FArrayProperty>(Battle->GetClass(), TEXT("playerUnits"));
    const auto* ActorField = Units ? CastField<FObjectPropertyBase>(Units->Inner) : nullptr;
    const auto* Drops = MapProperty(Battle, TEXT("usableItemDrops"));
    const auto* Roster = MapProperty(Controller, TEXT("PlayerUnitDataID"));
    const auto* Record = Roster ? CastField<FStructProperty>(Roster->ValueProp) : nullptr;
    const auto* Given = HasGivenCoreField(Roster);
    const auto* HP = Record ? FindRowField<FIntProperty>(Record->Struct, TEXT("currentHP")) : nullptr;
    const UDataTable* Members = Table(PartyMembersPath);
    const auto* Core = Members ? FindRowField<FNameProperty>(Members->GetRowStruct(), TEXT("CoreDropID")) : nullptr;
    if (!ActorField || !Drops || !CastField<FNameProperty>(Drops->KeyProp) || !CastField<FIntProperty>(Drops->ValueProp)
        || !Given || !HP || !Core || !CastField<FNameProperty>(Roster->KeyProp)) return;

    // Use the same stat calculation as the battle controller, with the real post-battle row.
    UClass* Library = LoadClass<UObject>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Controllers/BP_JRPGFunctionLibrary.BP_JRPGFunctionLibrary_C"));
    UFunction* Stats = Library ? Library->FindFunctionByName(TEXT("GetPlayerUnitStatsFromID")) : nullptr;
    UFunction* Grant = Controller->FindFunction(TEXT("AddUsableItemToInventory"));
    if (!Stats || !Grant) return;
    const auto* Character = FindFProperty<FNameProperty>(Stats, TEXT("CharacterID"));
    const auto* Data = FindFProperty<FStructProperty>(Stats, TEXT("playerUnitData"));
    const auto* Found = FindFProperty<FBoolProperty>(Stats, TEXT("Found"));
    const auto* Level = FindFProperty<FIntProperty>(Stats, TEXT("level"));
    const auto* Context = FindFProperty<FObjectPropertyBase>(Stats, TEXT("__WorldContext"));
    const auto* Item = FindFProperty<FNameProperty>(Grant, TEXT("usableItem"));
    const auto* Count = FindFProperty<FIntProperty>(Grant, TEXT("amount"));
    if (!Character || !Data || Data->Struct != Record->Struct || !Found || !Level || !Item || !Count) return;

    constexpr int32 CoreLevel = 3;
    FScriptArrayHelper Participants(Units, Units->ContainerPtrToValuePtr<void>(Battle));
    FScriptMapHelper Party(Roster, Roster->ContainerPtrToValuePtr<void>(Controller));
    auto& Rewards = *Drops->ContainerPtrToValuePtr<TMap<FName, int32>>(Battle);
    for (int32 Index = 0; Index < Participants.Num(); ++Index)
    {
        UObject* Unit = ActorField->GetObjectPropertyValue(Participants.GetRawPtr(Index));
        if (!IsValid(Unit) || IntValue(Unit, TEXT("currentHP"), 0) <= 0) continue;
        const auto* IDField = FindFProperty<FNameProperty>(Unit->GetClass(), TEXT("CharacterID"));
        if (!IDField) continue;
        const FName ID = IDField->GetPropertyValue_InContainer(Unit);
        const uint8* Member = Row(Members, ID);
        if (!IsRobot(Members, Member)) continue;
        const uint8* Value = Party.FindValueFromHash(&ID);
        if (!Value || HP->GetPropertyValue_InContainer(Value) <= 0 || Given->GetPropertyValue_InContainer(Value)) continue;
        const FName CoreID = Core->GetPropertyValue_InContainer(Member);
        if (!Row(Table(RobotCoresPath), CoreID) || !Row(Table(ItemsPath), CoreID)) continue;

        FStructOnScope Query(Stats);
        uint8* Args = Query.GetStructMemory();
        Character->SetPropertyValue_InContainer(Args, ID);
        Data->CopyCompleteValue(Data->ContainerPtrToValuePtr<void>(Args), Value);
        if (Context) Context->SetObjectPropertyValue_InContainer(Args, Controller);
        Library->GetDefaultObject()->ProcessEvent(Stats, Args);
        if (!Found->GetPropertyValue_InContainer(Args) || Level->GetPropertyValue_InContainer(Args) < CoreLevel) continue;

        const int32 Before = CoreCount(Controller, CoreID);
        if (Before == MAX_int32 || Rewards.FindRef(CoreID) == MAX_int32) continue;
        FStructOnScope Request(Grant);
        Item->SetPropertyValue_InContainer(Request.GetStructMemory(), CoreID);
        Count->SetPropertyValue_InContainer(Request.GetStructMemory(), 1);
        Controller->ProcessEvent(Grant, Request.GetStructMemory());
        if (!WasCoreAdded(Controller, CoreID, Before)) continue;

        // The inventory event can reallocate maps. Reacquire the row before marking the one-time award.
        if (uint8* Saved = Party.FindValueFromHash(&ID)) Given->SetPropertyValue_InContainer(Saved, true);
        ++Rewards.FindOrAdd(CoreID);
        UReditusTechMasteryLibrary::RecordCoreGift(Cast<AActor>(Battle), ID);
    }
}

UObject* UReditusPartyRosterView::GetController(UUserWidget* Party)
{
    return ReditusPartyRosterViewPrivate::ObjectValue(Party, TEXT("jRPGPlayerController"));
}

FName UReditusPartyRosterView::GetHighlightedCharacter(UUserWidget* Party)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto* Card = ObjectValue(Party, TEXT("highlightedButton"));
    const auto* ID = IsValid(Card) ? ::FindFProperty<FNameProperty>(Card->GetClass(), FName(TEXT("CharacterID"))) : nullptr;
    return ID ? ID->GetPropertyValue_InContainer(Card) : NAME_None;
}

FName UReditusPartyRosterView::GetWaitingStoryCharacter(UObject* Controller)
{
    const auto Queue = ReditusPartyRosterViewPrivate::StoryQueue(Controller);
    return Queue.Num() > 0 ? Queue[0] : NAME_None;
}

bool UReditusPartyRosterView::HasRobotGivenCore(UObject* Controller, FName CharacterID)
{
    using namespace ReditusPartyRosterViewPrivate;
    const auto* Data = MapProperty(Controller, TEXT("PlayerUnitDataID"));
    const auto* Value = MapValue(Controller, Data, CharacterID);
    const auto* Given = HasGivenCoreField(Data);
    return Value && Given && Given->GetPropertyValue_InContainer(Value);
}

FText UReditusPartyRosterView::GetDisplayName(FName CharacterID)
{
    using namespace ReditusPartyRosterViewPrivate;
    return DisplayName(Table(PartyMembersPath), CharacterID);
}

FText UReditusPartyRosterView::GetCoreDisplayName(FName CoreItem)
{
    using namespace ReditusPartyRosterViewPrivate;
    return DisplayName(Table(RobotCoresPath), CoreItem);
}
