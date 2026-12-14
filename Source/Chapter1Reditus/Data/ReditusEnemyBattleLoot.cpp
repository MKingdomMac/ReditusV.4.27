#include "ReditusEnemyBattleLoot.h"
#include "ReditusEnemyRows.h"
#include "../ReditusDataLibrary.h"
#include "../ReditusEnemyRuntimeLibrary.h"
#include "ReditusQuestSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UnrealType.h"

namespace
{
    TMap<FName, int32>* FindItemMap(AActor& Actor, const TCHAR* Name)
    {
        const auto* Map = FindFProperty<FMapProperty>(Actor.GetClass(), Name);
        return Map && CastField<FNameProperty>(Map->KeyProp) && CastField<FIntProperty>(Map->ValueProp)
            ? Map->ContainerPtrToValuePtr<TMap<FName, int32>>(&Actor) : nullptr;
    }

    void AddItem(TMap<FName, int32>& Inventory, FName Item, int32 Count)
    {
        int32& Current = Inventory.FindOrAdd(Item);
        Current = static_cast<int32>(FMath::Min<int64>(MAX_int32, int64(Current) + Count));
    }
}

bool UReditusEnemyRuntimeLibrary::CollectEnemyDefinitionDrops(AActor* Battle, AActor* Enemy)
{
    if (!IsValid(Battle) || !IsValid(Enemy)) return false;
    const auto* ID = FindFProperty<FNameProperty>(Enemy->GetClass(), TEXT("EnemyID"));
    const FName EnemyName = ID ? ID->GetPropertyValue_InContainer(Enemy) : NAME_None;
    if (EnemyName.IsNone()) return false;

    FReditusEnemyDefinition Definition;
    if (!UReditusDataLibrary::GetEnemyDefinition(LoadObject<UDataTable>(nullptr,
        *ReditusEnemyRows::CatalogPath(TEXT("DT_Enemies"))), EnemyName, Definition)) return false;
    if (!Definition.bOverrideLegacyDrops && !Definition.Drops.ContainsByPredicate([](const FReditusEnemyDropEntry& Entry)
    {
        return !Entry.Item.IsNull();
    })) return false;

    auto* Usable = FindItemMap(*Battle, TEXT("usableItemDrops"));
    auto* Misc = FindItemMap(*Battle, TEXT("miscItemDrops"));
    auto* Equipment = FindItemMap(*Battle, TEXT("equipmentDrops"));
    if (!Usable || !Misc || !Equipment)
    {
        UE_LOG(LogTemp, Error, TEXT("Table enemy loot could not find the reward maps on %s."), *GetNameSafe(Battle));
        return false;
    }

    const FRandomStream Random(FMath::Rand());
    for (const auto& Drop : Definition.Drops)
    {
        EReditusEnemyDropType Kind;
        if (!ReditusEnemyRows::ResolveItemKind(Drop.Item, Kind)) continue;
        const FName ItemName = Drop.Item.RowName;
        const int32 Count = ReditusEnemyRows::RollDropQuantity(Drop, Random.GetFraction(), Random);
        if (Count == 0) continue;
        switch (Kind)
        {
        case EReditusEnemyDropType::UsableItem: AddItem(*Usable, ItemName, Count); break;
        case EReditusEnemyDropType::MiscItem: AddItem(*Misc, ItemName, Count); break;
        case EReditusEnemyDropType::Equipment: AddItem(*Equipment, ItemName, Count); break;
        case EReditusEnemyDropType::KeyItem:
        case EReditusEnemyDropType::CraftItem:
            auto* Loot = Battle->FindComponentByClass<UReditusEnemyBattleLoot>();
            if (!Loot)
            {
                Loot = NewObject<UReditusEnemyBattleLoot>(Battle, NAME_None, RF_Transient);
                Battle->AddInstanceComponent(Loot);
                Loot->RegisterComponent();
            }
            if (Kind == EReditusEnemyDropType::KeyItem) AddItem(Loot->KeyItems, ItemName, Count);
            else Loot->Recipes.AddUnique(ItemName);
            break;
        }
    }
    return true;
}

void UReditusEnemyRuntimeLibrary::ResetAdditionalEnemyDrops(AActor* Battle)
{
    if (auto* Loot = IsValid(Battle) ? Battle->FindComponentByClass<UReditusEnemyBattleLoot>() : nullptr)
    {
        Loot->KeyItems.Reset();
        Loot->Recipes.Reset();
    }
}

void UReditusEnemyRuntimeLibrary::GrantAdditionalEnemyDrops(AActor* Battle, APlayerController* Player)
{
    auto* Loot = IsValid(Battle) ? Battle->FindComponentByClass<UReditusEnemyBattleLoot>() : nullptr;
    if (!Loot || !IsValid(Player) || (Loot->KeyItems.Num() == 0 && Loot->Recipes.Num() == 0)) return;
    auto* KeyItems = FindItemMap(*Player, TEXT("KeyItems"));
    const auto* Array = FindFProperty<FArrayProperty>(Player->GetClass(), TEXT("Recipes"));
    auto* Recipes = Array && CastField<FNameProperty>(Array->Inner)
        ? Array->ContainerPtrToValuePtr<TArray<FName>>(Player) : nullptr;
    if ((Loot->KeyItems.Num() && !KeyItems) || (Loot->Recipes.Num() && !Recipes))
    {
        UE_LOG(LogTemp, Error, TEXT("Table enemy loot could not find the key-item or recipe inventory on %s."), *GetNameSafe(Player));
        return;
    }

    for (const auto& Item : Loot->KeyItems) AddItem(*KeyItems, Item.Key, Item.Value);
    for (FName Recipe : Loot->Recipes) Recipes->AddUnique(Recipe);
    ResetAdditionalEnemyDrops(Battle);
    if (auto* Quests = UReditusQuestSubsystem::GetQuestSystem(Player)) Quests->RefreshQuestInventory(Player);
}
