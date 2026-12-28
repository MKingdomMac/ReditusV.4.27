#include "ReditusBattleHUDPresenterComponent.h"
#include "../Overworld/ReditusHouseChallenge.h"
#include "ReditusElementIcon.h"
#include "../ReditusSkillRequirements.h"
#include "ReditusBattleHUDWidget.h"
#include "ReditusTutorialPrivate.h"
#include "ReditusBattleHUDPolicy.h"
#include "ReditusBattleHUDInputPolicy.h"
#if __has_include("../ATB/ReditusATBComponent.h")
#include "../ATB/ReditusATBComponent.h"
#include "../ATB/ReditusHackTargeting.h"
#include "../ATB/ReditusStormOpening.h"
#include "ReditusPartyRosterView.h"
#define REDITUS_HUD_HAS_ATB 1
#else
#define REDITUS_HUD_HAS_ATB 0
#endif
#include "Animation/WidgetAnimation.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Engine/DataTable.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "PaperSprite.h"
#include "TimerManager.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectGlobals.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Engine/Engine.h"
#include "Misc/AutomationTest.h"
#include "Misc/ScopeExit.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogReditusBattleHUD, Log, All);

namespace
{
    FProperty* Property(UObject* Object, FName Name)
    {
        return IsValid(Object) ? FindFProperty<FProperty>(Object->GetClass(),Name) : nullptr;
    }

    UObject* ObjectValue(UObject* Object, FName Name)
    {
        FObjectPropertyBase* Field=CastField<FObjectPropertyBase>(Property(Object,Name));
        return Field ? Field->GetObjectPropertyValue_InContainer(Object) : nullptr;
    }

#if REDITUS_HUD_HAS_ATB
    const FName MenuSlowdownSource(TEXT("Reditus.HUD.EnemyMenuSlowdown"));

    UReditusATBComponent* RunningATB(AActor* Controller)
    {
        auto* ATB=IsValid(Controller) ? Controller->FindComponentByClass<UReditusATBComponent>() : nullptr;
        return ATB && ATB->IsATBRunning() ? ATB : nullptr;
    }
#endif

    AActor* CommandOwner(AActor* Controller, bool* bUsingATB = nullptr)
    {
        if (bUsingATB) *bUsingATB=false;
#if REDITUS_HUD_HAS_ATB
        if (const auto* ATB=RunningATB(Controller))
        {
            if (bUsingATB) *bUsingATB=true;
            AActor* Unit=Cast<AActor>(ObjectValue(Controller,TEXT("ATBCommandUnit")));
            return IsValid(Unit) && ATB->CanIssueCommands(Unit) ? Unit : nullptr;
        }
#endif
        return Cast<AActor>(ObjectValue(Controller,TEXT("currentAttackingUnit")));
    }

    bool SetObjectValue(UObject* Object,FName Name,UObject* Value)
    {
        FObjectPropertyBase* Field=CastField<FObjectPropertyBase>(Property(Object,Name));
        if (!Field || (Value && !Value->IsA(Field->PropertyClass))) return false;
        Field->SetObjectPropertyValue_InContainer(Object,Value);
        return true;
    }

    bool SetSelectionValue(UObject* Object,int32 Value)
    {
        FProperty* Field=Property(Object,TEXT("SelectType"));
        if (FEnumProperty* Enum=CastField<FEnumProperty>(Field))
        {
            if (!Enum->GetEnum() || Enum->GetEnum()->GetFName()!=TEXT("E_SelectType")) return false;
            Enum->GetUnderlyingProperty()->SetIntPropertyValue(Enum->ContainerPtrToValuePtr<void>(Object),static_cast<int64>(Value));
            return true;
        }
        if (FByteProperty* Byte=CastField<FByteProperty>(Field))
        {
            if (!Byte->Enum || Byte->Enum->GetFName()!=TEXT("E_SelectType")) return false;
            Byte->SetPropertyValue_InContainer(Object,static_cast<uint8>(Value));
            return true;
        }
        return false;
    }

    double Number(UObject* Object, FName Name, double Default=0.0)
    {
        FProperty* Field=Property(Object,Name);
        if (!Field) return Default;
        const void* Address=Field->ContainerPtrToValuePtr<void>(Object);
        if (FEnumProperty* Enum=CastField<FEnumProperty>(Field))
            return static_cast<double>(Enum->GetUnderlyingProperty()->GetSignedIntPropertyValue(Address));
        FNumericProperty* Numeric=CastField<FNumericProperty>(Field);
        if (!Numeric) return Default;
        const double Value=Numeric->IsFloatingPoint() ? Numeric->GetFloatingPointPropertyValue(Address) :
            static_cast<double>(Numeric->GetSignedIntPropertyValue(Address));
        return FMath::IsFinite(Value) ? Value : Default;
    }

    bool Boolean(UObject* Object, FName Name, bool Default=false)
    {
        FBoolProperty* Field=CastField<FBoolProperty>(Property(Object,Name));
        return Field ? Field->GetPropertyValue_InContainer(Object) : Default;
    }

    FName NameValue(UObject* Object, FName Name)
    {
        FNameProperty* Field=CastField<FNameProperty>(Property(Object,Name));
        return Field ? Field->GetPropertyValue_InContainer(Object) : NAME_None;
    }

    FText Title(UObject* Object)
    {
        FTextProperty* Field=CastField<FTextProperty>(Property(Object,TEXT("title")));
        return Field ? Field->GetPropertyValue_InContainer(Object) : FText::GetEmpty();
    }

    TArray<AActor*> Actors(UObject* Object,FName Name)
    {
        TArray<AActor*> Result;
        FArrayProperty* Array=CastField<FArrayProperty>(Property(Object,Name));
        FObjectPropertyBase* Inner=Array ? CastField<FObjectPropertyBase>(Array->Inner) : nullptr;
        if (!Inner) return Result;
        FScriptArrayHelper Helper(Array,Array->ContainerPtrToValuePtr<void>(Object));
        for (int32 I=0; I<Helper.Num(); ++I)
            if (AActor* Actor=Cast<AActor>(Inner->GetObjectPropertyValue(Helper.GetRawPtr(I))))
                if (IsValid(Actor)) Result.AddUnique(Actor);
        return Result;
    }

    // Only Caesar's solo training uses the close practice composition. The
    // Blueprint has already spawned the units when the roster becomes known.
    TFunction<void()> FramePractice(AActor* Scene,AActor* Hero,AActor* Dummy,bool bOverride=false)
    {
        if (!bOverride) return {};
        const auto Heroes=Actors(Scene,TEXT("playerSpawnLocations"));
        const auto Enemies=Actors(Scene,TEXT("enemySpawnLocations"));
        auto* Forward=Cast<AActor>(ObjectValue(Scene,TEXT("PlayerForwardLocation")));
        auto* Camera=Cast<AActor>(ObjectValue(Scene,TEXT("staticCamera")));
        auto* Lens=IsValid(Camera) ? Camera->FindComponentByClass<UCameraComponent>() : nullptr;
        if (!Lens || !IsValid(Forward) || !Heroes.Num() || !Enemies.Num()) return {};

        struct FMark
        {
            TWeakObjectPtr<AActor> Actor;
            FTransform Transform;
            EComponentMobility::Type Mobility;
        };
        TArray<FMark> Saved;
        auto Place=[&Saved](AActor* Mark,const FVector& Position)
        {
            if (auto* Root=Mark->GetRootComponent())
            {
                Saved.Add(FMark{Mark,Mark->GetActorTransform(),Root->Mobility});
                Root->SetMobility(EComponentMobility::Movable);
                Mark->SetActorLocation(Position,false,nullptr,ETeleportType::TeleportPhysics);
            }
        };
        const FVector Center=Scene->GetActorLocation()+FVector(0,218,-3);
        Place(Heroes[0],Center+FVector(253,95,0));
        Place(Enemies[0],Center+FVector(-299,75,0));
        Place(Forward,Center+FVector(76,38,2));
        Place(Camera,Center+FVector(0,951,497));
        Camera->SetActorRotation(FRotator(-22.5f,-90.f,0.f));
        const float OldFOV=Lens->FieldOfView;
        Lens->SetFieldOfView(56.f);
        Hero->SetActorLocation(Heroes[0]->GetActorLocation(),false,nullptr,ETeleportType::TeleportPhysics);
        Dummy->SetActorLocation(Enemies[0]->GetActorLocation(),false,nullptr,ETeleportType::TeleportPhysics);
        return [Saved=MoveTemp(Saved),WeakLens=TWeakObjectPtr<UCameraComponent>(Lens),OldFOV]()
        {
            for (const auto& Mark:Saved)
                if (auto* Actor=Mark.Actor.Get())
                {
                    Actor->SetActorTransform(Mark.Transform,false,nullptr,ETeleportType::TeleportPhysics);
                    if (auto* Root=Actor->GetRootComponent()) Root->SetMobility(Mark.Mobility);
                }
            if (WeakLens.IsValid()) WeakLens->SetFieldOfView(OldFOV);
        };
    }

    // BP_UnitBase sets OverdriveEntered in the event that plays the ready burst.
    // A full gauge can precede the enemy's next turn or its first AMP point.
    FText EnemyOverdriveWarning(const TArray<AActor*>& Enemies,const AActor* AnnouncedOverdrive)
    {
        TArray<FText> NamesReady;
        for (AActor* Enemy:Enemies)
        {
            if (!IsValid(Enemy) || Enemy==AnnouncedOverdrive || !Boolean(Enemy,TEXT("OverdriveEntered")) ||
                !Boolean(Enemy,TEXT("CanEnterOverdrive")) || Number(Enemy,TEXT("currentHP"))<=0 ||
                Boolean(Enemy,TEXT("IsDead?"))) continue;
            const FText Name=Title(Enemy);
            NamesReady.Add(Name.IsEmpty() ? NSLOCTEXT("ReditusHUD","UnnamedEnemy","Enemy") : Name);
        }
        if (!NamesReady.Num()) return FText::GetEmpty();
        return FText::Format(NSLOCTEXT("ReditusHUD","OverdriveReadyAlert","OVERDRIVE READY  •  {0}"),
            FText::Join(NSLOCTEXT("ReditusHUD","ReadyEnemySeparator",", "),NamesReady));
    }

    AActor* ReadAggroFocusTarget(AActor* Controller)
    {
        // Keep the HUD compatible with builds that do not link the buff plugin.
        UClass* Library=FindObject<UClass>(nullptr,TEXT("/Script/ReditusTableBuffs.ReditusTableBuffLibrary"));
        UFunction* Function=Library ? Library->FindFunctionByName(TEXT("GetAggroFocusTarget")) : nullptr;
        if (!IsValid(Controller) || !Function || Function->NumParms!=2 || !Function->HasAnyFunctionFlags(FUNC_Static)) return nullptr;
        const auto* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("BattleController"));
        const auto* Result=CastField<FObjectPropertyBase>(Function->GetReturnProperty());
        if (!Input || !Result || Input->PropertyClass!=AActor::StaticClass() || Result->PropertyClass!=AActor::StaticClass() ||
            !Input->HasAnyPropertyFlags(CPF_Parm) || Input->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm)) return nullptr;
        FStructOnScope Params(Function);
        auto* Memory=Params.GetStructMemory();
        Input->SetObjectPropertyValue_InContainer(Memory,Controller);
        Library->GetDefaultObject()->ProcessEvent(Function,Memory);
        return Cast<AActor>(Result->GetObjectPropertyValue_InContainer(Memory));
    }

    UClass* MasteryLibrary()
    {
        return FindObject<UClass>(nullptr,TEXT("/Script/ReditusTableBuffs.ReditusTechMasteryLibrary"));
    }

    template <typename ReturnProperty,typename Value>
    Value ReadTechMastery(AActor* Unit,FName SkillID,FName FunctionName)
    {
        UClass* Library=MasteryLibrary();
        UFunction* Function=Library ? Library->FindFunctionByName(FunctionName) : nullptr;
        if (!IsValid(Unit) || !Function || Function->NumParms!=3 || !Function->HasAnyFunctionFlags(FUNC_Static)) return Value{};
        const auto* UnitParameter=FindFProperty<FObjectPropertyBase>(Function,TEXT("Unit"));
        const auto* SkillParameter=FindFProperty<FNameProperty>(Function,TEXT("SkillID"));
        const auto* Return=CastField<ReturnProperty>(Function->GetReturnProperty());
        if (!UnitParameter || !SkillParameter || !Return) return Value{};
        FStructOnScope Args(Function);
        void* Memory=Args.GetStructMemory();
        UnitParameter->SetObjectPropertyValue_InContainer(Memory,Unit);
        SkillParameter->SetPropertyValue_InContainer(Memory,SkillID);
        Library->GetDefaultObject()->ProcessEvent(Function,Memory);
        return Return->GetPropertyValue_InContainer(Memory);
    }

    FText OverdrivePartnerMessage(AActor* Unit,FName SkillID)
    {
        return ReadTechMastery<FTextProperty,FText>(Unit,SkillID,TEXT("GetOverdrivePartnerMessage"));
    }

    void RevealBattleUnits(AActor* BattleController)
    {
        UClass* Library=MasteryLibrary();
        UFunction* Function=Library ? Library->FindFunctionByName(TEXT("ReleaseBattleIntro")) : nullptr;
        if (!IsValid(BattleController) || !Function || Function->NumParms!=1 || !Function->HasAnyFunctionFlags(FUNC_Static)) return;
        const auto* Input=FindFProperty<FObjectPropertyBase>(Function,TEXT("BattleController"));
        if (!Input) return;
        FStructOnScope Args(Function);
        void* Memory=Args.GetStructMemory();
        Input->SetObjectPropertyValue_InContainer(Memory,BattleController);
        Library->GetDefaultObject()->ProcessEvent(Function,Memory);
    }

    void ReadEnemyEffects(AActor* Unit,TArray<FReditusEnemyHUDEffect>& Effects)
    {
        using E=EReditusEnemyEffect;
        constexpr int32 Count=static_cast<int32>(E::Count);
        Effects.Reset(); // Each call is a fresh snapshot, even if its output array is reused.
        bool Active[Count]={};
        bool Ended[Count]={};
        int32 Turns[Count];
        for (int32& Value:Turns) Value=INDEX_NONE;
        const auto Record=[&](E Kind,int32 Remaining=INDEX_NONE)
        {
            const int32 Index=static_cast<int32>(Kind);
            Active[Index]=true;
            if (Remaining>0) Turns[Index]=FMath::Max(Turns[Index],Remaining);
        };
        struct FFlag { const TCHAR* PropertyName; E Kind; bool bIndependent; };
        static const FFlag Flags[]={
            {TEXT("Staggered"),E::Staggered,true},{TEXT("Is DOT"),E::Poison,false},{TEXT("isStun"),E::Stun,false},
            {TEXT("Is Blind?"),E::Blind,false},{TEXT("IsSleeping"),E::Sleep,false},{TEXT("Is Confused"),E::Confusion,false},
            {TEXT("NewConfused"),E::Confusion,false},{TEXT("IsCharmed??"),E::Charm,false},{TEXT("IsBerserk??"),E::Berserk,false},
            {TEXT("IsTaunted"),E::Taunt,false},{TEXT("IsExhausted"),E::Exhausted,false},{TEXT("Swallowed"),E::Swallowed,true},
            {TEXT("IsRegen"),E::Regen,false},{TEXT("IsProtected"),E::GuardUp,false},
            {TEXT("HitIncrease"),E::AccuracyUp,false}
        };
        if (IsValid(Unit))
        {
            static const FName TableGuardUpTag(TEXT("Reditus.TableBuff.GuardUp"));
            static const FName TableSlowTag(TEXT("Reditus.TableBuff.Slow"));
            TInlineComponentArray<UActorComponent*> Components;
            Unit->GetComponents(Components);
            for (UActorComponent* Component : Components)
                if (IsValid(Component))
                {
                    if (Component->ComponentHasTag(TableGuardUpTag))
                    {
                        const int32 Remaining=static_cast<int32>(Number(Component,TEXT("BuffTurnsRemaining"),INDEX_NONE));
                        if (Remaining!=0) Record(E::GuardUp,Remaining);
                    }
                    if (Component->ComponentHasTag(TableSlowTag))
                    {
                        const int32 Remaining=static_cast<int32>(Number(Component,TEXT("BuffTurnsRemaining")));
                        if (Remaining>0) Record(E::Slow,Remaining);
                    }
                    if (Component->ComponentHasTag(TEXT("Reditus.TableBuff.BlockAmpGain")))
                        Record(E::AmpBlock,static_cast<int32>(Number(Component,TEXT("AmpBlockTurnsRemaining"))));
                }
        }

        auto* Map=CastField<FMapProperty>(Property(Unit,TEXT("activeBuffs")));
        auto* Key=Map ? CastField<FClassProperty>(Map->KeyProp) : nullptr;
        auto* Value=Map ? CastField<FObjectPropertyBase>(Map->ValueProp) : nullptr;
        if (Key && Value)
        {
            FScriptMapHelper Buffs(Map,Map->ContainerPtrToValuePtr<void>(Unit));
            for (int32 I=0; I<Buffs.GetMaxIndex(); ++I)
            {
                if (!Buffs.IsValidIndex(I)) continue;
                UObject* Instance=Value->GetObjectPropertyValue(Buffs.GetValuePtr(I));
                if (!IsValid(Instance) || Instance->IsA(UClass::StaticClass())) continue;
                UClass* Class=Cast<UClass>(Key->GetObjectPropertyValue(Buffs.GetKeyPtr(I)));
                if (!IsValid(Class)) continue;
                const FString Name=Class->GetName();
                E Kind=E::Count;
                if (Name.Contains(TEXT("Stagger"))) Kind=E::Staggered;
                else if (Name.Contains(TEXT("Poison"))) Kind=E::Poison;
                else if (Name.Contains(TEXT("Stun"))) Kind=E::Stun;
                else if (Name.Contains(TEXT("Blind"))) Kind=E::Blind;
                else if (Name.Contains(TEXT("Sleep"))) Kind=E::Sleep;
                else if (Name.Contains(TEXT("Confus"))) Kind=E::Confusion;
                else if (Name.Contains(TEXT("Charm"))) Kind=E::Charm;
                else if (Name.Contains(TEXT("Berserk"))) Kind=E::Berserk;
                else if (Name.Contains(TEXT("Taunt"))) Kind=E::Taunt;
                else if (Name.Contains(TEXT("Exhaust"))) Kind=E::Exhausted;
                else if (Name.Contains(TEXT("Swallow"))) Kind=E::Swallowed;
                else if (Name.Contains(TEXT("Regen"))) Kind=E::Regen;
                else if (Name.Contains(TEXT("DefenseIncrease"))) Kind=E::GuardUp;
                else if (Name.Contains(TEXT("Protect"))) Kind=E::Protected;
                else if (Name.Contains(TEXT("HitIncrease"))) Kind=E::AccuracyUp;
                else if (Name.Contains(TEXT("CritIncrease"))) Kind=E::CriticalUp;
                else if (Name.Contains(TEXT("HitCounter"))) Kind=E::Counter;
                if (Kind==E::Count) continue;
                const bool bPersistent=Boolean(Instance,TEXT("Permenant State"));
                const int32 Remaining=static_cast<int32>(Number(Instance,TEXT("turnLeft"),INDEX_NONE));
                // Match the actual flag set/cleared by each reviewed legacy BP.
                // Some buffs (Critical Up) have no boolean and use their timer.
                const TCHAR* RequiredFlag=nullptr;
                switch (Kind)
                {
                case E::Staggered: case E::Stun: case E::Swallowed: RequiredFlag=TEXT("isStun"); break;
                case E::Poison: RequiredFlag=TEXT("Is DOT"); break;
                case E::Blind: RequiredFlag=TEXT("Is Blind?"); break;
                case E::Sleep: RequiredFlag=TEXT("IsSleeping"); break;
                case E::Confusion: RequiredFlag=TEXT("Is Confused"); break;
                case E::Charm: RequiredFlag=TEXT("IsCharmed??"); break;
                case E::Berserk: RequiredFlag=TEXT("IsBerserk??"); break;
                case E::Taunt: RequiredFlag=TEXT("IsTaunted"); break;
                case E::Exhausted: RequiredFlag=TEXT("IsExhausted"); break;
                case E::Regen: RequiredFlag=TEXT("IsRegen"); break;
                case E::GuardUp: case E::Protected: RequiredFlag=TEXT("IsProtected"); break;
                case E::AccuracyUp: RequiredFlag=TEXT("HitIncrease"); break;
                case E::Counter: RequiredFlag=TEXT("SkillHitCounterActivated"); break;
                default: break;
                }
                const bool bClearedFlag=RequiredFlag && CastField<FBoolProperty>(Property(Unit,RequiredFlag)) &&
                    !Boolean(Unit,RequiredFlag);
                const bool bTimeOnly=Number(Instance,TEXT("durationTurn"))<=0.0 &&
                    Number(Instance,TEXT("durationLeft"))>0.0;
                if (bClearedFlag || (!bPersistent && !bTimeOnly && Remaining!=INDEX_NONE && Remaining<=0))
                {
                    Ended[static_cast<int32>(Kind)]=true;
                    // These legacy actors share gameplay flags with another
                    // icon kind. Do not let those flags resurrect an ended icon.
                    if (Kind==E::Staggered || Kind==E::Swallowed) Ended[static_cast<int32>(E::Stun)]=true;
                    if (Kind==E::Protected) Ended[static_cast<int32>(E::GuardUp)]=true;
                    continue;
                }
                Record(Kind,bPersistent ? INDEX_NONE : Remaining);
            }
        }
        for (const auto& Flag:Flags)
        {
            const int32 Index=static_cast<int32>(Flag.Kind);
            // BP_Staggered uses isStun as its action lock. That shared flag is
            // not a second status; only an explicit live stun provider adds it.
            if (Flag.Kind==E::Stun && Active[static_cast<int32>(E::Staggered)] && !Active[Index]) continue;
            // A live provider wins over an old ended entry of the same kind.
            // Native stagger remains independent of legacy buff actors.
            // Defend/block is an action stance, not a Protect status provider.
            if (Boolean(Unit,Flag.PropertyName) && (Flag.bIndependent || !Ended[Index] || Active[Index]))
                Record(Flag.Kind);
        }
        for (int32 Index=0; Index<Count; ++Index)
            if (Active[Index])
            {
                FReditusEnemyHUDEffect& Effect=Effects.AddDefaulted_GetRef();
                Effect.Kind=static_cast<uint8>(Index);
                Effect.Turns=Turns[Index];
            }
    }

    TSet<FName> DeadCharacterIDs(UObject* Battle)
    {
        TSet<FName> Result;
        FMapProperty* Map=CastField<FMapProperty>(Property(Battle,TEXT("DeadCharactersByID")));
        FNameProperty* Key=Map ? CastField<FNameProperty>(Map->KeyProp) : nullptr;
        if (!Key) return Result;
        // The map stores spawn transforms as values, not actor references.
        FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Battle));
        for (int32 I=0; I<Helper.GetMaxIndex(); ++I)
            if (Helper.IsValidIndex(I)) Result.Add(Key->GetPropertyValue(Helper.GetKeyPtr(I)));
        return Result;
    }

    TArray<FName> Names(UObject* Object,FName Name)
    {
        TArray<FName> Result;
        FArrayProperty* Array=CastField<FArrayProperty>(Property(Object,Name));
        FNameProperty* Inner=Array ? CastField<FNameProperty>(Array->Inner) : nullptr;
        if (!Inner) return Result;
        FScriptArrayHelper Helper(Array,Array->ContainerPtrToValuePtr<void>(Object));
        for (int32 I=0; I<Helper.Num(); ++I) Result.AddUnique(Inner->GetPropertyValue(Helper.GetRawPtr(I)));
        return Result;
    }

    UObject* Thumbnail(UObject* Unit,FName StructName)
    {
        FStructProperty* Field=CastField<FStructProperty>(Property(Unit,StructName));
        if (!Field || !Field->Struct) return nullptr;
        const void* Data=Field->ContainerPtrToValuePtr<void>(Unit);
        UObject* Texture=nullptr;
        UObject* Sprite=nullptr;
        for (TFieldIterator<FProperty> It(Field->Struct); It; ++It)
        {
            FObjectPropertyBase* Asset=CastField<FObjectPropertyBase>(*It);
            if (!Asset) continue;
            UObject* Resource=Asset->GetObjectPropertyValue_InContainer(Data);
            const FString FieldName=Asset->GetName();
            if (FieldName.StartsWith(TEXT("Spritethumbnail_")) && Cast<UPaperSprite>(Resource)) Sprite=Resource;
            else if (FieldName.StartsWith(TEXT("thumbnail_")) && Cast<UTexture2D>(Resource)) Texture=Resource;
        }
        return Sprite ? Sprite : Texture;
    }

    bool CallNoArgumentEvent(UObject* Actor,FName Name)
    {
        if (!IsValid(Actor)) return false;
        UFunction* Function=Actor->FindFunction(Name);
        if (!Function || Function->NumParms != 0) return false;
        Actor->ProcessEvent(Function,nullptr);
        return true;
    }

    void BindLegacyBattleResult(AActor* Encounter,AActor* Controller)
    {
        static const FName HandlerName(TEXT("OnBattleOverHandler"));
        UFunction* Handler=IsValid(Controller) ? Controller->FindFunction(HandlerName) : nullptr;
        auto* Field=CastField<FMulticastInlineDelegateProperty>(Property(Encounter,TEXT("OnBattleOver")));
        if (!Handler || !Field || !Field->SignatureFunction ||
            !Handler->IsSignatureCompatibleWith(Field->SignatureFunction)) return;
        FScriptDelegate HandlerBinding;
        HandlerBinding.BindUFunction(Controller,HandlerName);
        Field->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Encounter)->AddUnique(HandlerBinding);
    }

    // The Wedge encounter binds AfterBattleDrama on the Heremus level script.
    // It calls EnemyWon(true) and owns the loss sequence, ejection and gold loss.
    // Check the live binding so ordinary fights on the same map still end normally.
    bool HasOutpostLossSequence(AActor* Encounter)
    {
        if (!IsValid(Encounter) || !Encounter->GetLevel() ||
            UGameplayStatics::GetCurrentLevelName(Encounter,true)!=TEXT("Heremus")) return false;
        const auto* Script=Encounter->GetLevel()->GetLevelScriptActor();
        const auto* Field=CastField<FMulticastInlineDelegateProperty>(Property(Encounter,TEXT("OnBattleOver")));
        static const FName Handler(TEXT("AfterBattleDrama"));
        return IsValid(Script) && Field &&
            Field->ContainerPtrToValuePtr<FMulticastScriptDelegate>(Encounter)->Contains(Script,Handler);
    }

    bool HasLegacyDefeatDialogue(UObject* WorldContext)
    {
        TArray<UUserWidget*> Widgets;
        UWidgetBlueprintLibrary::GetAllWidgetsOfClass(WorldContext,Widgets,UUserWidget::StaticClass(),true);
        for (UUserWidget* Widget:Widgets)
            if (IsValid(Widget) && Widget->IsInViewport())
                for (UClass* Type=Widget->GetClass(); Type; Type=Type->GetSuperClass())
                    if (Type->GetPathName()==TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/Dialogues/BP_DefeatDialogue.BP_DefeatDialogue_C")) return true;
        return false;
    }

    void ClearEncounterUnits(AActor* Encounter,FName Name)
    {
        auto* Field=CastField<FArrayProperty>(Property(Encounter,Name));
        if (!Field || !CastField<FObjectPropertyBase>(Field->Inner)) return;
        FScriptArrayHelper Units(Field,Field->ContainerPtrToValuePtr<void>(Encounter));
        Units.EmptyValues();
    }

    bool CallUnitArgumentEvent(UObject* Object,FName Name,AActor* Unit)
    {
        UFunction* Function=IsValid(Object) ? Object->FindFunction(Name) : nullptr;
        if (!Function || Function->NumParms!=1 || !IsValid(Unit)) return false;
        FObjectPropertyBase* Argument=nullptr;
        for (TFieldIterator<FProperty> It(Function); It; ++It)
            if (It->HasAnyPropertyFlags(CPF_Parm) && !It->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm))
                Argument=CastField<FObjectPropertyBase>(*It);
        if (!Argument || !Unit->IsA(Argument->PropertyClass)) return false;
        TArray<uint8> Parameters;
        Parameters.SetNumZeroed(Function->ParmsSize);
        Argument->SetObjectPropertyValue_InContainer(Parameters.GetData(),Unit);
        Object->ProcessEvent(Function,Parameters.GetData());
        return true;
    }

    void SetBoolValue(UObject* Object,FName Name,bool Value)
    {
        if (FBoolProperty* Field=CastField<FBoolProperty>(Property(Object,Name)))
            Field->SetPropertyValue_InContainer(Object,Value);
    }

    void SetTargetIcon(AActor* Unit,bool Visible)
    {
        UFunction* Function=IsValid(Unit) ? Unit->FindFunction(TEXT("SetTargetIconVisibility")) : nullptr;
        if (!Function || Function->NumParms!=1) return;
        FBoolProperty* Field=FindFProperty<FBoolProperty>(Function,TEXT("visibility"));
        if (!Field || !Field->HasAnyPropertyFlags(CPF_Parm) || Field->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm)) return;
        TArray<uint8> Parameters;
        Parameters.SetNumZeroed(Function->ParmsSize);
        Field->SetPropertyValue_InContainer(Parameters.GetData(),Visible);
        Unit->ProcessEvent(Function,Parameters.GetData());
    }

    void ClearPartyTargetIcons(UObject* Battle)
    {
        for (AActor* Ally:Actors(Battle,TEXT("playerUnits")))
        {
            const auto* Icon=Cast<USceneComponent>(ObjectValue(Ally,TEXT("TargetIconWidget")));
            if (IsValid(Icon) && Icon->IsVisible()) SetTargetIcon(Ally,false);
        }
    }

    void RestoreATBListCommands(AActor* Unit)
    {
        SetSelectionValue(Unit,3); // E_SelectType::ActionsUI
        SetBoolValue(Unit,TEXT("Confirmed"),false);
        SetBoolValue(Unit,TEXT("TargetSet"),false);
        SetBoolValue(Unit,TEXT("isInputBlocked"),false);
        CallNoArgumentEvent(Unit,TEXT("Reset Input"));
        if (auto* FX=Cast<USceneComponent>(ObjectValue(Unit,TEXT("PS_GPS_Selection_02")))) FX->SetVisibility(true);
    }

    USceneComponent* CommandSelectionEffect(AActor* Unit)
    {
        if (!IsValid(Unit)) return nullptr;
        if (auto* FX=Cast<USceneComponent>(ObjectValue(Unit,TEXT("PS_GPS_Selection_02")))) return FX;
        // SCS component names can survive even when their generated BP member
        // is unavailable. Match this one component; leave AMP/status FX alone.
        TArray<USceneComponent*> Components;
        Unit->GetComponents<USceneComponent>(Components);
        for (auto* Component:Components)
            if (IsValid(Component) && Component->GetFName()==TEXT("PS_GPS_Selection_02")) return Component;
        return nullptr;
    }

    TArray<UUserWidget*> WidgetArray(UObject* Object,FName Name)
    {
        TArray<UUserWidget*> Result;
        FArrayProperty* Array=CastField<FArrayProperty>(Property(Object,Name));
        FObjectPropertyBase* Inner=Array ? CastField<FObjectPropertyBase>(Array->Inner) : nullptr;
        if (!Inner) return Result;
        FScriptArrayHelper Helper(Array,Array->ContainerPtrToValuePtr<void>(Object));
        for (int32 I=0; I<Helper.Num(); ++I)
            Result.Add(Cast<UUserWidget>(Inner->GetObjectPropertyValue(Helper.GetRawPtr(I))));
        return Result;
    }

    UWidget* NamedWidget(UObject* Object,FName Name)
    {
        if (UWidget* Found=Cast<UWidget>(ObjectValue(Object,Name))) return Found;
        UUserWidget* OwnerWidget=Cast<UUserWidget>(Object);
        return OwnerWidget && OwnerWidget->WidgetTree ? OwnerWidget->WidgetTree->FindWidget(Name) : nullptr;
    }

    FText WidgetText(UObject* Object,FName Name)
    {
        UTextBlock* Label=Cast<UTextBlock>(NamedWidget(Object,Name));
        return Label ? Label->GetText() : FText::GetEmpty();
    }

    UUserWidget* ChildMenu(UObject* Root,FName Name)
    {
        if (UUserWidget* Result=Cast<UUserWidget>(ObjectValue(Root,Name))) return Result;
        UUserWidget* RootWidget=Cast<UUserWidget>(Root);
        return RootWidget && RootWidget->WidgetTree ? Cast<UUserWidget>(RootWidget->WidgetTree->FindWidget(Name)) : nullptr;
    }

    FText TableText(UDataTable* Table,FName ID,const FString& FieldName)
    {
        if (!Table || !Table->GetRowStruct()) return FText::GetEmpty();
        uint8* const* Row=Table->GetRowMap().Find(ID);
        if (!Row) return FText::GetEmpty();
        for (TFieldIterator<FProperty> It(Table->GetRowStruct()); It; ++It)
            if (FTextProperty* Field=CastField<FTextProperty>(*It))
                if (Field->GetName()==FieldName || Field->GetName().StartsWith(FieldName+TEXT("_")))
                    return Field->GetPropertyValue_InContainer(*Row);
        return FText::GetEmpty();
    }

    bool HasZeroMPCost(UDataTable* Table,FName ID)
    {
        if (!Table || !Table->GetRowStruct()) return false;
        uint8* const* Row=Table->GetRowMap().Find(ID);
        if (!Row) return false;
        for (TFieldIterator<FProperty> It(Table->GetRowStruct()); It; ++It)
            if (FIntProperty* Cost=CastField<FIntProperty>(*It))
                if (Cost->GetName()==TEXT("MPCost") || Cost->GetName().StartsWith(TEXT("MPCost_")))
                    return Cost->GetPropertyValue_InContainer(*Row)==0;
        return false;
    }

    // UE4 user-defined structs append a generated suffix to field names.
    FProperty* GeneratedStructField(const UStruct* Struct,const TCHAR* Name)
    {
        if (!Struct) return nullptr;
        const FString Prefix=FString(Name)+TEXT("_");
        const FName FieldName(Name);
        for (TFieldIterator<FProperty> It(Struct); It; ++It)
            if (It->GetFName()==FieldName || It->GetName().StartsWith(Prefix)) return *It;
        return nullptr;
    }

    // The outpost sends the party back into the field after a wipe. Leaving
    // everyone at zero would start the next fight without a living unit.
    void RecoverOutpostParty(APlayerController* Player, TMap<FName,int32>* Entry=nullptr, bool Capture=false)
    {
        auto* Roster=CastField<FMapProperty>(Property(Player,TEXT("PlayerUnitDataID")));
        auto* Unit=Roster ? CastField<FStructProperty>(Roster->ValueProp) : nullptr;
        if (!Unit || !CastField<FNameProperty>(Roster->KeyProp)) return;
        auto* Health=CastField<FIntProperty>(GeneratedStructField(Unit->Struct,TEXT("currentHP")));
        if (!Health) return;
        FScriptMapHelper Rows(Roster,Roster->ContainerPtrToValuePtr<void>(Player));
        for (FName ID:Names(Player,TEXT("ActivePartyCharacterIDs")))
        {
            if (ID.IsNone()) continue;
            void* Row=Rows.FindValueFromHash(&ID);
            if (!Row) continue;
            const int32 HP=Health->GetPropertyValue_InContainer(Row);
            if (Capture && Entry) Entry->Add(ID,HP);
            else if (Entry && Entry->Contains(ID)) Health->SetPropertyValue_InContainer(Row,(*Entry)[ID]);
            else if (HP<=0) Health->SetPropertyValue_InContainer(Row,1);
        }
    }

    struct FHUDTableRow
    {
        UDataTable* Table;
        const uint8* Data;
        FName ID;
        FHUDTableRow(UDataTable* InTable,FName RowID) : Table(InTable), Data(nullptr), ID(RowID)
        {
            if (IsValid(Table))
                if (uint8* const* Row=Table->GetRowMap().Find(ID)) Data=*Row;
        }
        FProperty* Find(const TCHAR* Name) const
        {
            return Data ? GeneratedStructField(Table->GetRowStruct(),Name) : nullptr;
        }
        int32 Int(const TCHAR* Name,int32 Default=INDEX_NONE) const
        {
            FProperty* Field=Find(Name);
            if (auto* Enum=CastField<FEnumProperty>(Field))
                return static_cast<int32>(Enum->GetUnderlyingProperty()->GetSignedIntPropertyValue(Enum->ContainerPtrToValuePtr<void>(Data)));
            if (auto* Byte=CastField<FByteProperty>(Field)) return Byte->GetPropertyValue_InContainer(Data);
            if (auto* Integer=CastField<FIntProperty>(Field)) return Integer->GetPropertyValue_InContainer(Data);
            return Default;
        }
        UClass* Class(const TCHAR* Name) const
        {
            if (auto* Field=CastField<FClassProperty>(Find(Name)))
                return Cast<UClass>(Field->GetObjectPropertyValue_InContainer(Data));
            return nullptr;
        }
    };

    struct FHUDSkillAccess
    {
        TMap<FName,int32> Requirements;
        TSet<FName> EquippedMoves;
        int32 Level=INDEX_NONE;
        AActor* Unit=nullptr;
        bool bOverdrive=false;

        bool Allows(FName MoveID) const
        {
            if (MoveID.IsNone() || Level<0) return false;
            const int32* Required=Requirements.Find(MoveID);
            if (Required && Level>=*Required) return true;
            if (EquippedMoves.Contains(MoveID)) return true;
            return ReadTechMastery<FBoolProperty,bool>(Unit,MoveID,bOverdrive ?
                TEXT("IsOverdriveMastered") : TEXT("IsTechMastered"));
        }
    };

    FHUDSkillAccess ReadSkillAccess(AActor* Unit,UObject* RosterOwner,UDataTable* PartyTable,UDataTable* EquipmentTable,bool bOverdrive)
    {
        FHUDSkillAccess Access;
        Access.Unit=Unit;
        Access.bOverdrive=bOverdrive;
        const FName CharacterID=NameValue(Unit,TEXT("CharacterID"));
        const auto* Level=CastField<FIntProperty>(Property(Unit,TEXT("level")));
        if (!Level || CharacterID.IsNone()) return Access;

        const FHUDTableRow Character(PartyTable,CharacterID);
        auto* Unlocks=CastField<FMapProperty>(Character.Find(bOverdrive ? TEXT("Overdriveskills") : TEXT("Battleskills")));
        const auto* SkillKey=Unlocks ? CastField<FNameProperty>(Unlocks->KeyProp) : nullptr;
        const auto* RequiredLevel=Unlocks ? CastField<FIntProperty>(Unlocks->ValueProp) : nullptr;
        if (!SkillKey || !RequiredLevel) return Access;
        Access.Level=Level->GetPropertyValue_InContainer(Unit);
        FScriptMapHelper Learnset(Unlocks,Unlocks->ContainerPtrToValuePtr<void>(Character.Data));
        for (int32 Index=0; Index<Learnset.GetMaxIndex(); ++Index)
            if (Learnset.IsValidIndex(Index))
                Access.Requirements.Add(SkillKey->GetPropertyValue(Learnset.GetKeyPtr(Index)),
                    RequiredLevel->GetPropertyValue(Learnset.GetValuePtr(Index)));

        // Battle skills can also be used while the granting gear is equipped.
        auto* Roster=CastField<FMapProperty>(Property(RosterOwner,TEXT("PlayerUnitDataID")));
        const auto* CharacterKey=Roster ? CastField<FNameProperty>(Roster->KeyProp) : nullptr;
        auto* UnitData=Roster ? CastField<FStructProperty>(Roster->ValueProp) : nullptr;
        if (!CharacterKey || !UnitData || !UnitData->Struct) return Access;
        FScriptMapHelper RosterRows(Roster,Roster->ContainerPtrToValuePtr<void>(RosterOwner));
        for (int32 Index=0; Index<RosterRows.GetMaxIndex(); ++Index)
        {
            if (!RosterRows.IsValidIndex(Index) || CharacterKey->GetPropertyValue(RosterRows.GetKeyPtr(Index))!=CharacterID) continue;
            const void* Data=RosterRows.GetValuePtr(Index);
            static const TCHAR* Slots[]={TEXT("Weapon"),TEXT("Armor"),TEXT("Accessory"),TEXT("Helm"),TEXT("Boots"),TEXT("Accessory1")};
            for (const TCHAR* Slot:Slots)
            {
                const auto* ItemID=CastField<FNameProperty>(GeneratedStructField(UnitData->Struct,Slot));
                if (!ItemID) continue;
                const FName EquippedID=ItemID->GetPropertyValue_InContainer(Data);
                if (EquippedID.IsNone()) continue;
                const FHUDTableRow Equipment(EquipmentTable,EquippedID);
                auto* Skills=CastField<FArrayProperty>(Equipment.Find(bOverdrive ? TEXT("OverDriveSkillIDs") : TEXT("BattleSkillIDs")));
                const auto* SkillName=Skills ? CastField<FNameProperty>(Skills->Inner) : nullptr;
                if (!SkillName) continue;
                FScriptArrayHelper Grants(Skills,Skills->ContainerPtrToValuePtr<void>(Equipment.Data));
                for (int32 I=0; I<Grants.Num(); ++I)
                    Access.EquippedMoves.Add(SkillName->GetPropertyValue(Grants.GetRawPtr(I)));
            }
            break;
        }
        return Access;
    }

#if REDITUS_HUD_HAS_ATB
    struct FHUDActionTargets
    {
        TArray<AActor*> Units;
        AActor* Initial=nullptr;
        bool bGroup=false;
        FName Mode=NAME_None;
    };

    bool ProjectTargetScreenX(AActor* Unit,APlayerController* PlayerController,float& ScreenX)
    {
        if (!IsValid(Unit) || !IsValid(PlayerController)) return false;
        const auto Project=[PlayerController,&ScreenX](const FVector& Anchor)
        {
            FVector2D Position;
            if (!UGameplayStatics::ProjectWorldToScreen(PlayerController,Anchor,Position,false) ||
                !FMath::IsFinite(Position.X)) return false;
            ScreenX=Position.X;
            return true;
        };
        // Target the position the player sees. Pixel2D can be offset from the
        // actor origin by its component transform, pivot or animation bounds.
        auto* Visual=Cast<USceneComponent>(ObjectValue(Unit,TEXT("Pixel2D")));
        if (!IsValid(Visual)) Visual=Cast<USceneComponent>(ObjectValue(Unit,TEXT("SkeletalMesh")));
        if (IsValid(Visual))
        {
            if (auto* Primitive=Cast<UPrimitiveComponent>(Visual))
                if (Project(Primitive->Bounds.Origin)) return true;
            if (Project(Visual->GetComponentLocation())) return true;
        }
        return Project(Unit->GetActorLocation());
    }

    void OrderTargetsOnScreen(TArray<AActor*>& Units,APlayerController* PlayerController)
    {
        if (!IsValid(PlayerController) || Units.Num()<2) return;
        struct FProjectedUnit
        {
            AActor* Unit=nullptr;
            float ScreenX=0.f;
            int32 OriginalIndex=0;
        };
        TArray<FProjectedUnit> Projected;
        TArray<int32> ProjectedSlots;
        for (int32 Index=0; Index<Units.Num(); ++Index)
        {
            AActor* Unit=Units[Index];
            float ScreenX=0.f;
            // Keep only that actor's original slot while sorting known positions.
            if (!ProjectTargetScreenX(Unit,PlayerController,ScreenX)) continue;
            FProjectedUnit& Entry=Projected.AddDefaulted_GetRef();
            Entry.Unit=Unit; Entry.ScreenX=ScreenX; Entry.OriginalIndex=Index;
            ProjectedSlots.Add(Index);
        }
        Projected.Sort([](const FProjectedUnit& A,const FProjectedUnit& B)
        {
            return A.ScreenX<B.ScreenX || (A.ScreenX==B.ScreenX && A.OriginalIndex<B.OriginalIndex);
        });
        for (int32 Index=0; Index<ProjectedSlots.Num(); ++Index)
            Units[ProjectedSlots[Index]]=Projected[Index].Unit;
    }

    FHUDActionTargets ListTargets(AActor* Controller,AActor* Owner,EReditusHUDCommand Command,const FHUDTableRow& Row,
        const TArray<FReditusBattleHUDUnit>& Cards,APlayerController* PlayerController)
    {
        FHUDActionTargets Result;
        UObject* Battle=ObjectValue(Controller,TEXT("currentBattle"));
        const TArray<AActor*> Enemies=Actors(Battle,TEXT("enemyUnits"));
        if (Command==EReditusHUDCommand::Hack)
        {
            const UObject* RosterOwner=ReditusHackTargeting::PlayerController(Controller);
            Result.Mode=ReditusHackTargeting::TargetMode();
            for (AActor* Enemy:Enemies)
                if (ReditusHackTargeting::CanChooseTarget(Enemy,RosterOwner)) Result.Units.Add(Enemy);
            OrderTargetsOnScreen(Result.Units,PlayerController);
            if (Result.Units.Num()>0) Result.Initial=Result.Units[0];
            return Result;
        }
        TArray<AActor*> Allies;
        for (const auto& Card:Cards) if (IsValid(Card.Unit)) Allies.AddUnique(Card.Unit);
        for (AActor* Unit:Actors(Battle,TEXT("playerUnits"))) Allies.AddUnique(Unit);
        const bool bItem=Command==EReditusHUDCommand::Items;
        // Enum values from E_UnitFilter, E_TargetScope, and E_SkillType in the project dump.
        int32 Scope=Row.Int(TEXT("TargetScope"));
        int32 Filter=Row.Int(TEXT("UnitFilter"));
        int32 SkillType=Row.Int(TEXT("SkillType"));
        if (Command==EReditusHUDCommand::Overdrive && (SkillType==0 || SkillType==4))
        {
            // The shipped rows misdescribe these two legacy Blueprints. Both
            // damage loops walk enemyUnits; keep the preview on that same roster.
            const auto* Legacy=Row.Class(TEXT("LegacySkill"));
            if (Legacy && ((SkillType==4 && Legacy->GetFName()==TEXT("BP_OdinUltimaOverdrive_C")) ||
                (SkillType==0 && Legacy->GetFName()==TEXT("BP_AirloftAoeFireOverdrive_C")))) SkillType=2;
        }
        if (bItem)
        {
            UClass* ItemClass=Row.Class(TEXT("UsableItemLegacyLaunch"));
            if (!ItemClass) return Result; // The Blueprint executor needs a usable item class.
            UObject* Defaults=ItemClass->GetDefaultObject();
            const int32 LegacyFilter=static_cast<int32>(Number(Defaults,TEXT("unitFilter"),INDEX_NONE));
            // The existing executor checks the legacy filter on the spawned item.
            if (LegacyFilter==2 || Scope<=0) Filter=LegacyFilter;
            SkillType=static_cast<int32>(Number(Defaults,TEXT("skillType"),INDEX_NONE));
            if (Filter==2 && Scope<=0) Scope=3; // Revive picks a KO ally.
        }
        if (bItem && Filter==2 && IsValid(Controller))
        {
            // Death removes KO actors from playerUnits/ATB. Phoenix Down keeps
            // the corpse until revival completes, and still expects that actor.
            // Resolve only corpses belonging to this battle's authoritative ID map.
            const auto DeadIDs=DeadCharacterIDs(Battle);
            for (TActorIterator<AActor> It(Controller->GetWorld()); It; ++It)
                if (DeadIDs.Contains(NameValue(*It,TEXT("CharacterID"))) &&
                    ObjectValue(*It,TEXT("battleController"))==Controller)
                    Allies.AddUnique(*It);
        }
        if (!bItem || Scope<=0)
        {
            switch (SkillType)
            {
            case 0: Scope=2; break;
            case 1: Scope=3; break;
            case 2: Scope=1; break;
            case 3: Scope=4; break;
            case 4: Scope=5; break;
            default: return Result;
            }
            if (bItem && Filter==3 && Scope!=1 && Scope!=2) Scope=2;
        }
        Result.bGroup=Scope==1 || Scope==4 || Scope==5;
        if (Scope==3) Result.Mode=bItem && Filter==2 ? TEXT("SingleDeadAlly") : TEXT("SingleLivingAlly");
        else if (Scope==4 && !(bItem && Filter==2)) Result.Mode=TEXT("AllLivingAllies");
        const auto Append=[&](const TArray<AActor*>& Units,bool bEnemies)
        {
            for (AActor* Unit:Units)
            {
                if (!IsValid(Unit) || !Property(Unit,TEXT("currentHP"))) continue;
                const bool bDead=Number(Unit,TEXT("currentHP"))<=0.0 || Boolean(Unit,TEXT("IsDead?"));
                if (!bItem && bDead) continue;
                if (bItem && (Filter==2 ? (bEnemies || !bDead) : (bDead && (bEnemies || Filter!=0)))) continue;
                Result.Units.AddUnique(Unit);
            }
        };
        if (Scope==1 || Scope==2 || Scope==5) Append(Enemies,true);
        if (Scope==3 || Scope==4 || Scope==5)
        {
            // Also works when only the ready player's actor is available in the HUD.
            Allies.AddUnique(Owner);
            if (Scope==5)
            {
                OrderTargetsOnScreen(Allies,PlayerController);
                Append(Allies,false);
            }
            else
            {
                // Filter first: an excluded KO/off-camera unit is not a target
                // and cannot decide the living party's navigation order.
                Append(Allies,false);
                OrderTargetsOnScreen(Result.Units,PlayerController);
            }
        }
        if (Result.Units.Num()>0)
            Result.Initial=!Result.bGroup && Scope==3 && Result.Units.Contains(Owner) ? Owner : Result.Units[0];
        return Result;
    }

#if WITH_DEV_AUTOMATION_TESTS
    IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusEnemyOverdriveWarningTest,"Reditus.Presentation.EnemyOverdriveWarning",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    bool FReditusEnemyOverdriveWarningTest::RunTest(const FString&)
    {
        auto* World=UWorld::CreateWorld(EWorldType::Game,false);
        if (!TestNotNull(TEXT("Enemy HUD world"),World)) return false;
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
        auto Spawn=[&](const FString& ClassName,const TCHAR* EnemyTitle)->AActor*
        {
            const FString Path=TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/EnemyUnits/BanditCaveEnemyUnits/")+ClassName+TEXT(".")+ClassName+TEXT("_C");
            auto* Class=LoadClass<AActor>(nullptr,*Path);
            if (!Class) return nullptr;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            AActor* Unit=World->SpawnActor<AActor>(Class,FTransform::Identity,Params);
            auto* HP=CastField<FIntProperty>(Property(Unit,TEXT("currentHP")));
            auto* AMP=CastField<FIntProperty>(Property(Unit,TEXT("TotalAmpPoints")));
            auto* Name=CastField<FTextProperty>(Property(Unit,TEXT("title")));
            if (!HP || !AMP || !Name) return nullptr;
            HP->SetPropertyValue_InContainer(Unit,100);
            AMP->SetPropertyValue_InContainer(Unit,0);
            Name->SetPropertyValue_InContainer(Unit,FText::FromString(EnemyTitle));
            SetBoolValue(Unit,TEXT("CanEnterOverdrive"),true);
            SetBoolValue(Unit,TEXT("OverdriveEntered"),false);
            return Unit;
        };
        auto* First=Spawn(TEXT("BP_MacyEnemyUnit"),TEXT("Macy"));
        auto* Second=Spawn(TEXT("BP_Cerebus"),TEXT("Cerebus"));
        if (!TestTrue(TEXT("Spawned two different enemy classes"),First && Second)) return false;
        const TArray<AActor*> Enemies={First,Second};
        TestTrue(TEXT("No warning before charge"),EnemyOverdriveWarning(Enemies,nullptr).IsEmpty());
        SetBoolValue(First,TEXT("OverdriveEntered"),true);
        const FText Single=EnemyOverdriveWarning(Enemies,nullptr);
        TestTrue(TEXT("Ready at zero AMP before any action is queued"),Single.ToString().Contains(TEXT("Macy")));
        TestTrue(TEXT("Preparation replaces the ready label"),EnemyOverdriveWarning(Enemies,First).IsEmpty());
        SetBoolValue(Second,TEXT("OverdriveEntered"),true);
        const FString Both=EnemyOverdriveWarning(Enemies,nullptr).ToString();
        TestTrue(TEXT("Simultaneous full gauges share a warning"),Both.Contains(TEXT("Macy")) && Both.Contains(TEXT("Cerebus")));
        TestTrue(TEXT("The other ready enemy stays visible"),EnemyOverdriveWarning(Enemies,Second).EqualTo(Single));
        SetBoolValue(First,TEXT("OverdriveEntered"),false);
        SetBoolValue(Second,TEXT("IsDead?"),true);
        TestTrue(TEXT("Spent and defeated units clear"),EnemyOverdriveWarning(Enemies,nullptr).IsEmpty());
        SetBoolValue(First,TEXT("OverdriveEntered"),true);
        TestTrue(TEXT("Charging again restores the warning"),EnemyOverdriveWarning(Enemies,nullptr).EqualTo(Single));
        return !HasAnyErrors();
    }

    IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusRevivalTargetsTest,"Reditus.Items.RevivalTargets",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    bool FReditusRevivalTargetsTest::RunTest(const FString&)
    {
        auto* World=UWorld::CreateWorld(EWorldType::Game,false);
        if (!TestNotNull(TEXT("Revival target fixture"),World)) return false;
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
        auto* ControllerClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_BattleController.BP_BattleController_C"));
        auto* BattleClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Battle/BP_InteractionBattle.BP_InteractionBattle_C"));
        auto* UnitClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
        if (!TestTrue(TEXT("Real legacy classes"),ControllerClass && BattleClass && UnitClass)) return false;
        FActorSpawnParameters Params; Params.bDeferConstruction=true;
        auto* Controller=World->SpawnActor<AActor>(ControllerClass,FTransform::Identity,Params);
        auto* OtherController=World->SpawnActor<AActor>(ControllerClass,FTransform::Identity,Params);
        auto* Battle=World->SpawnActor<AActor>(BattleClass,FTransform::Identity,Params);
        auto* Corpse=World->SpawnActor<AActor>(UnitClass,FTransform::Identity,Params);
        auto* ForeignCorpse=World->SpawnActor<AActor>(UnitClass,FTransform::Identity,Params);
        auto* Living=World->SpawnActor<AActor>(UnitClass,FTransform::Identity,Params);
        if (!TestTrue(TEXT("Deferred fixture actors"),Controller && OtherController && Battle && Corpse && ForeignCorpse && Living)) return false;
        SetObjectValue(Controller,TEXT("currentBattle"),Battle);
        for (auto* Unit:{Corpse,ForeignCorpse,Living})
        {
            auto* ID=CastField<FNameProperty>(Property(Unit,TEXT("CharacterID")));
            auto* HP=CastField<FIntProperty>(Property(Unit,TEXT("currentHP")));
            if (!TestTrue(TEXT("ID/HP fields"),ID && HP)) return false;
            ID->SetPropertyValue_InContainer(Unit,TEXT("Caeser"));
            HP->SetPropertyValue_InContainer(Unit,Unit==Living ? 100 : 0);
            SetObjectValue(Unit,TEXT("battleController"),Unit==ForeignCorpse ? OtherController : Controller);
            SetBoolValue(Unit,TEXT("IsDead?"),Unit!=Living);
        }
        auto* Map=CastField<FMapProperty>(Property(Battle,TEXT("DeadCharactersByID")));
        if (!TestNotNull(TEXT("Authoritative KO roster"),Map)) return false;
        FScriptMapHelper Dead(Map,Map->ContainerPtrToValuePtr<void>(Battle));
        const FName ID(TEXT("Caeser")); const FTransform Spawn=FTransform::Identity;
        Dead.AddPair(&ID,&Spawn);
        auto* Table=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems"));
        const FHUDTableRow Row(Table,TEXT("PheonixDown"));
        if (!TestNotNull(TEXT("Existing Phoenix Down row"),Row.Data)) return false;
        const TArray<FReditusBattleHUDUnit> NoCards;
        auto Result=ListTargets(Controller,Living,EReditusHUDCommand::Items,Row,NoCards,nullptr);
        TestEqual(TEXT("KO corpse removed from active arrays remains revivable"),Result.Initial,Corpse);
        TestEqual(TEXT("Living and other-battle actors never enter the revival list"),Result.Units.Num(),1);
        Dead.RemovePair(&ID);
        Result=ListTargets(Controller,Living,EReditusHUDCommand::Items,Row,NoCards,nullptr);
        TestEqual(TEXT("A corpse absent from the KO roster cannot be revived"),Result.Units.Num(),0);
        return true;
    }
#endif

    using ReditusSkillRequirements::MissingRangedWeapon;

    bool CanUseATBListEntry(AActor* Unit,EReditusHUDCommand Command,const FHUDTableRow& Row,
        const FText* PartnerMessage=nullptr)
    {
        if (!IsValid(Unit) || Boolean(Unit,TEXT("isStun")) || Boolean(Unit,TEXT("Staggered")) || Boolean(Unit,TEXT("IsSleeping"))) return false;
        if (!Row.Data) return false;
        if (Command==EReditusHUDCommand::Items)
        {
            const FBoolProperty* ExploreOnly=CastField<FBoolProperty>(Row.Find(TEXT("ExploreOnly")));
            return !ExploreOnly || !ExploreOnly->GetPropertyValue_InContainer(Row.Data);
        }
        if (Command==EReditusHUDCommand::Overdrive)
        {
            if (!Boolean(Unit,TEXT("CanEnterOverdrive")) || !Boolean(Unit,TEXT("OverdriveEntered"))) return false;
            const auto Requirement=PartnerMessage ? *PartnerMessage : OverdrivePartnerMessage(Unit,Row.ID);
            if (!Requirement.IsEmpty()) return false;
        }
        if (MissingRangedWeapon(Unit,Row.ID)) return false;
        const int32 Cost=Row.Int(TEXT("MPCost"));
        return Cost>=0 && Number(Unit,TEXT("currentMP"),-1)>=Cost;
    }

#if WITH_DEV_AUTOMATION_TESTS
    IMPLEMENT_SIMPLE_AUTOMATION_TEST(FReditusSaltShotTest,"Reditus.Equipment.SaltShot",
        EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
    bool FReditusSaltShotTest::RunTest(const FString&)
    {
        auto* UnitClass=LoadClass<AActor>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/Units/PlayerUnits/BP_PlayerUnitBase.BP_PlayerUnitBase_C"));
        auto* Skills=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
        const FHUDTableRow Salt(Skills,TEXT("SaltBulletSkill"));
        if (!TestTrue(TEXT("Load the shared player class and Salt Shot"),UnitClass && Salt.Data)) return false;
        auto* World=UWorld::CreateWorld(EWorldType::Game,false);
        if (!TestNotNull(TEXT("Test world"),World)) return false;
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
        ON_SCOPE_EXIT { World->DestroyWorld(false); GEngine->DestroyWorldContext(World); };
        FActorSpawnParameters Spawn;
        Spawn.bDeferConstruction=true;
        auto* Unit=World->SpawnActor<AActor>(UnitClass,FTransform::Identity,Spawn);
        if (!TestNotNull(TEXT("Battle unit"),Unit)) return false;
        auto* Ranged=FindFProperty<FBoolProperty>(UnitClass,TEXT("IsRangedUnit"));
        auto* MP=FindFProperty<FIntProperty>(UnitClass,TEXT("currentMP"));
        auto* Animation=FindFProperty<FByteProperty>(UnitClass,TEXT("AttackAnimation"));
        if (!TestTrue(TEXT("Equipment and mana fields"),Ranged && MP && Animation)) return false;
        MP->SetPropertyValue_InContainer(Unit,50);
        Ranged->SetPropertyValue_InContainer(Unit,false);
        Animation->SetPropertyValue_InContainer(Unit,0);
        auto Allowed=[&](){return CanUseATBListEntry(Unit,EReditusHUDCommand::Tech,Salt);};
        TestFalse(TEXT("No rifle at the wreck"),Allowed());
        TestFalse(TEXT("Unrelated skills retain their own rules"),MissingRangedWeapon(Unit,TEXT("Analyze")));
        Ranged->SetPropertyValue_InContainer(Unit,true);
        TestTrue(TEXT("Ranged equipment enables Salt Shot"),Allowed());
        Ranged->SetPropertyValue_InContainer(Unit,false);
        Animation->SetPropertyValue_InContainer(Unit,2);
        TestTrue(TEXT("Ranged animation also qualifies"),Allowed());
        MP->SetPropertyValue_InContainer(Unit,0);
        TestFalse(TEXT("The usual MP check still applies"),Allowed());
        return true;
    }
#endif

    int32 LiveItemCount(UObject* PlayerController,FName ID,int32 Fallback)
    {
        FMapProperty* Map=CastField<FMapProperty>(Property(PlayerController,TEXT("usableItems")));
        const auto* Key=Map ? CastField<FNameProperty>(Map->KeyProp) : nullptr;
        const auto* Quantity=Map ? CastField<FIntProperty>(Map->ValueProp) : nullptr;
        if (!Key || !Quantity) return Fallback;
        FScriptMapHelper Items(Map,Map->ContainerPtrToValuePtr<void>(PlayerController));
        for (int32 Index=0; Index<Items.GetMaxIndex(); ++Index)
            if (Items.IsValidIndex(Index) && Key->GetPropertyValue(Items.GetKeyPtr(Index))==ID)
                return FMath::Max(0,Quantity->GetPropertyValue(Items.GetValuePtr(Index)));
        return 0;
    }

    int32 SavedReserveHP(UObject* RosterController,FName CharacterID)
    {
        const auto* Roster=CastField<FMapProperty>(Property(RosterController,TEXT("PlayerUnitDataID")));
        const auto* CharacterKey=Roster ? CastField<FNameProperty>(Roster->KeyProp) : nullptr;
        const auto* UnitData=Roster ? CastField<FStructProperty>(Roster->ValueProp) : nullptr;
        const auto* Health=UnitData ? CastField<FIntProperty>(GeneratedStructField(UnitData->Struct,TEXT("currentHP"))) : nullptr;
        if (!CharacterKey || !Health) return INDEX_NONE;

        FScriptMapHelper SavedUnits(Roster,Roster->ContainerPtrToValuePtr<void>(RosterController));
        for (int32 SavedIndex=0; SavedIndex<SavedUnits.GetMaxIndex(); ++SavedIndex)
            if (SavedUnits.IsValidIndex(SavedIndex) && CharacterKey->GetPropertyValue(SavedUnits.GetKeyPtr(SavedIndex))==CharacterID)
                return FMath::Max(0,Health->GetPropertyValue_InContainer(SavedUnits.GetValuePtr(SavedIndex)));
        return INDEX_NONE;
    }

    AActor* SwapBattleReserve(AActor* BattleController,AActor* OutgoingUnit,FName IncomingID)
    {
        if (!IsValid(BattleController) || !IsValid(OutgoingUnit)) return nullptr;
        UFunction* SwapEvent=BattleController->FindFunction(TEXT("UnitSwitchedHandler"));
        const auto* Choice=SwapEvent ? FindFProperty<FNameProperty>(SwapEvent,TEXT("UnitToSwitch")) : nullptr;
        if (!Choice || SwapEvent->NumParms!=1 || !Choice->HasAnyPropertyFlags(CPF_Parm) ||
            Choice->HasAnyPropertyFlags(CPF_OutParm|CPF_ReturnParm)) return nullptr;

        const FName OutgoingField(TEXT("Unit To Destroy"));
        if (!SetObjectValue(BattleController,OutgoingField,OutgoingUnit)) return nullptr;
        if (UReditusPartyRosterView::CanEnterBattleFromReserve(BattleController,IncomingID))
        {
            FStructOnScope Parameters(SwapEvent);
            Choice->SetPropertyValue_InContainer(Parameters.GetStructMemory(),IncomingID);
            BattleController->ProcessEvent(SwapEvent,Parameters.GetStructMemory());
        }
        if (ObjectValue(BattleController,OutgoingField)==OutgoingUnit)
            SetObjectValue(BattleController,OutgoingField,nullptr);

        const auto Combatants=Actors(ObjectValue(BattleController,TEXT("currentBattle")),TEXT("playerUnits"));
        if (!Combatants.Contains(OutgoingUnit))
            for (AActor* Combatant:Combatants)
                if (NameValue(Combatant,TEXT("CharacterID"))==IncomingID) return Combatant;
        return nullptr;
    }
#endif

    UObject* TableThumbnail(UDataTable* Table,FName ID,const TCHAR* ImageFieldName=TEXT("Thumbnail"))
    {
        if (!IsValid(Table) || !Table->GetRowStruct()) return nullptr;
        uint8* const* Row=Table->GetRowMap().Find(ID);
        if (!Row) return nullptr;
        const FString FieldPrefix=FString(ImageFieldName)+TEXT("_");
        for (TFieldIterator<FProperty> It(Table->GetRowStruct()); It; ++It)
        {
            FStructProperty* ImageField=CastField<FStructProperty>(*It);
            if (!ImageField || !ImageField->Struct ||
                !(ImageField->GetName()==ImageFieldName || ImageField->GetName().StartsWith(FieldPrefix))) continue;
            const void* ImageData=ImageField->ContainerPtrToValuePtr<void>(*Row);
            UObject* Texture=nullptr;
            UObject* Sprite=nullptr;
            for (TFieldIterator<FProperty> AssetIt(ImageField->Struct); AssetIt; ++AssetIt)
            {
                FObjectPropertyBase* Asset=CastField<FObjectPropertyBase>(*AssetIt);
                if (!Asset) continue;
                UObject* Resource=Asset->GetObjectPropertyValue_InContainer(ImageData);
                if (!IsValid(Resource)) continue;
                const FString FieldName=Asset->GetName();
                if ((FieldName==TEXT("thumbnail") || FieldName.StartsWith(TEXT("thumbnail_"))) && Cast<UTexture2D>(Resource)) Texture=Resource;
                else if ((FieldName==TEXT("Spritethumbnail") || FieldName.StartsWith(TEXT("Spritethumbnail_"))) && Cast<UPaperSprite>(Resource)) Sprite=Resource;
            }
            // Match the legacy skill-row preference: texture when supplied, then sprite.
            return Texture ? Texture : Sprite;
        }
        return nullptr;
    }

    FSlateBrush ThumbnailBrush(UObject* Resource)
    {
        FSlateBrush Result;
        if (IsValid(Resource))
        {
            Result.DrawAs=ESlateBrushDrawType::Image;
            Result.ImageSize=FVector2D(26.f,26.f);
            Result.SetResourceObject(Resource);
        }
        return Result;
    }

    bool ExecuteInputAction(AActor* Actor,FName Action,FKey Key,bool bSingleBinding=false)
    {
        if (!IsValid(Actor)) return false;
        TArray<UInputComponent*> Components;
        Actor->GetComponents<UInputComponent>(Components);
        // The attacker's own binding stays usable after another actor takes
        // the player-controller input stack. Prefer it for a single press.
        if (bSingleBinding)
            if (auto* Primary=Cast<UInputComponent>(ObjectValue(Actor,TEXT("InputComponent"))))
            {
                Components.Remove(Primary);
                Components.Insert(Primary,0);
            }
        // Copy delegates first: a Blueprint callback can change input components.
        TArray<FInputActionUnifiedDelegate> Delegates;
        for (UInputComponent* Input : Components)
        {
            if (!IsValid(Input)) continue;
            for (int32 I=0; I<Input->GetNumActionBindings(); ++I)
            {
                const FInputActionBinding& Binding=Input->GetActionBinding(I);
                if (Binding.GetActionName()==Action && Binding.KeyEvent==IE_Pressed && Binding.ActionDelegate.IsBound())
                {
                    Delegates.Add(Binding.ActionDelegate);
                    if (bSingleBinding) break;
                }
            }
            if (bSingleBinding && Delegates.Num()>0) break;
        }
        for (FInputActionUnifiedDelegate& Delegate : Delegates) Delegate.Execute(Key);
        return Delegates.Num()>0;
    }
}

#include "ReditusAnalyzePrivate.h"
#if REDITUS_HUD_HAS_ATB
#include "ReditusHackNegotiationPrivate.h"
#endif

UReditusBattleHUDPresenterComponent::UReditusBattleHUDPresenterComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=0.f;
    WidgetClass=UReditusBattleHUDWidget::StaticClass();
    // Description tables contain gameplay Blueprint class references. Do not
    // load them from the native class default object during module startup.
    // BeginNativeMenu resolves the relevant table during an actual battle.
}

UReditusBattleHUDWidget* UReditusBattleHUDPresenterComponent::CreateBattleHUD(APlayerController* PlayerController,int32 ZOrder)
{
    if (IsValid(HUD))
    {
        if (HUD->IsInViewport()) RevealBattleUnits(GetOwner());
        return HUD;
    }
    if (!IsValid(PlayerController) || !PlayerController->IsLocalController() || !WidgetClass || !GetWorld())
    {
        RevealBattleUnits(GetOwner());
        return nullptr;
    }
    Player=PlayerController;
    HUD=CreateWidget<UReditusBattleHUDWidget>(Player,WidgetClass);
    if (!HUD)
    {
        RevealBattleUnits(GetOwner());
        return nullptr;
    }
    HUD->CommandRouter.BindUObject(this,&UReditusBattleHUDPresenterComponent::HandleCommand);
    HUD->SetEscapePresenter(this);
    HUD->GameplayInputRouter.BindUObject(this,&UReditusBattleHUDPresenterComponent::ForwardGameplayInput);
    UE_LOG(LogReditusBattleHUD, Log, TEXT("Hack negotiation v3 loaded."));
    HUD->SelectionRouter.BindUObject(this,&UReditusBattleHUDPresenterComponent::SelectCommandUnit);
    HUD->OnSelectedUnitChanged.AddUniqueDynamic(this,&UReditusBattleHUDPresenterComponent::HandleSelection);
    HUD->OnInputDeviceChanged.AddUniqueDynamic(this,&UReditusBattleHUDPresenterComponent::HandleDevice);
    HUD->OnMenuEntryChosen.AddUniqueDynamic(this,&UReditusBattleHUDPresenterComponent::HandleNativeMenuChosen);
    HUD->OnMenuCancelled.AddUniqueDynamic(this,&UReditusBattleHUDPresenterComponent::HandleNativeMenuCancelled);
    HUD->SetInputDevice(Boolean(Player,TEXT("IsUsingKeyboard"),true) ? EReditusHUDInputDevice::KeyboardMouse : EReditusHUDInputDevice::Xbox);
    // Blueprint callers can still attach the returned widget in the same execution chain.
    // Let that finish, then attach only if nobody has done so.
    const TWeakObjectPtr<UReditusBattleHUDPresenterComponent> Presenter(this);
    const TWeakObjectPtr<UReditusBattleHUDWidget> Widget(HUD);
    GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateLambda([Presenter, Widget, ZOrder]()
    {
        auto* Owner = Presenter.Get();
        auto* Screen = Widget.Get();
        if (!Owner || !Screen || Owner->HUD != Screen) return;
        if (!Screen->IsInViewport() && !Screen->AddToPlayerScreen(ZOrder))
        {
            Owner->DestroyBattleHUD();
            return;
        }
        RevealBattleUnits(Owner->GetOwner());
        if (Owner->bSetGameAndUIInputMode && IsValid(Owner->Player) && Screen->IsVisible())
        {
            FInputModeGameAndUI Mode;
            Mode.SetWidgetToFocus(Screen->TakeWidget());
            Mode.SetHideCursorDuringCapture(false);
            Owner->Player->SetInputMode(Mode);
        }
        Owner->RefreshBattleHUD();
    }));
    ApplyCombatInputProfile();
    // The legacy Blueprint finishes resetting its end flag after this call.
    // Leave the first refresh to the next-tick callback in that case.
    auto* Opening=Cast<AActor>(ObjectValue(GetOwner(),TEXT("currentBattle")));
    if (!IsValid(Opening) || !Opening->ActorHasTag(TEXT("RC_HisHissness")) || !Boolean(GetOwner(),TEXT("isBattleOver")))
        RefreshBattleHUD();
    return HUD;
}

void UReditusBattleHUDPresenterComponent::DestroyBattleHUD()
{
    CancelEscapeAttempt();
#if REDITUS_HUD_HAS_ATB
    EndHackScene(this, Player, false, false);
#endif
    RevealBattleUnits(GetOwner());
    SynchronizeCommandSelectionEffects(nullptr);
    RestoreCombatInputProfile();
    ClearATBListTargeting();
    ClearEnemyMenuSlowdown();
    OpenLegacyMenuWindows.Reset();
    RestoreLegacyEnemyComponents();
    ReleaseAggroIndicators();
    ExplicitEnemyTarget.Reset();
    bShowingEnemyATBAnnouncement=false;
    ClearNativeMenu();
    for (int32 I=0; I<SuppressedMenuWidgets.Num(); ++I)
        if (IsValid(SuppressedMenuWidgets[I]) && SuppressedMenuVisibility.IsValidIndex(I))
        {
            SuppressedMenuWidgets[I]->SetVisibility(SuppressedMenuVisibility[I]);
            if (SuppressedMenuOpacity.IsValidIndex(I)) SuppressedMenuWidgets[I]->SetRenderOpacity(SuppressedMenuOpacity[I]);
        }
    SuppressedMenuWidgets.Reset();
    SuppressedMenuVisibility.Reset();
    SuppressedMenuOpacity.Reset();
    ReleaseLegacyMenuRoot();
    if (IsValid(HUD))
    {
        HUD->CommandRouter.Unbind();
        HUD->GameplayInputRouter.Unbind();
        HUD->RemoveFromParent();
    }
    HUD=nullptr;
    DisplaySlots.Reset();
    PreviousLegacyUnit.Reset();
    LastTurnCueCycles.Reset();
    for (int32 I=0; I<HiddenLegacyWidgets.Num(); ++I)
        if (IsValid(HiddenLegacyWidgets[I]) && PreviousLegacyVisibility.IsValidIndex(I))
            HiddenLegacyWidgets[I]->SetVisibility(PreviousLegacyVisibility[I]);
    HiddenLegacyWidgets.Reset();
    PreviousLegacyVisibility.Reset();
}

void UReditusBattleHUDPresenterComponent::ApplyCombatInputProfile()
{
    if (!bApplyCombatGamepadProfile || !HUD || !Player || !Player->PlayerInput || InputOverrides.Num()>0) return;
    UPlayerInput* Input=Player->PlayerInput;
    const auto Override=[this,Input](FName Action,FKey Key,bool AllDevices=false,FKey Keyboard=FKey(),FKey AlternateKeyboard=FKey()) {
        if (Action.IsNone()) return;
        FInputOverride Saved;
        Saved.Action=Action;
        Saved.Before=Input->GetKeysForAction(Action);
        Saved.Applied=Saved.Before;
        Saved.Applied.RemoveAll([AllDevices](const FInputActionKeyMapping& Mapping) { return AllDevices || Mapping.Key.IsGamepadKey(); });
        if (Key.IsValid()) Saved.Applied.AddUnique(FInputActionKeyMapping(Action,Key));
        if (Keyboard.IsValid()) Saved.Applied.AddUnique(FInputActionKeyMapping(Action,Keyboard));
        if (AlternateKeyboard.IsValid()) Saved.Applied.AddUnique(FInputActionKeyMapping(Action,AlternateKeyboard));
        for (const auto& Mapping : Saved.Before) Input->RemoveActionMapping(Mapping);
        for (const auto& Mapping : Saved.Applied) Input->AddActionMapping(Mapping);
        InputOverrides.Add(Saved);
    };
    Override(HUD->InputActions.Block,HUD->GamepadKeys.Block,true,HUD->KeyboardBlockKey);
    Override(HUD->InputActions.TimedAttack,HUD->GamepadKeys.Block,true,HUD->KeyboardBlockKey);
    Override(HUD->InputActions.DecreaseAmp,HUD->GamepadKeys.DecreaseAmp);
    Override(HUD->InputActions.IncreaseAmp,HUD->GamepadKeys.IncreaseAmp);
    // Chords are owned by the HUD. Remove the old unmodified Y party action.
    Override(HUD->InputActions.ChangeParty,FKey());
    Override(TEXT("MenuConfirm"),HUD->GamepadKeys.Bottom,true,HUD->KeyboardConfirmKey,HUD->KeyboardAlternateConfirmKey);
    Override(TEXT("MenuCancel"),HUD->GamepadBackKey,true,HUD->KeyboardBackKey);
    Input->ForceRebuildingKeyMaps(false);
}

void UReditusBattleHUDPresenterComponent::RestoreCombatInputProfile()
{
    if (Player && Player->PlayerInput)
    {
        UPlayerInput* Input=Player->PlayerInput;
        for (const FInputOverride& Saved : InputOverrides)
        {
            const TArray<FInputActionKeyMapping> Current=Input->GetKeysForAction(Saved.Action);
            bool Unchanged=Current.Num()==Saved.Applied.Num();
            for (const auto& Mapping : Current) Unchanged=Unchanged && Saved.Applied.Contains(Mapping);
            // A settings screen may have rebound the action during the battle.
            // Preserve that newer mapping rather than restoring an old snapshot.
            if (!Unchanged) continue;
            for (const auto& Mapping : Current) Input->RemoveActionMapping(Mapping);
            for (const auto& Mapping : Saved.Before) Input->AddActionMapping(Mapping);
        }
        Input->ForceRebuildingKeyMaps(false);
    }
    InputOverrides.Reset();
}

UUserWidget* UReditusBattleHUDPresenterComponent::FindLegacyMenu(AActor* Unit,EReditusHUDCommand Command) const
{
    const FName Field=Command==EReditusHUDCommand::Items ? TEXT("BP_ItemUseDialogue") :
        Command==EReditusHUDCommand::Overdrive ? TEXT("BP_OverdriveDialogue") : TEXT("BP_SkillUseDialogue");
    UObject* Roots[]={ObjectValue(GetOwner(),TEXT("battleUI")),ObjectValue(Unit,TEXT("battleUI"))};
    UUserWidget* First=nullptr;
    for (UObject* Root : Roots)
        if (UUserWidget* Found=ChildMenu(Root,Field))
        {
            if (ObjectValue(Found,TEXT("Player Unit Base"))==Unit) return Found;
            if (!First) First=Found;
        }
    return First;
}

bool UReditusBattleHUDPresenterComponent::EnsureLegacyMenuRoot(AActor* Unit)
{
    if (!Player || !GetWorld() || !GetWorld()->IsGameWorld()) return false;
    UUserWidget* Root=Cast<UUserWidget>(ObjectValue(GetOwner(),TEXT("battleUI")));
    if (!Root) Root=Cast<UUserWidget>(ObjectValue(Unit,TEXT("battleUI")));
    bool Created=false;
    if (!Root && bCreateMissingMenuSource && !bAttemptedLegacyRootCreation)
    {
        bAttemptedLegacyRootCreation=true;
        UClass* SourceClass=LoadClass<UUserWidget>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/BP_BattleUI.BP_BattleUI_C"));
        Root=SourceClass ? CreateWidget<UUserWidget>(Player,SourceClass) : nullptr;
        Created=Root!=nullptr;
    }
    if (!IsValid(Root)) return false;
    if (!AssignedLegacyRoot) AssignedLegacyRoot=Root;
    if (!ObjectValue(GetOwner(),TEXT("battleUI")))
    {
        if (!SetObjectValue(GetOwner(),TEXT("battleUI"),Root)) return false;
        bLinkedControllerRoot=true;
    }
    if (!ObjectValue(Root,TEXT("battleController"))) SetObjectValue(Root,TEXT("battleController"),GetOwner());
    if (!ObjectValue(Root,TEXT("currentBattle"))) SetObjectValue(Root,TEXT("currentBattle"),ObjectValue(GetOwner(),TEXT("currentBattle")));
    if (!ObjectValue(Root,TEXT("jRPGPlayerController"))) SetObjectValue(Root,TEXT("jRPGPlayerController"),Player);
    if (!ObjectValue(Unit,TEXT("battleUI")) && SetObjectValue(Unit,TEXT("battleUI"),Root)) LinkedLegacyRootUnits.AddUnique(Unit);
    const bool Hidden=Root->GetVisibility()==ESlateVisibility::Hidden || Root->GetVisibility()==ESlateVisibility::Collapsed;
    const bool Unattached=!Root->IsInViewport() && !Root->GetParent();
    if (!HostedLegacyRoot && (Created || Unattached || Hidden))
    {
        HostedLegacyRoot=Root;
        HostedRootVisibility=Root->GetVisibility();
        HostedRootOpacity=Root->GetRenderOpacity();
        bAddedLegacyRootToScreen=Unattached;
        Root->SetRenderOpacity(0.f);
        Root->SetVisibility(ESlateVisibility::HitTestInvisible);
        if (bAddedLegacyRootToScreen && !Root->AddToPlayerScreen(0)) { ReleaseLegacyMenuRoot(); return false; }
    }
    return true;
}

void UReditusBattleHUDPresenterComponent::ReleaseLegacyMenuRoot()
{
    if (IsValid(HostedLegacyRoot))
    {
        if (bAddedLegacyRootToScreen) HostedLegacyRoot->RemoveFromParent();
        HostedLegacyRoot->SetVisibility(HostedRootVisibility);
        HostedLegacyRoot->SetRenderOpacity(HostedRootOpacity);
    }
    if (bLinkedControllerRoot && ObjectValue(GetOwner(),TEXT("battleUI"))==AssignedLegacyRoot) SetObjectValue(GetOwner(),TEXT("battleUI"),nullptr);
    for (AActor* Unit : LinkedLegacyRootUnits)
        if (ObjectValue(Unit,TEXT("battleUI"))==AssignedLegacyRoot) SetObjectValue(Unit,TEXT("battleUI"),nullptr);
    HostedLegacyRoot=nullptr;
    AssignedLegacyRoot=nullptr;
    LinkedLegacyRootUnits.Reset();
    bAddedLegacyRootToScreen=false;
    bLinkedControllerRoot=false;
    bAttemptedLegacyRootCreation=false;
}

void UReditusBattleHUDPresenterComponent::RecoverMenuPreparation(AActor* Unit,EReditusHUDCommand Command)
{
    if (!bAwaitingNativeMenu || PendingMenuOwner!=Unit || PendingMenuCommand!=Command || !IsValid(Unit) || Boolean(Unit,TEXT("isInputBlocked"))) return;
    UUserWidget* Source=FindLegacyMenu(Unit,Command);
    const int32 Selection=static_cast<int32>(Number(Unit,TEXT("SelectType"),-1.0));
    if (Source && (ObjectValue(Source,TEXT("Player Unit Base"))!=Unit || Selection==3))
    {
        const FName Event=Command==EReditusHUDCommand::Items ? TEXT("ShowItemInventory") :
            Command==EReditusHUDCommand::Overdrive ? TEXT("ShowOverdrive") : TEXT("ShowSkills");
        if (CallUnitArgumentEvent(GetOwner(),Event,Unit))
        {
            UUserWidget* Prepared=FindLegacyMenu(Unit,Command);
            const int32 PreparedSelection=static_cast<int32>(Number(Unit,TEXT("SelectType"),-1.0));
            if (IsValid(Prepared) && ObjectValue(Prepared,TEXT("Player Unit Base"))==Unit &&
                CommandOwner(GetOwner())==Unit && !Boolean(Unit,TEXT("isInputBlocked")) &&
                (PreparedSelection==0 || PreparedSelection==3))
            {
                SetSelectionValue(Unit,0);
                CallNoArgumentEvent(Unit,TEXT("Reset Input"));
            }
        }
    }
}

void UReditusBattleHUDPresenterComponent::BeginNativeMenu(AActor* Unit,EReditusHUDCommand Command)
{
    if (!HUD || !IsValid(Unit) || !bUseNativeCommandLists || (Command!=EReditusHUDCommand::Tech && Command!=EReditusHUDCommand::Items && Command!=EReditusHUDCommand::Overdrive)) return;
    UWorld* BattleWorld=GetWorld();
    if (!BattleWorld || !BattleWorld->IsGameWorld()) return;
    PendingOriginalSelection=static_cast<int32>(Number(Unit,TEXT("SelectType"),-1.0));
    PendingMenuOwner=Unit;
    PendingMenuCommand=Command;
    bAwaitingNativeMenu=true;
    const FText OpeningTitle=FText::FromString(Command==EReditusHUDCommand::Items ? TEXT("ITEMS") : Command==EReditusHUDCommand::Overdrive ? TEXT("OVERDRIVE") : TEXT("SKILLS"));
    HUD->ShowListStatus(OpeningTitle,NSLOCTEXT("ReditusHUD","LoadingChoices","Loading available choices..."));
    EnsureLegacyMenuRoot(Unit);
    // Keep explicit table assignments; resolve the default only when opening
    // a game-time list, after the editor/plugin startup phases have completed.
    UDataTable*& DescriptionTable=Command==EReditusHUDCommand::Items ? ItemDescriptions : SkillDescriptions;
    if (!IsValid(DescriptionTable))
    {
        const TCHAR* DescriptionTablePath=Command==EReditusHUDCommand::Items ?
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems") :
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills");
        DescriptionTable=LoadObject<UDataTable>(nullptr,DescriptionTablePath);
        if (!DescriptionTable)
            UE_LOG(LogReditusBattleHUD,Warning,TEXT("HUD description table unavailable: %s. The list will keep its existing labels and command continuation."),DescriptionTablePath);
    }
    if (Command!=EReditusHUDCommand::Items)
    {
        if (!IsValid(PartyMemberSkillDefinitions))
            PartyMemberSkillDefinitions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers"));
        if (!IsValid(EquipmentSkillDefinitions))
            EquipmentSkillDefinitions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Equipment.DT_Equipment"));
    }
    PendingMenuDeadline=BattleWorld->GetRealTimeSeconds()+1.0;
}

void UReditusBattleHUDPresenterComponent::TryCaptureNativeMenu()
{
    if (!bAwaitingNativeMenu || !HUD) return;
    if (!IsValid(PendingMenuOwner)) { ClearNativeMenu(); HUD->CloseListMenu(); return; }
    if (CommandOwner(GetOwner())!=PendingMenuOwner || Number(PendingMenuOwner,TEXT("currentHP"))<=0.0)
    {
        ClearNativeMenu();
        HUD->CloseListMenu();
        return;
    }
    const FName Field=PendingMenuCommand==EReditusHUDCommand::Items ? TEXT("BP_ItemUseDialogue") :
        PendingMenuCommand==EReditusHUDCommand::Overdrive ? TEXT("BP_OverdriveDialogue") : TEXT("BP_SkillUseDialogue");
    UObject* MenuRoots[]={ObjectValue(GetOwner(),TEXT("battleUI")),ObjectValue(PendingMenuOwner,TEXT("battleUI"))};
    UUserWidget* Source=nullptr;
    UUserWidget* Candidate=nullptr;
    for (UObject* MenuRoot : MenuRoots)
    {
        UUserWidget* Found=ChildMenu(MenuRoot,Field);
        if (!IsValid(Found)) continue;
        Candidate=Found;
        if (ObjectValue(Candidate,TEXT("Player Unit Base"))==PendingMenuOwner) { Source=Candidate; break; }
    }
    if (!Source)
    {
        if (GetWorld() && GetWorld()->GetRealTimeSeconds()>PendingMenuDeadline)
        {
            bAwaitingNativeMenu=false;
            LastRouteStatus=FString::Printf(TEXT("Native list source unavailable: %s; requested owner=%s; candidate=%s; candidate owner=%s; controller battleUI=%s; unit battleUI=%s"),
                *Field.ToString(),*GetNameSafe(PendingMenuOwner),*GetNameSafe(Candidate),*GetNameSafe(ObjectValue(Candidate,TEXT("Player Unit Base"))),
                *GetNameSafe(MenuRoots[0]),*GetNameSafe(MenuRoots[1]));
            UE_LOG(LogReditusBattleHUD,Warning,TEXT("%s. Existing dialogue remains authoritative."),*LastRouteStatus);
            HUD->ShowListStatus(FText::FromString(PendingMenuCommand==EReditusHUDCommand::Items ? TEXT("ITEMS") : PendingMenuCommand==EReditusHUDCommand::Overdrive ? TEXT("OVERDRIVE") : TEXT("SKILLS")),
                NSLOCTEXT("ReditusHUD","ChoicesUnavailable","Choices could not be prepared. Press Back to return."));
        }
        return;
    }
    NativeMenuSource=Source;
    NativeMenuOwner=PendingMenuOwner;
    NativeMenuCommand=PendingMenuCommand;
    PendingMenuOwner=nullptr;
    bAwaitingNativeMenu=false;
    const int32 Existing=SuppressedMenuWidgets.IndexOfByKey(Source);
    if (Existing==INDEX_NONE)
    {
        SuppressedMenuWidgets.Add(Source);
        SuppressedMenuVisibility.Add(Source->GetVisibility());
        SuppressedMenuOpacity.Add(Source->GetRenderOpacity());
    }
    Source->SetVisibility(ESlateVisibility::HitTestInvisible);
    Source->SetRenderOpacity(0.f);
    RefreshNativeMenuEntries(true);
}

void UReditusBattleHUDPresenterComponent::RefreshNativeMenuEntries(bool bOpen)
{
#if REDITUS_HUD_HAS_ATB
    if (IsValid(HUD) && IsValid(NativeMenuOwner) && NativeMenuCommand==EReditusHUDCommand::ChangeParty)
    {
        auto* RosterController=ObjectValue(GetOwner(),TEXT("jRPGPlayerController"));
        NativeMenuIDs=UReditusPartyRosterView::GetReserveCharacterIDs(RosterController);
        const FText Heading=NSLOCTEXT("ReditusHUD","ReserveListHeading","RESERVE");
        if (!IsValid(RosterController))
        {
            HUD->ShowListStatus(Heading,NSLOCTEXT("ReditusHUD","ReserveRosterUnavailable","The party roster is unavailable."));
            return;
        }
        if (NativeMenuIDs.Num()==0)
        {
            HUD->ShowListStatus(Heading,NSLOCTEXT("ReditusHUD","NoReserveAllies","No allies in reserve."));
            return;
        }
        if (!IsValid(PartyMemberSkillDefinitions))
            PartyMemberSkillDefinitions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers"));

        FText OutgoingName=Title(NativeMenuOwner);
        if (OutgoingName.IsEmpty()) OutgoingName=FText::FromName(NameValue(NativeMenuOwner,TEXT("CharacterID")));
        const FText SwapDescription=FText::Format(NSLOCTEXT("ReditusHUD","ReserveSwapUsesTurn","Takes {0}'s place and spends their turn."),OutgoingName);
        TArray<FReditusBattleHUDMenuEntry> Reserves;
        for (FName ReserveID:NativeMenuIDs)
        {
            FReditusBattleHUDMenuEntry Entry;
            Entry.ID=ReserveID;
            Entry.Label=TableText(PartyMemberSkillDefinitions,ReserveID,TEXT("DisplayName"));
            if (Entry.Label.IsEmpty()) Entry.Label=FText::FromName(ReserveID);
            Entry.Icon=ThumbnailBrush(TableThumbnail(PartyMemberSkillDefinitions,ReserveID,TEXT("BattleImage")));
            const int32 ReserveHP=SavedReserveHP(RosterController,ReserveID);
            Entry.bEnabled=ReserveHP>0;
            Entry.Description=SwapDescription;
            if (!Entry.bEnabled)
            {
                Entry.Detail=ReserveHP==0 ? NSLOCTEXT("ReditusHUD","ReserveKnockedOut","KO") : FText::GetEmpty();
                Entry.Description=NSLOCTEXT("ReditusHUD","ReserveCannotJoinBattle","This ally cannot enter battle right now.");
            }
            Reserves.Add(MoveTemp(Entry));
        }
        HUD->ShowListMenu(Heading,Reserves);
        return;
    }
#endif
    if (!NativeMenuSource || !HUD) return;
    const bool Items=NativeMenuCommand==EReditusHUDCommand::Items;
    const bool Overdrive=NativeMenuCommand==EReditusHUDCommand::Overdrive;
    const FHUDSkillAccess SkillAccess=Items ? FHUDSkillAccess{} :
        ReadSkillAccess(NativeMenuOwner,Player,PartyMemberSkillDefinitions,EquipmentSkillDefinitions,Overdrive);
#if REDITUS_HUD_HAS_ATB
    const bool bUsingATB=RunningATB(GetOwner())!=nullptr;
#endif
    NativeMenuRows=WidgetArray(NativeMenuSource,Items ? TEXT("itemUIs") : TEXT("skillUIs"));
    NativeMenuIDs.Init(NAME_None,NativeMenuRows.Num());
    NativeMenuDataIDs.Init(NAME_None,NativeMenuRows.Num());
    TArray<FReditusBattleHUDMenuEntry> Entries;
    TSet<FName> Used;
    bool CopiedFonts=false;
    for (int32 I=0; I<NativeMenuRows.Num(); ++I)
    {
        UUserWidget* Row=NativeMenuRows[I];
        if (!IsValid(Row)) continue;
        const FName DataID=NameValue(Row,Items ? TEXT("item") : TEXT("skill"));
        if (DataID.IsNone() || (!Items && !SkillAccess.Allows(DataID))) continue;
        FReditusBattleHUDMenuEntry Entry;
        Entry.ID=DataID;
        if (Used.Contains(Entry.ID)) Entry.ID=FName(*FString::Printf(TEXT("HUDRow_%d"),I));
        Used.Add(Entry.ID);
        NativeMenuIDs[I]=Entry.ID;
        NativeMenuDataIDs[I]=DataID;
        UDataTable* DisplayTable=Items ? ItemDescriptions : SkillDescriptions;
        if (!Items && !Overdrive) Entry.Label=TableText(DisplayTable,DataID,TEXT("DisplayName"));
        if (Entry.Label.IsEmpty()) Entry.Label=WidgetText(Row,Items ? TEXT("ItemName") : TEXT("SkillName"));
        if (Entry.Label.IsEmpty()) Entry.Label=TableText(DisplayTable,DataID,TEXT("DisplayName"));
        if (Entry.Label.IsEmpty()) Entry.Label=FText::FromName(DataID);
        // Item quantity belongs to this row's item ID, never the inventory's entry count.
        int32 Quantity=Items ? FMath::Max(0,static_cast<int32>(Number(Row,TEXT("amount")))) : 0;
#if REDITUS_HUD_HAS_ATB
        if (bUsingATB && Items) Quantity=LiveItemCount(Player,DataID,Quantity);
#endif
        Entry.Detail=Items ? FText::Format(NSLOCTEXT("ReditusHUD","ItemQuantity","x{0}"),
            FText::AsNumber(Quantity)) : WidgetText(Row,TEXT("MPAmount"));
        if (!Items && HasZeroMPCost(DisplayTable,DataID)) Entry.Detail=FText::GetEmpty();
        Entry.Description=TableText(DisplayTable,DataID,TEXT("ShortDescription"));
        if (!Items)
        {
            const FText Mastery=ReadTechMastery<FTextProperty,FText>(NativeMenuOwner,DataID,Overdrive ?
                TEXT("DescribeEquippedOverdrive") : TEXT("DescribeEquippedTech"));
            if (!Mastery.IsEmpty())
            {
                Entry.Description=Entry.Description.IsEmpty() ? Mastery :
                    FText::Format(NSLOCTEXT("ReditusHUD","TechDescription","{0}\n{1}"),Entry.Description,Mastery);
            }
        }
        const FText PartnerMessage=Overdrive ? OverdrivePartnerMessage(NativeMenuOwner,DataID) : FText::GetEmpty();
        if (!PartnerMessage.IsEmpty())
        {
            Entry.Detail=NSLOCTEXT("ReditusHUD","OverdriveWaiting","WAIT");
            Entry.Description=Entry.Description.IsEmpty() ? PartnerMessage :
                FText::Format(NSLOCTEXT("ReditusHUD","OverdriveAvailability","{0}\n{1}"),PartnerMessage,Entry.Description);
        }
        if (UObject* ConfiguredIcon=Items ? nullptr : TableThumbnail(DisplayTable,DataID)) Entry.Icon=ThumbnailBrush(ConfiguredIcon);
        else if (UImage* RowIcon=Cast<UImage>(NamedWidget(Row,Items ? TEXT("ItemImage") : TEXT("SkillImage"))))
            Entry.Icon=RowIcon->Brush;
        if (!CopiedFonts)
        {
            UTextBlock* NameText=Cast<UTextBlock>(NamedWidget(Row,Items ? TEXT("ItemName") : TEXT("SkillName")));
            if (NameText)
            {
                HUD->CopyLegacyListFonts(NameText,Cast<UTextBlock>(NamedWidget(Row,Items ? TEXT("AmountText") : TEXT("MPAmount"))),
                    Cast<UTextBlock>(NamedWidget(NativeMenuSource,Items ? TEXT("ItemDescriptionText") : TEXT("SkillDescriptionText"))));
                CopiedFonts=true;
            }
        }
        Entry.bEnabled=PartnerMessage.IsEmpty() && Row->GetIsEnabled() && (!Items || Quantity>0);
        if (UWidget* Inner=Cast<UWidget>(ObjectValue(Row,Items ? TEXT("ItemButton") : TEXT("SkillButton"))))
            Entry.bEnabled=Entry.bEnabled && Inner->GetIsEnabled();
#if REDITUS_HUD_HAS_ATB
        if (bUsingATB)
        {
            Entry.bEnabled=Entry.bEnabled && CanUseATBListEntry(NativeMenuOwner,NativeMenuCommand,
                FHUDTableRow(DisplayTable,DataID),&PartnerMessage);
            if (!Items && !Entry.bEnabled && MissingRangedWeapon(NativeMenuOwner,DataID))
            {
                Entry.Detail=NSLOCTEXT("ReditusHUD","NeedsRifle","NO RIFLE");
                Entry.Description=NSLOCTEXT("ReditusHUD","SaltShotRequiresRifle","Equip a ranged weapon to use Salt Shot. Choose Attack or Defend this turn.");
            }
        }
#endif
        Entries.Add(Entry);
    }
    NativeMenuSource->SetVisibility(ESlateVisibility::HitTestInvisible);
    NativeMenuSource->SetRenderOpacity(0.f);
    if (bOpen)
    {
        LastRouteStatus=FString::Printf(TEXT("Opened %s for %s: %d generated rows, %d displayed entries"),
            Items ? TEXT("Items") : NativeMenuCommand==EReditusHUDCommand::Overdrive ? TEXT("Overdrive") : TEXT("Skills"),
            *GetNameSafe(NativeMenuOwner),NativeMenuRows.Num(),Entries.Num());
        if (bLogCommandRouting || Entries.Num()==0) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
        HUD->ShowListMenu(FText::FromString(Items ? TEXT("ITEMS") : NativeMenuCommand==EReditusHUDCommand::Overdrive ? TEXT("OVERDRIVE") : TEXT("SKILLS")),Entries);
    }
    else HUD->UpdateListEntries(Entries);
}

bool UReditusBattleHUDPresenterComponent::IsBattleMoveUnlocked(AActor* Unit,FName MoveID,bool bOverdrive) const
{
    return ReadSkillAccess(Unit,Player,PartyMemberSkillDefinitions,EquipmentSkillDefinitions,bOverdrive).Allows(MoveID);
}

bool UReditusBattleHUDPresenterComponent::IsTrainingBattle() const
{
    // The camp dummy and Bucket of Bolts reuse the same battle actor.
    const auto Opponents=Actors(ObjectValue(GetOwner(),TEXT("currentBattle")),TEXT("enemyUnits"));
    return Opponents.Num()==1 && Opponents[0]->GetClass()->GetFName()==TEXT("BP_BattleDummy_C");
}

bool UReditusBattleHUDPresenterComponent::IsNativeOnlyMenu() const
{
    return NativeMenuCommand==EReditusHUDCommand::ChangeParty || NativeMenuCommand==EReditusHUDCommand::Hack ||
        NativeMenuCommand==EReditusHUDCommand::Run;
}

bool UReditusBattleHUDPresenterComponent::OpenTrainingMenu(AActor* Unit)
{
    if (bRouting || !IsValid(Unit) || !IsValid(HUD) || HUD->IsMenuOpen() || HUD->IsTargetSelectionActive() ||
        CommandOwner(GetOwner())!=Unit || HUD->GetSelectedUnit()!=Unit || IsEscapeInputLocked() ||
        Boolean(GetOwner(),TEXT("isBattleOver"))) return false;

    FReditusBattleHUDMenuEntry Keep,End;
    Keep.ID=TEXT("KeepTraining");
    Keep.Label=NSLOCTEXT("ReditusHUD","KeepTraining","Keep Training");
    Keep.Description=NSLOCTEXT("ReditusHUD","KeepTrainingHelp","Continue practicing against the dummy.");
    End.ID=TEXT("EndTraining");
    End.Label=NSLOCTEXT("ReditusHUD","EndTraining","End Training");
    End.Description=NSLOCTEXT("ReditusHUD","EndTrainingHelp","Stop practicing and return to camp.");

    ClearNativeMenu();
    NativeMenuCommand=EReditusHUDCommand::Run;
    NativeMenuOwner=Unit;
    TrainingEncounter=Cast<AActor>(ObjectValue(GetOwner(),TEXT("currentBattle")));
    HUD->ShowListMenu(NSLOCTEXT("ReditusHUD","EndTrainingQuestion","END TRAINING?"),{Keep,End});
    return true;
}

void UReditusBattleHUDPresenterComponent::ChooseTrainingOption(AActor* Unit,FName EntryID)
{
    if (bRouting || !IsValid(HUD) || !HUD->IsNativeListOpen() || Unit!=NativeMenuOwner) return;
    AActor* Encounter=TrainingEncounter.Get();
    const bool bEnd=EntryID==TEXT("EndTraining") && IsValid(Encounter) &&
        ObjectValue(GetOwner(),TEXT("currentBattle"))==Encounter && !Boolean(GetOwner(),TEXT("isBattleOver")) &&
        IsTrainingBattle() && !IsRunBlocked() && CommandOwner(GetOwner())==Unit;
#if REDITUS_HUD_HAS_ATB
    if (bEnd)
        if (const auto* Clock=RunningATB(GetOwner()))
            if (Clock->IsActionLaneBusy())
            {
                HUD->ShowBattleNotice(NSLOCTEXT("ReditusHUD","TrainingBusy","Wait for the current move to finish, then confirm."),1.5f);
                return;
            }
#endif
    ClearNativeMenu();
    HUD->CloseListMenu();
    if (!bEnd) return;
    // Use the usual non-victory return to exploration. No action or escape challenge is submitted.
    BindLegacyBattleResult(Encounter,GetOwner());
    if (!CallNoArgumentEvent(Encounter,TEXT("Flee")))
        HUD->ShowBattleNotice(NSLOCTEXT("ReditusHUD","TrainingExitFailed","Could not end training. Try again."),2.f);
}

void UReditusBattleHUDPresenterComponent::ClearNativeMenu()
{
    TrainingEncounter.Reset();
    NativeMenuSource=nullptr;
    NativeMenuOwner=nullptr;
    PendingMenuOwner=nullptr;
    NativeMenuRows.Reset();
    NativeMenuIDs.Reset();
    NativeMenuDataIDs.Reset();
    bAwaitingNativeMenu=false;
    PendingOriginalSelection=-1;
}

void UReditusBattleHUDPresenterComponent::ClearATBListTargeting()
{
    TArray<TWeakObjectPtr<AActor>> Icons=MoveTemp(DraftIcons);
    DraftIcons.Reset();
    DraftOwner.Reset();
    DraftTarget.Reset();
    DraftActionID=NAME_None;
    DraftCycle=INDEX_NONE;
    bDraftActive=false;
    bDraftGroup=false;
    for (const auto& Icon:Icons) SetTargetIcon(Icon.Get(),false);
}

bool UReditusBattleHUDPresenterComponent::BeginATBListTargeting(AActor* Unit,FName ID,EReditusHUDCommand Command)
{
#if REDITUS_HUD_HAS_ATB
    const auto* ATB=RunningATB(GetOwner());
    if (!ATB || CommandOwner(GetOwner())!=Unit || Boolean(Unit,TEXT("isInputBlocked"))) return false;
    const FHUDTableRow Row(Command==EReditusHUDCommand::Items ? ItemDescriptions : SkillDescriptions,ID);
    if (!CanUseATBListEntry(Unit,Command,Row)) return false;
    const auto Targets=ListTargets(GetOwner(),Unit,Command,Row,DisplaySlots,Player);
    if (!IsValid(Targets.Initial)) return false;

    AActor* PreviousTarget=Cast<AActor>(ObjectValue(Unit,TEXT("currentTarget")));
    if (!SetObjectValue(Unit,TEXT("currentTarget"),Targets.Initial) || !SetSelectionValue(Unit,1))
    {
        if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("No valid battle targets for %s"),*ID.ToString());
        return false;
    }

    ClearATBListTargeting();
    if (PreviousTarget!=Targets.Initial) SetTargetIcon(PreviousTarget,false);
    // Some legacy menus display an ally marker before the native draft owns
    // the selection. Clear it before laying out the new set of markers.
    if (Command==EReditusHUDCommand::Overdrive) ClearPartyTargetIcons(ObjectValue(GetOwner(),TEXT("currentBattle")));
    bDraftActive=true;
    bDraftGroup=Targets.bGroup;
    bExplicitTarget=false;
    DraftOwner=Unit;
    DraftTarget=Targets.Initial;
    DraftCommand=Command;
    DraftActionID=ID;
    DraftCycle=ATB->GetUnitState(Unit).CycleToken;
    SetBoolValue(Unit,TEXT("TargetSet"),true);
    const int32 IconCount=Targets.bGroup ? Targets.Units.Num() : 1;
    for (int32 Index=0; Index<IconCount; ++Index)
    {
        AActor* IconTarget=Targets.bGroup ? Targets.Units[Index] : Targets.Initial;
        DraftIcons.Emplace(IconTarget);
        SetTargetIcon(IconTarget,true);
    }
    if (bLogCommandRouting && !Targets.Mode.IsNone())
        UE_LOG(LogReditusBattleHUD,Log,TEXT("Player target opened: action=%s caster=%s initial=%s eligible=%d"),
            *ID.ToString(),*GetNameSafe(Unit),*GetNameSafe(Targets.Initial),Targets.Units.Num());
    ClearNativeMenu();
    HUD->CloseListMenu();
    RefreshBattleHUD();
    return true;
#else
    return false;
#endif
}

void UReditusBattleHUDPresenterComponent::AdoptLegacyAllyTargeting(AActor* Unit)
{
#if REDITUS_HUD_HAS_ATB
    const auto* ATB=RunningATB(GetOwner());
    if (bDraftActive || !bRouteLegacyCommands || !IsValid(HUD) || HUD->IsMenuOpen() || !ATB ||
        !IsValid(Unit) || CommandOwner(GetOwner())!=Unit || !ATB->CanIssueCommands(Unit) ||
        Boolean(Unit,TEXT("isInputBlocked")) || Number(Unit,TEXT("SelectType"),-1.0)!=1.0) return;
    // E_ActionType values verified in the Blueprint export. Attack, Hack and
    // party switching retain their own paths.
    const int32 Type=static_cast<int32>(Number(Unit,TEXT("actionType"),-1.0));
    if (Type!=2 && Type!=3 && Type!=8) return;
    const bool Item=Type==3;
    const EReditusHUDCommand Command=Item ? EReditusHUDCommand::Items :
        Type==8 ? EReditusHUDCommand::Overdrive : EReditusHUDCommand::Tech;
    UDataTable*& Table=Item ? ItemDescriptions : SkillDescriptions;
    if (!IsValid(Table))
        Table=LoadObject<UDataTable>(nullptr,Item ?
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_UsableItems.DT_UsableItems") :
            TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
    if (!IsValid(Table)) return;
    FName ID=NameValue(Unit,Item ? TEXT("CurrentUsableItem") : TEXT("currentSkill"));
    if (Item && ID.IsNone())
    {
        // The legacy item field is a class, not a row ID. Adopt only a unique
        // exact match, so confirmation cannot consume a different inventory row.
        UClass* Legacy=Cast<UClass>(ObjectValue(Unit,TEXT("CurrentUsableItem")));
        if (!Legacy) return;
        for (FName Candidate:Table->GetRowNames())
            if (FHUDTableRow(Table,Candidate).Class(TEXT("UsableItemLegacyLaunch"))==Legacy)
            {
                if (!ID.IsNone()) return;
                ID=Candidate;
            }
    }
    if (ID.IsNone()) return;
    const FHUDTableRow Row(Table,ID);
    if (!Row.Data) return;
    const auto Targets=ListTargets(GetOwner(),Unit,Command,Row,DisplaySlots,Player);
    if (Targets.Mode!=TEXT("SingleLivingAlly") && Targets.Mode!=TEXT("SingleDeadAlly") &&
        Targets.Mode!=TEXT("AllLivingAllies")) return;
    if (!Item)
    {
        if (!IsValid(PartyMemberSkillDefinitions))
            PartyMemberSkillDefinitions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers"));
        if (!IsValid(EquipmentSkillDefinitions))
            EquipmentSkillDefinitions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Equipment.DT_Equipment"));
    }
    // Reuse the existing caster-first draft and queue submission. Its input is
    // consumed once; do not also invoke ChangePlayerTarget's array-index math.
    if (BeginATBListTargeting(Unit,ID,Command) && bLogCommandRouting)
        UE_LOG(LogReditusBattleHUD,Log,TEXT("Adopted legacy defensive target selection: %s on %s"),*ID.ToString(),*GetNameSafe(Unit));
#endif
}

bool UReditusBattleHUDPresenterComponent::RouteATBListTargetInput(FName ActionName)
{
#if REDITUS_HUD_HAS_ATB
    if (!bDraftActive) return false;
    const bool bCancel=ActionName==TEXT("MenuCancel");
    const bool bConfirm=ActionName==TEXT("MenuConfirm");
    const bool bBackward=ActionName==TEXT("MenuLeft") || ActionName==TEXT("MenuUp");
    const bool bForward=ActionName==TEXT("MenuRight") || ActionName==TEXT("MenuDown");
    if (!bCancel && !bConfirm && !bBackward && !bForward) return false;

    AActor* Unit=DraftOwner.Get();
    auto* ATB=RunningATB(GetOwner());
    if (!ATB || !Unit || CommandOwner(GetOwner())!=Unit || ATB->GetUnitState(Unit).CycleToken!=DraftCycle)
    {
        ClearATBListTargeting();
        return true;
    }
    if (bCancel)
    {
        ClearATBListTargeting();
        SetObjectValue(Unit,TEXT("currentTarget"),nullptr);
        RestoreATBListCommands(Unit);
        return true;
    }
    if (Boolean(Unit,TEXT("isInputBlocked"))) return true;

    const bool bItem=DraftCommand==EReditusHUDCommand::Items;
    const bool bHack=DraftCommand==EReditusHUDCommand::Hack;
    const FHUDTableRow Row(bItem ? ItemDescriptions : SkillDescriptions,DraftActionID);
    const auto Targets=ListTargets(GetOwner(),Unit,DraftCommand,Row,DisplaySlots,Player);
    if (Targets.Units.Num()==0)
    {
        ClearATBListTargeting();
        SetObjectValue(Unit,TEXT("currentTarget"),nullptr);
        RestoreATBListCommands(Unit);
        return true;
    }
    AActor* Target=DraftTarget.Get();
    const int32 OldIndex=Targets.Units.IndexOfByKey(Target);
    if (!Targets.bGroup && (!bConfirm || OldIndex==INDEX_NONE))
    {
        // Move in the same direction as the target order on screen.
        const int32 Step=bBackward ? -1 : 1;
        const int32 Next=OldIndex==INDEX_NONE ? Targets.Units.IndexOfByKey(Targets.Initial) :
            (OldIndex+Targets.Units.Num()+Step) % Targets.Units.Num();
        AActor* NewTarget=Targets.Units[Next];
        if (DraftIcons.Num()!=1 || DraftIcons[0].Get()!=NewTarget)
        {
            for (const auto& Icon:DraftIcons) SetTargetIcon(Icon.Get(),false);
            DraftIcons.Reset();
            DraftIcons.Emplace(NewTarget);
            SetTargetIcon(NewTarget,true);
        }
        DraftTarget=NewTarget;
        SetObjectValue(Unit,TEXT("currentTarget"),NewTarget);
        if (bLogCommandRouting && !Targets.Mode.IsNone())
            UE_LOG(LogReditusBattleHUD,Log,TEXT("Player target moved: input=%s caster=%s previous=%s next=%s eligible=%d"),
                *ActionName.ToString(),*GetNameSafe(Unit),*GetNameSafe(Target),*GetNameSafe(NewTarget),Targets.Units.Num());
        return true;
    }
    if (!bConfirm) return true;
    if (!CanUseATBListEntry(Unit,DraftCommand,Row) || (bItem && LiveItemCount(Player,DraftActionID,1)<=0) ||
        (bHack && (!Row.Class(TEXT("LegacySkill")) || Boolean(Unit,TEXT("Is Confused")) || Boolean(Unit,TEXT("IsBerserk??")))) ||
        (!bItem && !bHack && !IsBattleMoveUnlocked(Unit,DraftActionID,DraftCommand==EReditusHUDCommand::Overdrive)))
    {
        ClearATBListTargeting();
        SetObjectValue(Unit,TEXT("currentTarget"),nullptr);
        RestoreATBListCommands(Unit);
        return true;
    }
    TArray<AActor*> ConfirmedTargets;
    if (Targets.bGroup) ConfirmedTargets=Targets.Units;
    else ConfirmedTargets.Add(Target);
    SubmitATBListAction(Unit,DraftActionID,DraftCommand,
        Row.Class(bItem ? TEXT("UsableItemLegacyLaunch") : TEXT("LegacySkill")),ConfirmedTargets,Targets.Mode);
    return true;
#else
    return false;
#endif
}

bool UReditusBattleHUDPresenterComponent::SubmitTutorialRageBait(AActor* Unit)
{
#if REDITUS_HUD_HAS_ATB
    const auto* Lesson=ReditusStorm::Find(RunningATB(GetOwner()));
    if (!Lesson || !Lesson->bBait || Lesson->Speaker()!=Unit) return false;
    if (!IsValid(SkillDescriptions))
        SkillDescriptions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
    if (!IsValid(SkillDescriptions) || !SkillDescriptions->FindRowUnchecked(TEXT("RageBait"))) return false;
    const FHUDTableRow Row(SkillDescriptions,TEXT("RageBait"));
    auto* Skill=Row.Class(TEXT("LegacySkill"));
    return Skill && SubmitATBListAction(Unit,TEXT("RageBait"),EReditusHUDCommand::Tech,
        Skill,{Unit},TEXT("SingleLivingAlly"));
#else
    return false;
#endif
}

bool UReditusBattleHUDPresenterComponent::SubmitATBListAction(AActor* Unit,FName ID,EReditusHUDCommand Command,
    UClass* LegacyClass,const TArray<AActor*>& TargetUnits,FName TargetMode)
{
#if REDITUS_HUD_HAS_ATB
    AActor* Controller=GetOwner();
    auto* ATB=RunningATB(Controller);
    if (!ATB || !IsValid(Unit) || TargetUnits.Num()==0) return false;

    const bool bGuidingHack = IsValid(HUD) && HUD->IsCampHackGuideActive();
    if (bGuidingHack && Command==EReditusHUDCommand::Items &&
        TargetUnits.ContainsByPredicate([this](AActor* Target) { return !PartyUnits.Contains(Target); }))
    {
        ClearATBListTargeting();
        RestoreATBListCommands(Unit);
        return false;
    }

    FReditusATBAction Action;
    Action.Unit=Unit;
    Action.ActionID=ID;
    Action.Kind=Command==EReditusHUDCommand::Items ? EReditusATBActionKind::Item :
        Command==EReditusHUDCommand::Overdrive ? EReditusATBActionKind::Overdrive : EReditusATBActionKind::Skill;
    Action.LegacyClass=LegacyClass;
    Action.TargetMode=TargetMode;
    Action.Targets=TargetUnits;
    Action.AmpCommitted=FMath::Max(0,static_cast<int32>(Number(Unit,TEXT("CurrentAmpPointsInPlay"))));
    int32 ActionToken=INDEX_NONE;
    if (!ATB->SubmitAction(Action,ActionToken))
    {
        UE_LOG(LogReditusBattleHUD,Warning,TEXT("ATB rejected %s for %s before queueing"),
            *Action.ActionID.ToString(),*GetNameSafe(Unit));
        return false;
    }

    if (bGuidingHack && Command==EReditusHUDCommand::Hack)
    {
        APlayerController* LocalController = nullptr;
        if (auto* Lessons = ReditusMovementPrompt::FindSubsystem(Controller, LocalController))
            Lessons->RecordTutorialCompletion(*Controller->GetWorld(), EReditusTutorialLesson::Hack);
        HUD->SetCampHackGuide(false);
    }

    ClearATBListTargeting();
    if (Command==EReditusHUDCommand::Overdrive) ClearPartyTargetIcons(ObjectValue(Controller,TEXT("currentBattle")));
    SetSelectionValue(Unit,0);
    SetBoolValue(Unit,TEXT("Confirmed"),true);
    SetBoolValue(Unit,TEXT("TargetSet"),false);
    if (auto* FX=Cast<USceneComponent>(ObjectValue(Unit,TEXT("PS_GPS_Selection_02")))) FX->SetVisibility(false);
    if (IsValid(HUD) && HUD->IsMenuOpen())
    {
        ClearNativeMenu();
        HUD->CloseListMenu();
    }
    CallNoArgumentEvent(Controller,TEXT("PickNextATBCommandUnit"));
    if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("Queued %s for %s (token %d)"),
        *Action.ActionID.ToString(),*GetNameSafe(Unit),ActionToken);
    return true;
#else
    return false;
#endif
}

void UReditusBattleHUDPresenterComponent::HandleNativeMenuChosen(AActor* Unit,FName EntryID)
{
    if (NativeMenuOwner && NativeMenuCommand==EReditusHUDCommand::Run)
    {
        ChooseTrainingOption(Unit,EntryID);
        return;
    }
#if REDITUS_HUD_HAS_ATB
    if (IsValid(NativeMenuOwner) && NativeMenuCommand==EReditusHUDCommand::ChangeParty)
    {
        AActor* BattleController=GetOwner();
        if (bRouting || !IsValid(HUD) || !HUD->IsNativeListOpen() || NativeMenuOwner!=Unit ||
            !RunningATB(BattleController) || CommandOwner(BattleController)!=Unit ||
            Boolean(BattleController,TEXT("isBattleOver")) || !NativeMenuIDs.Contains(EntryID)) return;

        auto* RosterController=ObjectValue(BattleController,TEXT("jRPGPlayerController"));
        if (SavedReserveHP(RosterController,EntryID)<=0 || !UReditusPartyRosterView::GetReserveCharacterIDs(RosterController).Contains(EntryID))
        {
            RefreshNativeMenuEntries(true);
            return;
        }
        {
            TGuardValue<bool> Guard(bRouting,true);
            ClearNativeMenu();
            HUD->CloseListMenu();
            AActor* NewCombatant=EnsureLegacyMenuRoot(Unit) ? SwapBattleReserve(BattleController,Unit,EntryID) : nullptr;
            if (NewCombatant && bExplicitParty)
            {
                const int32 PartySlot=PartyUnits.IndexOfByKey(Unit);
                if (PartyUnits.IsValidIndex(PartySlot)) PartyUnits[PartySlot]=NewCombatant;
            }
            if (!NewCombatant)
            {
                UE_LOG(LogReditusBattleHUD,Warning,TEXT("Could not swap %s with reserve %s."),*GetNameSafe(Unit),*EntryID.ToString());
                if (IsValid(HUD) && CommandOwner(BattleController)==Unit && HUD->GetSelectedUnit()==Unit)
                {
                    NativeMenuOwner=Unit;
                    NativeMenuCommand=EReditusHUDCommand::ChangeParty;
                    HUD->ShowListStatus(NSLOCTEXT("ReditusHUD","ReserveListHeading","RESERVE"),
                        NSLOCTEXT("ReditusHUD","ReserveSwapFailed","Could not switch allies. Press Back to return."));
                }
            }
        }
        RefreshBattleHUD();
        return;
    }
#endif
    if (!NativeMenuSource || !HUD || Unit!=NativeMenuOwner || !IsValid(Unit) || Number(Unit,TEXT("currentHP"))<=0.0 ||
        CommandOwner(GetOwner())!=Unit) return;
    const int32 Index=NativeMenuIDs.IndexOfByKey(EntryID);
    if (!NativeMenuRows.IsValidIndex(Index) || !IsValid(NativeMenuRows[Index]) || !NativeMenuRows[Index]->GetIsEnabled()) return;
    const bool Items=NativeMenuCommand==EReditusHUDCommand::Items;
    const TArray<UUserWidget*> CurrentRows=WidgetArray(NativeMenuSource,Items ? TEXT("itemUIs") : TEXT("skillUIs"));
    const int32 CurrentIndex=CurrentRows.IndexOfByKey(NativeMenuRows[Index]);
    UUserWidget* Row=NativeMenuRows[Index];
    if (CurrentIndex==INDEX_NONE || !NativeMenuDataIDs.IsValidIndex(Index) ||
        NameValue(Row,Items ? TEXT("item") : TEXT("skill"))!=NativeMenuDataIDs[Index] ||
        (Items && Number(Row,TEXT("amount"))<=0.0) ||
        (!Items && !IsBattleMoveUnlocked(Unit,NativeMenuDataIDs[Index],NativeMenuCommand==EReditusHUDCommand::Overdrive)))
    {
        RefreshNativeMenuEntries(false);
        return;
    }
#if REDITUS_HUD_HAS_ATB
    if (RunningATB(GetOwner()))
    {
        if (!Items || LiveItemCount(Player,NativeMenuDataIDs[Index],1)>0)
            BeginATBListTargeting(Unit,NativeMenuDataIDs[Index],NativeMenuCommand);
        return;
    }
#endif
    if (NativeMenuCommand==EReditusHUDCommand::Overdrive && !OverdrivePartnerMessage(Unit,NativeMenuDataIDs[Index]).IsEmpty())
    {
        RefreshNativeMenuEntries(false);
        return;
    }
    FIntProperty* Selection=CastField<FIntProperty>(Property(NativeMenuSource,Items ? TEXT("selectedItemIndex") : TEXT("selectedSkillIndex")));
    if (!Selection) return;
    Selection->SetPropertyValue_InContainer(NativeMenuSource,CurrentIndex);
    if (!CallNoArgumentEvent(NativeMenuSource,Items ? TEXT("HighlightSelectedItem") : TEXT("HighlightSelectedSkill"))) return;
    UWidget* Confirm=Cast<UWidget>(ObjectValue(NativeMenuSource,TEXT("ConfirmButton")));
    if (Confirm && !Confirm->GetIsEnabled()) return;
    UUserWidget* Source=NativeMenuSource;
    UFunction* ConfirmEvent=Source->FindFunction(TEXT("Confirm"));
    if (!ConfirmEvent || ConfirmEvent->NumParms!=0) return;
    ClearNativeMenu();
    HUD->CloseListMenu();
    CallNoArgumentEvent(Source,TEXT("Confirm"));
    RefreshBattleHUD();
}

void UReditusBattleHUDPresenterComponent::HandleNativeMenuCancelled(AActor* Unit)
{
    if (!HUD) return;
    if (NativeMenuOwner && NativeMenuCommand==EReditusHUDCommand::Run)
    {
        ClearNativeMenu();
        return;
    }
#if REDITUS_HUD_HAS_ATB
    if (RunningATB(GetOwner()))
    {
        if (!Unit || (Unit!=NativeMenuOwner && Unit!=PendingMenuOwner)) return;
        const bool bRestore=CommandOwner(GetOwner())==Unit && Number(Unit,TEXT("currentHP"))>0.0;
        ClearNativeMenu();
        if (bRestore) RestoreATBListCommands(Unit);
        RefreshBattleHUD();
        return;
    }
#endif
    if (!NativeMenuSource)
    {
        if (!PendingMenuOwner || Unit!=PendingMenuOwner) return;
        const bool CanRestore=ReditusHUDInputPolicy::CanRollbackPendingMenu(CommandOwner(GetOwner())==Unit,
            Number(Unit,TEXT("currentHP"))>0.0,Boolean(Unit,TEXT("isInputBlocked")),PendingOriginalSelection,
            static_cast<int32>(Number(Unit,TEXT("SelectType"),-1.0)));
        const int32 PreviousSelection=PendingOriginalSelection;
        ClearNativeMenu();
        if (CanRestore && SetSelectionValue(Unit,PreviousSelection))
        {
            CallNoArgumentEvent(Unit,TEXT("ResetInput"));
            CallNoArgumentEvent(Unit,TEXT("AttackCancelled"));
        }
        RefreshBattleHUD();
        return;
    }
    if (Unit!=NativeMenuOwner) return;
    UUserWidget* Source=NativeMenuSource;
    const bool CanCancel=ReditusHUDInputPolicy::CanCancelOwnedMenu(CommandOwner(GetOwner())==Unit,
        IsValid(Unit) && Number(Unit,TEXT("currentHP"))>0.0,Boolean(Unit,TEXT("isInputBlocked")));
    ClearNativeMenu();
    if (CanCancel) CallNoArgumentEvent(Source,TEXT("Cancel"));
    RefreshBattleHUD();
}

void UReditusBattleHUDPresenterComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    // The challenge advances and paints every rendered game frame. It must not
    // use one frame's real delta only once per 50 ms legacy HUD refresh.
    if (IsValid(HUD)) TickEscape();
    LegacyHUDRefreshElapsed+=FMath::Max(0.f,DeltaTime);
    if (LegacyHUDRefreshElapsed<0.05f) return;
    LegacyHUDRefreshElapsed=FMath::Fmod(LegacyHUDRefreshElapsed,0.05f);
    // Recorded results precede reward/save/exit callbacks. Check from tick,
    // outside the Blueprint call stack, and defer actor cleanup until exploration.
    FinishConfirmedDefeat();
    FinishConfirmedBattleExit();
    if (IsValid(HUD) && Boolean(GetOwner(),TEXT("isBattleOver"))) DestroyBattleHUD();
    if (!IsValid(HUD))
    {
        ClearEnemyMenuSlowdown();
        OpenLegacyMenuWindows.Reset();
        return;
    }
    bool bRefresh=bReadLegacyBattle;
#if REDITUS_HUD_HAS_ATB
    // Reusing the camp arena after a defeat can also interrupt the opening
    // blend. Recover only a lost view, preserving cuts to action cameras.
    if (IsValid(Player) && !Player->GetPawn() && Player->GetViewTarget()==Player)
    {
        AActor* Scene=Cast<AActor>(ObjectValue(GetOwner(),TEXT("currentBattle")));
        if (IsValid(Scene) && (Scene->ActorHasTag(TEXT("RC_HisHissness")) ||
            (UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("SilkHollow") && RunningATB(GetOwner()))))
        {
            AActor* Camera=Cast<AActor>(ObjectValue(Scene,TEXT("staticCamera")));
            if (IsValid(Camera)) Player->SetViewTarget(Camera);
        }
    }
    bRefresh=bRefresh || RunningATB(GetOwner())!=nullptr;
#endif
    if (bRefresh) RefreshBattleHUD();
}

void UReditusBattleHUDPresenterComponent::ResetTrackedEncounter()
{
    if (RestorePracticeFrame)
    {
        auto Restore=MoveTemp(RestorePracticeFrame);
        Restore();
    }
    TrackedEncounter.Reset();
    bTrackedAggroBoar=false;
    TrackedEncounterUnits.Reset();
    HouseEntryHealth.Reset();
    bTrackingEncounter=false;
    bStoppedClockForExit=false;
    bRetriedOnLevelFleeExit=false;
    bDefeatFlowHandled=false;
}

void UReditusBattleHUDPresenterComponent::TrackLegacyEncounter(AActor* Encounter)
{
    if (!IsValid(Encounter)) return;
    if (!Boolean(GetOwner(),TEXT("isBattleOver"))) bDefeatFlowHandled=false;
    if (!bTrackingEncounter || TrackedEncounter.Get()!=Encounter)
    {
        ResetTrackedEncounter();
        TrackedEncounter=Encounter;
        bTrackingEncounter=true;
        if (IsValid(Player) && AReditusHouseChallenge::FindRunning(Encounter))
            RecoverOutpostParty(Player,&HouseEntryHealth,true);
    }
    if (!RestorePracticeFrame && Encounter->ActorHasTag(TEXT("RC_HisHissness")) &&
        !AReditusHouseChallenge::FindRunning(Encounter) && IsTrainingBattle())
    {
        const auto Heroes=Actors(Encounter,TEXT("playerUnits"));
        const auto Enemies=Actors(Encounter,TEXT("enemyUnits"));
        if (Heroes.Num()==1 && Enemies.Num()==1 && NameValue(Heroes[0],TEXT("CharacterID"))==TEXT("Caeser"))
            RestorePracticeFrame=FramePractice(Encounter,Heroes[0],Enemies[0],true);
    }
    // A native ATB setup can skip the old transition that binds this event.
    // Bind the original handler, rather than rolling Flee again in the HUD.
    BindLegacyBattleResult(Encounter,GetOwner());
    static const FName Rosters[]={TEXT("enemyUnits"),TEXT("playerUnits"),TEXT("AllUnits")};
    for (FName Roster:Rosters)
        for (AActor* Unit:Actors(Encounter,Roster))
        {
            if (IsValid(Unit) && !bTrackedAggroBoar && (NameValue(Unit,TEXT("EnemyID"))==TEXT("DeathBoarTutorial") ||
                Unit->GetClass()->GetFName()==TEXT("BP_DeathBoarTutorial_C")))
                bTrackedAggroBoar=UGameplayStatics::GetCurrentLevelName(this,true)==TEXT("Heremus");
            TrackedEncounterUnits.Add(TWeakObjectPtr<AActor>(Unit));
        }
}

void UReditusBattleHUDPresenterComponent::FinishConfirmedDefeat()
{
    AActor* Controller=GetOwner();
    if (!bCompleteRecordedDefeat || bDefeatFlowHandled || !IsValid(Controller) || !Boolean(Controller,TEXT("isBattleOver")) ||
        Number(Controller,TEXT("battleResult"),-1.0)!=1.0) return;
    // Consume the confirmed E_BattleResult::EnemyWon result. Do not guess a
    // wipe from an empty array while initialization/recruit replacements run.
    AActor* Encounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
    if (!IsValid(Encounter) || (TrackedEncounter.IsValid() && TrackedEncounter.Get()!=Encounter)) return;
    if (Actors(Encounter,TEXT("playerUnits")).ContainsByPredicate([](AActor* Unit)
        { return IsValid(Unit) && Number(Unit,TEXT("currentHP"))>0.0; })) return;
    bDefeatFlowHandled=true; // Before callbacks: no reentrant duplicate screen.
#if REDITUS_HUD_HAS_ATB
    if (auto* ATB=RunningATB(Controller)) ATB->StopATB();
#endif
    if (!IsValid(Controller) || !Boolean(Controller,TEXT("isBattleOver")) ||
        Number(Controller,TEXT("battleResult"),-1.0)!=1.0 || ObjectValue(Controller,TEXT("currentBattle"))!=Encounter) return;
    // Keep the legacy backing root available for OnBattleOver's HideBattleUI
    // call, then leave it hidden when native HUD teardown restores its state.
    if (IsValid(HostedLegacyRoot))
    {
        HostedRootVisibility=ESlateVisibility::Collapsed;
        HostedRootOpacity=0.f;
    }
    if (auto* House=AReditusHouseChallenge::FindRunning(Encounter))
    {
        RecoverOutpostParty(Player,&HouseEntryHealth);
        House->RecordDefeat();
        return;
    }
    if (HasOutpostLossSequence(Encounter))
    {
        RecoverOutpostParty(Player);
        return;
    }
    if (HasLegacyDefeatDialogue(this)) return;
    // The original event fades the theme and calls EnemyWon(false), which owns
    // BP_DefeatDialogue, its camera, animation and focus/continue behavior.
    if (!CallNoArgumentEvent(Controller,TEXT("OnBattleOver")))
    {
        UE_LOG(LogReditusBattleHUD,Error,TEXT("Defeat was recorded, but the controller's OnBattleOver event was unavailable."));
    }
}

bool UReditusBattleHUDPresenterComponent::TryBeginRecordedBattleResult(AActor* BattleController)
{
    // Some controller Blueprints also call OnBattleOver directly. Keep both
    // entry points from replaying EnemyWon(false) over the level's cutscene.
    if (!IsValid(BattleController)) return false;
    if (Number(BattleController,TEXT("battleResult"),-1.0)==1.0 &&
        AReditusHouseChallenge::FindRunning(Cast<AActor>(ObjectValue(BattleController,TEXT("currentBattle"))))) return false;
    return Number(BattleController,TEXT("battleResult"),-1.0)!=1.0 ||
        !HasOutpostLossSequence(Cast<AActor>(ObjectValue(BattleController,TEXT("currentBattle"))));
}

void UReditusBattleHUDPresenterComponent::FinishConfirmedBattleExit()
{
    AActor* Controller=GetOwner();
    if (!bTrackingEncounter || !IsValid(Controller) || !Boolean(Controller,TEXT("isBattleOver"))) return;
    // Confirmed E_BattleResult: PlayerWon=0, EnemyWon=1, Fled=2, recruitment=3.
    // The house challenge resumes exploration on the same map. Reclaim its
    // old units before this very same arena is reused for training.
    const int32 Result=static_cast<int32>(Number(Controller,TEXT("battleResult"),-1.0));
    AActor* Encounter=TrackedEncounter.Get();
    auto* House=Result==1 ? AReditusHouseChallenge::FindRunning(Encounter) : nullptr;
    const bool Returning=House && House->IsReturningFromDefeat() && IsValid(Player) && Player->GetPawn();
    if (Result==1 && !Returning) return;
    auto* CurrentEncounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
    if ((!Returning && Result!=0 && Result!=2 && Result!=3) || (IsValid(CurrentEncounter) && CurrentEncounter!=Encounter))
    {
        ResetTrackedEncounter();
        return;
    }
    // This stop belongs only to the pre-existing Flee fallback. A win must
    // finish its original action/turn/reward flow before any actor cleanup.
    if (Result==2 && !bStoppedClockForExit)
    {
        bStoppedClockForExit=true;
#if REDITUS_HUD_HAS_ATB
        if (auto* ATB=RunningATB(Controller)) ATB->StopATB();
#endif
    }
    if (!IsValid(Controller) || !IsValid(Player) || !Boolean(Controller,TEXT("isBattleOver")) ||
        Number(Controller,TEXT("battleResult"),-1.0)!=Result) return;
    CurrentEncounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
    if (IsValid(CurrentEncounter) && CurrentEncounter!=Encounter)
    {
        ResetTrackedEncounter();
        return;
    }
    // Keep collecting this encounter's roster while reward/exit UI is active.
    // Removal can clear the living arrays before their missed destroy callbacks run.
    if (IsValid(Encounter))
        for (FName Roster : {FName(TEXT("enemyUnits")),FName(TEXT("playerUnits")),FName(TEXT("AllUnits"))})
            for (AActor* Unit:Actors(Encounter,Roster))
                TrackedEncounterUnits.Add(TWeakObjectPtr<AActor>(Unit));

    // Flee retains the existing one-time on-level continuation. A victory must
    // never replay OnBattleOver: doing so could repeat rewards or reopen its UI.
    if (Result==2 && !bRetriedOnLevelFleeExit && IsValid(Encounter) && Number(Player,TEXT("gameState"),-1.0)==2.0)
        if (const UFunction* Exit=Controller->FindFunction(TEXT("SwitchToExploreMode")))
            if (Exit->GetOuter() && Exit->GetOuter()->GetFName()==FName(TEXT("BP_BattleController_C")))
            {
                bRetriedOnLevelFleeExit=true;
                CallNoArgumentEvent(Controller,TEXT("OnBattleOver"));
            }
    // Explore mode is reached after the original reward/save/remove/possess
    // flow. Until then, retain the cache even if the native HUD was removed.
    if (!IsValid(Controller) || !IsValid(Player) || (!Returning && Number(Player,TEXT("gameState"),-1.0)!=0.0) ||
        !Boolean(Controller,TEXT("isBattleOver")) || Number(Controller,TEXT("battleResult"),-1.0)!=Result ||
        !bTrackingEncounter || (TrackedEncounter.IsValid() && TrackedEncounter.Get()!=Encounter)) return;

    AActor* ExplorePawn=Cast<AActor>(ObjectValue(Controller,TEXT("exploreCharacter")));
    AActor* ControlledPawn=Player->GetPawn();
    if (Returning) RecoverOutpostParty(Player,&HouseEntryHealth);
    const auto Units=MoveTemp(TrackedEncounterUnits);
    const bool bTeachCloak=Result==0 && bTrackedAggroBoar;
    ResetTrackedEncounter(); // Consume before callbacks; cleanup is idempotent.
#if REDITUS_HUD_HAS_ATB
    if (Result==3)
        if (auto* ATB=RunningATB(Controller)) ATB->StopATB();
#endif
    if (!IsValid(Controller) || !IsValid(Player) || bTrackingEncounter ||
        !Boolean(Controller,TEXT("isBattleOver")) || Number(Controller,TEXT("battleResult"),-1.0)!=Result ||
        (!Returning && Number(Player,TEXT("gameState"),-1.0)!=0.0)) return;
    auto* AfterStopEncounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
    if (IsValid(AfterStopEncounter) && AfterStopEncounter!=Encounter) return;
    if (Result==3)
        UE_LOG(LogReditusBattleHUD, Log, TEXT("Hack negotiation v3 recruitment cleanup: exploration resumed; removing battle actors."));
    DestroyBattleHUD();
    if (IsValid(Encounter) && ObjectValue(Controller,TEXT("currentBattle"))==Encounter &&
        (Actors(Encounter,TEXT("enemyUnits")).Num()>0 || Actors(Encounter,TEXT("playerUnits")).Num()>0))
        CallNoArgumentEvent(Encounter,TEXT("RemoveBattle"));

    for (const auto& Entry:Units)
    {
        if (!IsValid(Controller) || !IsValid(Player)) return;
        auto* LiveEncounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
        if (IsValid(LiveEncounter) && LiveEncounter!=Encounter) return;
        AActor* Unit=Entry.Get();
        if (!IsValid(Unit) || Unit==ExplorePawn || Unit==ControlledPawn || Unit==Player->GetPawn() ||
            Unit==Encounter || Unit==Controller || Unit==Player) continue;
        UObject* UnitEncounter=ObjectValue(Unit,TEXT("battle"));
        if (IsValid(UnitEncounter) && UnitEncounter!=Encounter) continue;
        UObject* UnitController=ObjectValue(Unit,TEXT("battleController"));
        if (IsValid(UnitController) && UnitController!=Controller) continue;
        Unit->Destroy();
    }
    if (!IsValid(Controller)) return;
    auto* FinalEncounter=Cast<AActor>(ObjectValue(Controller,TEXT("currentBattle")));
    if (IsValid(FinalEncounter) && FinalEncounter!=Encounter) return;
    if (IsValid(Encounter))
    {
        ClearEncounterUnits(Encounter,TEXT("enemyUnits"));
        ClearEncounterUnits(Encounter,TEXT("playerUnits"));
        ClearEncounterUnits(Encounter,TEXT("AllUnits"));
    }
    if (FinalEncounter==Encounter || !IsValid(FinalEncounter))
        SetObjectValue(Controller,TEXT("currentBattle"),nullptr);
    if (Returning && !IsValid(ObjectValue(Controller,TEXT("currentBattle"))))
        SetBoolValue(Controller,TEXT("isBattleOver"),false);
    if (Returning) UE_LOG(LogReditusBattleHUD,Display,TEXT("House challenge returned to camp. Cleared %d battle units."),Units.Num());
    if (bTeachCloak)
    {
        APlayerController* LocalController=nullptr;
        if (auto* Lessons=ReditusMovementPrompt::FindSubsystem(Controller,LocalController))
            Lessons->QueueCloakLesson(*LocalController);
    }
}

void UReditusBattleHUDPresenterComponent::ClearEnemyMenuSlowdown()
{
#if REDITUS_HUD_HAS_ATB
    if (MenuSlowedEnemies.Num()==0) return;
    if (auto* ATB=RunningATB(GetOwner()))
        for (const auto& Enemy:MenuSlowedEnemies)
            if (AActor* Unit=Enemy.Get()) ATB->RemoveTimingEffect(Unit,MenuSlowdownSource);
    MenuSlowedEnemies.Reset();
#endif
}

void UReditusBattleHUDPresenterComponent::UpdateEnemyMenuSlowdown(UObject* Battle,AActor* CommandUnit)
{
#if REDITUS_HUD_HAS_ATB
    auto* ATB=RunningATB(GetOwner());
    if (!ATB || !IsValid(HUD))
    {
        ClearEnemyMenuSlowdown();
        OpenLegacyMenuWindows.Reset();
        return;
    }

    // Legacy menus animate their content and can stay attached even after closing.
    // The native list's transparent backing widget never counts as a second window.
    UObject* Roots[]={ObjectValue(GetOwner(),TEXT("battleUI")),ObjectValue(CommandUnit,TEXT("battleUI"))};
    static const FName AnimatedMenus[]={TEXT("BP_SkillUseDialogue"),TEXT("BP_ItemUseDialogue"),
        TEXT("BP_OverdriveDialogue"),TEXT("BP_ChangeMemberDialogue")};
    TSet<TWeakObjectPtr<UUserWidget>> VisibleMenus;
    for (const FName MenuName:AnimatedMenus)
        for (UObject* Root:Roots)
        {
            UUserWidget* Menu=ChildMenu(Root,MenuName);
            if (!IsValid(Menu) || !Menu->IsVisible() || Menu->GetRenderOpacity()<=0.f) continue;
            auto* Animation=Cast<UWidgetAnimation>(ObjectValue(Menu,MenuName==TEXT("BP_ItemUseDialogue") ?
                TEXT("ShowItemInventory") : TEXT("ShowSkillsAnim")));
            const TWeakObjectPtr<UUserWidget> Key(Menu);
            const bool bOpen=Animation && Menu->IsAnimationPlaying(Animation) ?
                Menu->IsAnimationPlayingForward(Animation) : OpenLegacyMenuWindows.Contains(Key);
            if (bOpen) VisibleMenus.Add(Key);
        }
    OpenLegacyMenuWindows=MoveTemp(VisibleMenus);

    auto* FleeConfirmation=Cast<UUserWidget>(ObjectValue(CommandUnit,TEXT("BP_YesNoForBattle")));
    const bool bFleeConfirmationOpen=IsValid(FleeConfirmation) && FleeConfirmation->IsInViewport() && FleeConfirmation->IsVisible();
    // The list closes before targeting begins. Keep the same modifier through both states.
    if (!HUD->IsMenuOpen() && !HUD->IsTargetSelectionActive() &&
        OpenLegacyMenuWindows.Num()==0 && !bFleeConfirmationOpen)
    {
        ClearEnemyMenuSlowdown();
        return;
    }

    const float Percent=FMath::IsFinite(EnemyMenuSlowdownPercent) ?
        FMath::Clamp(EnemyMenuSlowdownPercent,50.f,100.f) : 50.f;
    const float Rate=1.f-Percent/100.f;
    FReditusATBTimingEffect Slowdown;
    Slowdown.SourceID=MenuSlowdownSource;
    Slowdown.GaugeMultiplier=Rate;
    Slowdown.PreparationMultiplier=Rate;
    TSet<TWeakObjectPtr<AActor>> Active;
    for (AActor* Enemy:Actors(Battle,TEXT("enemyUnits")))
    {
        if (ATB->GetUnitState(Enemy).Phase==EReditusATBPhase::Inactive) continue;
        const bool bAlreadyApplied=ATB->GetTimingEffects(Enemy).ContainsByPredicate([Rate](const FReditusATBTimingEffect& Effect)
        {
            return Effect.SourceID==MenuSlowdownSource && Effect.GaugeMultiplier==Rate && Effect.PreparationMultiplier==Rate;
        });
        if (bAlreadyApplied || ATB->AddOrUpdateTimingEffect(Enemy,Slowdown))
            Active.Add(TWeakObjectPtr<AActor>(Enemy));
    }
    for (const auto& Previous:MenuSlowedEnemies)
        if (!Active.Contains(Previous))
            if (AActor* Unit=Previous.Get()) ATB->RemoveTimingEffect(Unit,MenuSlowdownSource);
    MenuSlowedEnemies=MoveTemp(Active);
#endif
}

void UReditusBattleHUDPresenterComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    DestroyBattleHUD();
    ResetTrackedEncounter();
    Super::EndPlay(EndPlayReason);
}

void UReditusBattleHUDPresenterComponent::SetPartyUnits(const TArray<AActor*>& Units)
{
    bExplicitParty=true;
    PartyUnits=Units;
    RefreshBattleHUD();
}

void UReditusBattleHUDPresenterComponent::SetUnitReadiness(AActor* Unit,float Percent,bool bReady,bool bCanAct,bool bQueued)
{
    if (!IsValid(Unit)) return;
    FReditusHUDReadinessOverride& Value=Readiness.FindOrAdd(Unit);
    Value.Percent=ReditusHUDPolicy::Ratio(Percent,1.f);
    Value.bReady=bReady;
    Value.bCanAct=bCanAct;
    Value.bQueued=bQueued;
    RefreshBattleHUD();
}

void UReditusBattleHUDPresenterComponent::ClearReadinessOverrides() { Readiness.Reset(); RefreshBattleHUD(); }
void UReditusBattleHUDPresenterComponent::SetCommandWindowEnabled(bool bEnabled)
{
    bExplicitCommandWindow=true;
    bCommandWindowEnabled=bEnabled;
    RefreshBattleHUD();
}
void UReditusBattleHUDPresenterComponent::FollowLegacyCommandWindow() { bExplicitCommandWindow=false; RefreshBattleHUD(); }

FReditusBattleHUDUnit UReditusBattleHUDPresenterComponent::ReadUnit(AActor* Unit,AActor* CurrentActor,bool bCommandWindow) const
{
    FReditusBattleHUDUnit Data;
    Data.Unit=Unit;
    if (!IsValid(Unit)) return Data;
    Data.CharacterID=NameValue(Unit,TEXT("CharacterID"));
    Data.DisplayName=Title(Unit);
    if (Data.DisplayName.IsEmpty()) Data.DisplayName=FText::FromName(Data.CharacterID);
    Data.Portrait=Thumbnail(Unit,TEXT("battleImage"));
    if (!Data.Portrait) Data.Portrait=Thumbnail(Unit,TEXT("thumbnail"));
    Data.HP=static_cast<float>(Number(Unit,TEXT("currentHP")));
    Data.MaxHP=static_cast<float>(Number(Unit,TEXT("maxHP")));
    Data.MP=static_cast<float>(Number(Unit,TEXT("currentMP")));
    Data.MaxMP=static_cast<float>(Number(Unit,TEXT("maxMP")));
    Data.Overdrive=static_cast<float>(Number(Unit,TEXT("CurrentOverDrivePoints")));
    Data.MaxOverdrive=static_cast<float>(Number(Unit,TEXT("MaxOverdrivePoints")));
    Data.bCanOverdrive=Boolean(Unit,TEXT("CanEnterOverdrive"));
    Data.bOverdriveEntered=Boolean(Unit,TEXT("OverdriveEntered"));
    Data.bCanHack=Data.CharacterID==HackCharacterID;
    Data.TotalAmp=static_cast<int32>(Number(Unit,TEXT("TotalAmpPoints")));
    Data.CommittedAmp=static_cast<int32>(Number(Unit,TEXT("CurrentAmpPointsInPlay")));
    // BP_UnitBase status flags/maps are shared by player and enemy actors.
    // Read before the ATB branch returns, including non-command owners.
    ReadEnemyEffects(Unit,Data.StatusEffects);
    for (const auto& Effect:Data.StatusEffects)
        if (Effect.Kind==static_cast<uint8>(EReditusEnemyEffect::AmpBlock))
            Data.AmpBlockTurns=FMath::Max(Data.AmpBlockTurns,Effect.Turns);
    Data.CurrentStamina=static_cast<int32>(Number(Unit,TEXT("CurrentStamina")));
    Data.bStaggered=Boolean(Unit,TEXT("Staggered"));
#if REDITUS_HUD_HAS_ATB
    if (const auto* ATB=RunningATB(GetOwner()))
    {
        if (const auto* Health=Unit->FindComponentByClass<UReditusRollingHPComponent>())
            if (ATB->RollingHP.bEnabled && Health->HasReceivedLegacyHPWrite())
            {
                Data.TargetHP=static_cast<float>(Health->GetTargetHP());
                Data.bLethalDamagePending=Health->IsLethalDamagePending();
            }
        const FReditusATBUnitView State=ATB->GetUnitState(Unit);
        Data.ATBPercent=ReditusHUDPolicy::Ratio(State.Gauge,1.f);
        Data.bStaggered=ATB->IsUnitStaggered(Unit);
        Data.bCanAct=Data.HP>0.f && !Data.bStaggered && !Boolean(Unit,TEXT("isStun")) &&
            !Boolean(Unit,TEXT("IsSleeping")) && State.Phase!=EReditusATBPhase::Inactive;
        // Eligibility is independent of command ownership. The selected owner
        // and command surface still gate dispatch; other Ready allies can switch in.
        Data.bReadyForCommands=Data.bCanAct && ATB->CanIssueCommands(Unit);
        Data.bQueued=Data.bCanAct && (State.Phase==EReditusATBPhase::Preparing || State.Phase==EReditusATBPhase::Queued);
        return Data;
    }
#endif
    Data.ATBPercent=ReditusHUDPolicy::Ratio(static_cast<float>(Number(Unit,TEXT("currentActionTime"))),
        static_cast<float>(Number(Unit,LegacyATBThresholdProperty)));
    Data.bReadyForCommands=Unit==CurrentActor && bCommandWindow;
    Data.bCanAct=Data.HP>0.f;
    if (Data.bReadyForCommands) Data.ATBPercent=1.f;
    if (const FReditusHUDReadinessOverride* Override=Readiness.Find(Unit))
    {
        Data.ATBPercent=Override->Percent;
        Data.bReadyForCommands=Override->bReady;
        Data.bCanAct=Override->bCanAct && Data.HP>0.f;
        Data.bQueued=Override->bQueued;
    }
    return Data;
}

void UReditusBattleHUDPresenterComponent::UpdateDisplaySlots(UObject* Battle,AActor* CurrentActor,bool bCommandWindow)
{
    DisplaySlots.SetNum(ReditusHUDPolicy::MaxActiveUnits);
    const TSet<FName> DeadIDs=DeadCharacterIDs(Battle);
    UObject* RosterOwner=ObjectValue(Battle,TEXT("jRPGPlayerController"));
    if (!RosterOwner) RosterOwner=Player;
    const TArray<FName> ActiveIDs=bExplicitParty ? TArray<FName>() : Names(RosterOwner,TEXT("ActivePartyCharacterIDs"));
    TArray<FReditusBattleHUDUnit> Incoming;
    for (AActor* Unit : PartyUnits)
    {
        FReditusBattleHUDUnit Data=ReadUnit(Unit,CurrentActor,bCommandWindow);
        if (!IsValid(Unit) || Incoming.ContainsByPredicate([&Data](const FReditusBattleHUDUnit& Other) {
            return Other.Unit==Data.Unit || (!Data.CharacterID.IsNone() && Other.CharacterID==Data.CharacterID);
        })) continue;
        Incoming.Add(Data);
        if (Incoming.Num()==ReditusHUDPolicy::MaxActiveUnits) break;
    }
    const auto SameCharacter=[](const FReditusBattleHUDUnit& First,const FReditusBattleHUDUnit& Second) {
        return (!First.CharacterID.IsNone() && First.CharacterID==Second.CharacterID) ||
            (First.Unit!=nullptr && First.Unit==Second.Unit);
    };
    const bool HasNewMember=Incoming.ContainsByPredicate([this,&SameCharacter](const FReditusBattleHUDUnit& Data) {
        return !DisplaySlots.ContainsByPredicate([&Data,&SameCharacter](const FReditusBattleHUDUnit& Old) { return SameCharacter(Old,Data); });
    });
    bool Matches[ReditusHUDPolicy::MaxActiveUnits][ReditusHUDPolicy::MaxActiveUnits] = {};
    bool Occupied[ReditusHUDPolicy::MaxActiveUnits] = {};
    bool Defeated[ReditusHUDPolicy::MaxActiveUnits] = {};
    for (int32 I=0; I<DisplaySlots.Num(); ++I)
    {
        const FReditusBattleHUDUnit& Old=DisplaySlots[I];
        Occupied[I]=Old.HasCharacter();
        const bool KnownDefeated=Old.HP<=0.f || (!Old.CharacterID.IsNone() && DeadIDs.Contains(Old.CharacterID)) ||
            (IsValid(Old.Unit) && (Number(Old.Unit,TEXT("currentHP"))<=0.0 || Boolean(Old.Unit,TEXT("IsDead?"))));
        const bool RemovedFromRoster=!Old.CharacterID.IsNone() && ActiveIDs.Num()>0 && !ActiveIDs.Contains(Old.CharacterID);
        // Permanent-death paths can destroy/remove an actor between polls,
        // without using the revivable-death map. Keep its cached KO card too.
        // A real new roster member can still replace the outgoing position.
        Defeated[I]=ReditusHUDPolicy::KeepMissingCard(Occupied[I],KnownDefeated,IsValid(Old.Unit),HasNewMember,RemovedFromRoster);
        for (int32 J=0; J<Incoming.Num(); ++J)
            Matches[I][J]=Occupied[I] && SameCharacter(Old,Incoming[J]);
    }
    const ReditusHUDPolicy::PartySlotPlan Plan=ReditusHUDPolicy::PlanPartySlots(Incoming.Num(),Matches,Occupied,Defeated);
    for (int32 I=0; I<DisplaySlots.Num(); ++I)
    {
        if (Incoming.IsValidIndex(Plan.Incoming[I])) DisplaySlots[I]=Incoming[Plan.Incoming[I]];
        else if (Plan.KeepDefeated[I])
        {
            FReditusBattleHUDUnit& Data=DisplaySlots[I];
            if (IsValid(Data.Unit)) Data=ReadUnit(Data.Unit,CurrentActor,false);
            else Data.Unit=nullptr;
            Data.HP=0.f;
            Data.ATBPercent=0.f;
            Data.bReadyForCommands=false;
            Data.bCanAct=false;
            Data.bQueued=false;
            Data.bOverdriveEntered=false;
        }
        else DisplaySlots[I]=FReditusBattleHUDUnit();
    }
}

void UReditusBattleHUDPresenterComponent::ReleaseAggroIndicators()
{
    for (const auto& Entry:OwnedAggroIndicators)
        if (USceneComponent* Component=Entry.Key.Get())
        {
            Component->SetHiddenInGame(Entry.Value.bHiddenInGame);
            Component->SetVisibility(Entry.Value.bVisible);
        }
    OwnedAggroIndicators.Reset();
}

void UReditusBattleHUDPresenterComponent::UpdateAggroIndicator(UObject* Battle)
{
    if (!IsValid(Battle))
    {
        ReleaseAggroIndicators();
        return;
    }

    const TArray<AActor*> ActiveParty=Actors(Battle,TEXT("playerUnits"));
    AActor* Leader=ReadAggroFocusTarget(GetOwner());
    if (!IsValid(Leader) || !ActiveParty.Contains(Leader))
    {
        // Keep the original >80% threshold for the overhead marker.
        Leader=nullptr;
        double Highest=0.0;
        const double PartyAggro=Number(GetOwner(),TEXT("Player Party Aggro"));
        if (PartyAggro>0.0)
            for (AActor* Unit:ActiveParty)
            {
                if (Number(Unit,TEXT("currentHP"))<=0.0 || Boolean(Unit,TEXT("IsDead?")) || Boolean(Unit,TEXT("Swallowed"))) continue;
                const double Aggro=Number(Unit,TEXT("Unit Aggro"));
                if (Aggro>Highest && Aggro/PartyAggro>0.8)
                {
                    Highest=Aggro;
                    Leader=Unit;
                }
            }
    }

    for (auto It=OwnedAggroIndicators.CreateIterator(); It; ++It)
    {
        USceneComponent* Component=It.Key().Get();
        if (Component && ActiveParty.Contains(Component->GetOwner()) &&
            ObjectValue(Component->GetOwner(),TEXT("AggroIndicator"))==Component) continue;
        if (Component)
        {
            Component->SetHiddenInGame(It.Value().bHiddenInGame);
            Component->SetVisibility(It.Value().bVisible);
        }
        It.RemoveCurrent();
    }
    for (AActor* Unit:ActiveParty)
    {
        auto* Indicator=Cast<USceneComponent>(ObjectValue(Unit,TEXT("AggroIndicator")));
        if (!IsValid(Indicator)) continue;
        const TWeakObjectPtr<USceneComponent> Key(Indicator);
        const bool bVisible=Boolean(Indicator,TEXT("bVisible"),true);
        const bool bHidden=Boolean(Indicator,TEXT("bHiddenInGame"));
        if (!OwnedAggroIndicators.Contains(Key))
            OwnedAggroIndicators.Add(Key,FAggroIndicatorVisibility{bVisible,bHidden});

        const bool bShow=Unit==Leader;
        if (bHidden==bShow) Indicator->SetHiddenInGame(!bShow);
        if (bShow && !bVisible) Indicator->SetVisibility(true);
    }
}

void UReditusBattleHUDPresenterComponent::RestoreLegacyEnemyComponents()
{
    for (const auto& Entry:HiddenLegacyEnemyComponents)
        if (USceneComponent* Component=Entry.Key.Get()) Component->SetHiddenInGame(Entry.Value);
    HiddenLegacyEnemyComponents.Reset();
}

void UReditusBattleHUDPresenterComponent::UpdateEnemyBadges(UObject* Battle,AActor* Target,bool bGroup)
{
    TArray<FReditusEnemyHUDView> Views;
    if (!bShowEnemyStatusBadges || !IsValid(Battle))
    {
        RestoreLegacyEnemyComponents();
        HUD->SetEnemyStatusViews(Views);
        return;
    }
    for (auto It=HiddenLegacyEnemyComponents.CreateIterator(); It; ++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    for (AActor* Enemy:Actors(Battle,TEXT("enemyUnits")))
    {
        // Keep the old Blueprint widgets and selection events alive, but replace their visuals.
        static const FName LegacyFields[]={TEXT("EnemyUnitWidget"),TEXT("TargetIconWidget"),TEXT("ParticleSystem")};
        for (FName Field:LegacyFields)
            if (auto* Component=Cast<USceneComponent>(ObjectValue(Enemy,Field)))
            {
                const TWeakObjectPtr<USceneComponent> Key(Component);
                const bool bHidden=Boolean(Component,TEXT("bHiddenInGame"));
                if (!HiddenLegacyEnemyComponents.Contains(Key))
                    HiddenLegacyEnemyComponents.Add(Key,bHidden);
                if (!bHidden) Component->SetHiddenInGame(true);
            }
        if (Number(Enemy,TEXT("currentHP"))<=0 || Boolean(Enemy,TEXT("IsDead?"))) continue;
        FReditusEnemyHUDView& View=Views.AddDefaulted_GetRef();
        View.Unit=Enemy;
        View.Sprite=Cast<UPrimitiveComponent>(ObjectValue(Enemy,TEXT("Pixel2D")));
        const auto IsRenderVisible=[](UPrimitiveComponent* Component)
        {
            return IsValid(Component) && Component->IsVisible() && !Boolean(Component,TEXT("bHiddenInGame"));
        };
        if (!IsRenderVisible(View.Sprite))
            View.Sprite=Cast<UPrimitiveComponent>(ObjectValue(Enemy,TEXT("SkeletalMesh")));
        if (!IsRenderVisible(View.Sprite)) View.Sprite=nullptr;
        View.FallbackAnchor=Cast<USceneComponent>(ObjectValue(Enemy,TEXT("EnemyUnitWidget")));
        View.MaxStamina=FMath::Max(0,static_cast<int32>(Number(Enemy,TEXT("MaxStamina"))));
        View.Stamina=FMath::Clamp(static_cast<int32>(Number(Enemy,TEXT("CurrentStamina"))),0,View.MaxStamina);
        View.bTargeted=Enemy==Target || (bGroup && DraftIcons.Contains(TWeakObjectPtr<AActor>(Enemy)));
        ReadEnemyEffects(Enemy,View.Effects);
    }
    HUD->SetEnemyStatusViews(Views);
}

bool UReditusBattleHUDPresenterComponent::ShowExecutingEnemyAction(const TArray<AActor*>& Enemies,AActor*& AnnouncedOverdrive)
{
    AnnouncedOverdrive=nullptr;
#if REDITUS_HUD_HAS_ATB
    const auto* ATB=RunningATB(GetOwner());
    if (!ATB || !IsValid(HUD)) return false;

    FReditusATBAction Action;
    AActor* Enemy=nullptr;
    for (AActor* Unit:Enemies)
    {
        const auto Phase=ATB->GetUnitState(Unit).Phase;
        if (Phase!=EReditusATBPhase::Executing && Phase!=EReditusATBPhase::Preparing && Phase!=EReditusATBPhase::Queued) continue;
        FReditusATBAction Candidate;
        if (!ATB->GetPendingAction(Unit,Candidate)) continue;
        // Keep the current attack visible. Otherwise announce the next
        // Overdrive while the player can still interrupt it with stagger.
        if (Phase!=EReditusATBPhase::Executing && (Enemy || !Candidate.bEnemyOverdrive)) continue;
        Action=MoveTemp(Candidate);
        Enemy=Unit;
        if (Phase==EReditusATBPhase::Executing) break;
    }
    if (!Enemy || (Action.Kind!=EReditusATBActionKind::Attack && Action.Kind!=EReditusATBActionKind::Skill)) return false;

    FText Label;
    UObject* Icon=nullptr;
    int32 Element=INDEX_NONE;
    if (Action.Kind==EReditusATBActionKind::Attack)
    {
        Label=NSLOCTEXT("ReditusHUD","EnemyRegularAttack","Attack");
        Element=static_cast<int32>(Number(Enemy,TEXT("AttackElement"),INDEX_NONE));
    }
    else
    {
        if (!Action.ActionID.IsNone())
        {
            if (!IsValid(SkillDescriptions) && GetWorld() && GetWorld()->IsGameWorld())
                SkillDescriptions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
            Label=TableText(SkillDescriptions,Action.ActionID,TEXT("DisplayName"));
            Icon=TableThumbnail(SkillDescriptions,Action.ActionID);
            Element=FHUDTableRow(SkillDescriptions,Action.ActionID).Int(TEXT("AttackElement"));
        }
        if (UClass* SkillClass=Action.LegacyClass.Get())
        {
            UObject* Defaults=SkillClass->GetDefaultObject();
            if (Label.IsEmpty())
                if (const auto* Name=CastField<FTextProperty>(Property(Defaults,TEXT("name"))))
                    Label=Name->GetPropertyValue_InContainer(Defaults);
            if (Element==INDEX_NONE)
                Element=static_cast<int32>(Number(Defaults,TEXT("Attack Element"),INDEX_NONE));
        }
        if (Label.IsEmpty())
            Label=Action.ActionID.IsNone() ? NSLOCTEXT("ReditusHUD","EnemySkill","Skill") : FText::FromName(Action.ActionID);
    }

    // Keep authored skill thumbnails, otherwise use the same element art as core previews.
    if (!Icon && Element >= 0)
    {
        if (UTexture2D* const* Cached = ActionElementTextures.Find(Element)) Icon = *Cached;
        else if (UTexture2D* Texture = ReditusElementIcon::Load(Element))
        {
            ActionElementTextures.Add(Element, Texture);
            Icon = Texture;
        }
    }
    if (Action.bEnemyOverdrive && !Action.bExecutionDispatched)
    {
        AnnouncedOverdrive=Enemy;
        Label=FText::Format(NSLOCTEXT("ReditusHUD","EnemyOverdriveWarning","{0} prepares Overdrive  •  {1}  •  {2} AMP"),
            Title(Enemy),Label,FText::AsNumber(Action.AmpCommitted));
    }
    HUD->SetActionAnnouncement(Label,ThumbnailBrush(Icon),true);
    return true;
#else
    return false;
#endif
}

void UReditusBattleHUDPresenterComponent::RefreshBattleHUD()
{
    if (!IsValid(HUD) || bRefreshing) return;
    TGuardValue<bool> Guard(bRefreshing,true);
    AActor* Controller=GetOwner();
    ReditusAnalyze::Refresh(*HUD,Controller,Boolean(Controller,TEXT("isBattleOver")) ? nullptr : ObjectValue(Controller,TEXT("currentBattle")));
    if (Boolean(Controller,TEXT("isBattleOver")))
    {
        ReleaseAggroIndicators();
        // Leave the legacy backing UI alive until Blueprint exit logic returns.
        if (!bTrackingEncounter) DestroyBattleHUD();
        return;
    }
    UObject* Battle=ObjectValue(Controller,TEXT("currentBattle"));
    if (bRouteLegacyCommands) TrackLegacyEncounter(Cast<AActor>(Battle));
    bool bGuideCampHack = false;
#if REDITUS_HUD_HAS_ATB
    UWorld* World = Controller->GetWorld();
    if (World && (World->GetMapName().EndsWith(TEXT("RediitCamp")) || World->GetMapName().EndsWith(TEXT("RediitCampV2"))) && RunningATB(Controller)
        && ReditusHackTargeting::HasFlag(Player, TEXT("AirloftHackTutorial"))
        && UReditusPartyRosterView::CanRecruitRobot(Player))
    {
        APlayerController* LocalController = nullptr;
        auto* Lessons = ReditusMovementPrompt::FindSubsystem(Controller, LocalController);
        bGuideCampHack = Lessons && !Lessons->AreTutorialsSuppressed() &&
            !Lessons->HasCompletedLesson(*World, EReditusTutorialLesson::Hack)
            && Names(Player, TEXT("UnlockedPartyCharacterIDs")).Contains(HackCharacterID)
            && Actors(Battle, TEXT("enemyUnits")).ContainsByPredicate([this](const AActor* Enemy)
            {
                return IsValid(Enemy) && Enemy->GetClass()->GetFName()==TEXT("BP_BucketOfBolts_C")
                    && ReditusHackTargeting::CanChooseTarget(Enemy, Player);
            });
    }
#endif
    HUD->SetCampHackGuide(bGuideCampHack);
    // Enemy skill preparation also calls battleUI before any list has opened.
    // Keep the backing root available from HUD creation's first game-world refresh.
    if (bReadLegacyBattle && bRouteLegacyCommands && IsValid(Battle))
        EnsureLegacyMenuRoot(Cast<AActor>(ObjectValue(Controller,TEXT("currentAttackingUnit"))));
#if REDITUS_HUD_HAS_ATB
    if (RefreshHackScene(this, HUD, Player, Controller, Battle, PartyMemberSkillDefinitions))
    {
        ClearEnemyMenuSlowdown();
        SynchronizeCommandSelectionEffects(nullptr);
        HUD->SetCommandsEnabled(false);
        HUD->SetTargetSelectionActive(false);
        return;
    }
#endif
    if (!bExplicitParty)
    {
        PartyUnits=Actors(Battle,TEXT("playerUnits"));
    }
    PartyUnits.RemoveAll([](AActor* Actor){return !IsValid(Actor);});
    if (PartyUnits.Num()>ReditusHUDPolicy::MaxActiveUnits)
    {
        if (!bWarnedPartyOverflow)
            UE_LOG(LogReditusBattleHUD,Warning,TEXT("Battle HUD received %d active player units; the supported maximum is four. Pass active combatants, with reserves in the Change Party list."),PartyUnits.Num());
        bWarnedPartyOverflow=true;
        PartyUnits.SetNum(ReditusHUDPolicy::MaxActiveUnits);
    }
    else bWarnedPartyOverflow=false;
    for (auto It=Readiness.CreateIterator(); It; ++It) if (!IsValid(It.Key())) It.RemoveCurrent();
    ReconcileATBCommandContext();
    if (!IsValid(HUD) || !IsValid(Controller)) return;
    AActor* ExecutingActor=Cast<AActor>(ObjectValue(Controller,TEXT("currentAttackingUnit")));
    bool bUsingATB=false;
    AActor* CurrentActor=CommandOwner(Controller,&bUsingATB);
#if REDITUS_HUD_HAS_ATB
    if (bUsingATB && HUD->IsMenuOpen())
        if (const auto* ATB=RunningATB(Controller))
            if (ATB->IsUnitStaggered(HUD->GetSelectedUnit()))
            {
                ClearNativeMenu();
                ClearATBListTargeting();
                HUD->CloseListMenu();
            }
    if (bDraftActive && (!bUsingATB || !IsValid(CurrentActor) || CurrentActor!=DraftOwner.Get() ||
        Number(CurrentActor,TEXT("currentHP"))<=0.0 ||
        RunningATB(Controller)->GetUnitState(CurrentActor).CycleToken!=DraftCycle))
        ClearATBListTargeting();
#endif
    const bool IsPartyActor=PartyUnits.Contains(CurrentActor);
    bool bRecruiting=false;
#if REDITUS_HUD_HAS_ATB
    bRecruiting=bUsingATB && ReditusHackTargeting::IsRecruitmentActive(Player);
    if (bUsingATB)
    {
        if (IsPartyActor) AdoptLegacyAllyTargeting(CurrentActor);
        SynchronizeCommandSelectionEffects(IsPartyActor ? CurrentActor : nullptr);
    }
#endif
    const bool OwnsLegacyCommand=bUsingATB || !Property(Controller,TEXT("CurrentCommandUnit")) || ObjectValue(Controller,TEXT("CurrentCommandUnit"))==CurrentActor;
    const int32 LegacySelection=static_cast<int32>(Number(CurrentActor,TEXT("SelectType"),-1.0));
    const int32 BattleMode=static_cast<int32>(Number(Controller,TEXT("BattleInputMode"),-1.0));
    // Use the unit's finer selection state as well as the controller mode.
    // The legacy graph can remain in CommandMenu while selecting a target.
    HUD->SetReactionWindow(IsValid(ExecutingActor) && !PartyUnits.Contains(ExecutingActor));
    TryCaptureNativeMenu();
    if (NativeMenuSource && (!IsValid(NativeMenuOwner) || CurrentActor!=NativeMenuOwner || Number(NativeMenuOwner,TEXT("currentHP"))<=0.0))
    {
        // A stale list is presentation cleanup, not the player's Back action.
        // Its legacy Cancel handler can restart the new current unit's turn.
        ClearNativeMenu();
        HUD->CloseListMenu();
    }
    bool CommandWindow=false;
    if (bUsingATB)
        CommandWindow=IsPartyActor && Number(CurrentActor,TEXT("currentHP"))>0.0 &&
            !Boolean(CurrentActor,TEXT("isInputBlocked")) &&
            ReditusHUDInputPolicy::LegacyCommandSurface(true,LegacySelection);
    else if (bExplicitCommandWindow) CommandWindow=bCommandWindowEnabled;
    else
    {
        UObject* OldActions=ObjectValue(Controller,TEXT("BattleActionsUI"));
        const FProperty* Mode=Property(Controller,TEXT("BattleInputMode"));
        if (Mode) CommandWindow=Number(Controller,TEXT("BattleInputMode"))==CommandMenuModeValue;
        else
        {
            CommandWindow=Boolean(OldActions,TEXT("IsShown?"));
        }
        // Specialized Party/Hack/target menus block the original actions UI.
        // Keep their face-button input instead of reopening the native cross.
        CommandWindow=ReditusHUDInputPolicy::LegacyCommandSurface(CommandWindow,LegacySelection) &&
            IsPartyActor && !Boolean(OldActions,TEXT("isUIInputBlocked"));
    }
    const bool bNativeOnlyMenu=bUsingATB && HUD->IsNativeListOpen() && IsNativeOnlyMenu();
    if ((NativeMenuSource || bNativeOnlyMenu) && IsValid(NativeMenuOwner) && CurrentActor==NativeMenuOwner) CommandWindow=true;
    if (IsValid(PendingMenuOwner) && CurrentActor==PendingMenuOwner && HUD->IsNativeListOpen()) CommandWindow=true;
    if (bRouteLegacyCommands && !OwnsLegacyCommand) CommandWindow=false;
    const bool bReservePickerOpen=IsValid(ObjectValue(Controller,TEXT("Unit To Destroy")));
    if (bReservePickerOpen || bRecruiting) CommandWindow=false;
    const bool TargetWindow=!bReservePickerOpen && !bRecruiting && (bUsingATB || bRouteLegacyCommands || !bExplicitCommandWindow) && !NativeMenuSource && !PendingMenuOwner && !HUD->IsMenuOpen() &&
        ReditusHUDInputPolicy::LegacyTargetSurface(IsPartyActor && OwnsLegacyCommand,Number(CurrentActor,TEXT("currentHP"))>0.0,
            Boolean(CurrentActor,TEXT("isInputBlocked")),LegacySelection,BattleMode);
    if (TargetWindow) CommandWindow=false;
    // The command cross owns no party target markers. This also cleans up
    // a marker that the legacy executor made visible after the draft closed.
    if (bUsingATB && CommandWindow && !HUD->IsMenuOpen()) ClearPartyTargetIcons(Battle);
    if (HUD->IsTargetSelectionActive() && !TargetWindow) { bExplicitTarget=false; ExplicitEnemyTarget.Reset(); }
    HUD->SetTargetSelectionActive(TargetWindow);
    UpdateDisplaySlots(Battle,CurrentActor,CommandWindow);
    UpdateAggroIndicator(Battle);
    HUD->SetPartySnapshot(DisplaySlots);
    TArray<AActor*> ReadyOrder;
#if REDITUS_HUD_HAS_ATB
    if (const auto* ATB=RunningATB(Controller))
        for (const FReditusATBUnitView& State : ATB->GetUnitStates())
            if (PartyUnits.Contains(State.Unit) && ATB->CanIssueCommands(State.Unit)) ReadyOrder.Add(State.Unit);
#endif
    HUD->SetReadyUnitOrder(ReadyOrder);
    if (bUsingATB || bFollowLegacyTurnSelection)
        ReditusHUDPolicy::FollowChangedTurn(TWeakObjectPtr<AActor>(CurrentActor),PreviousLegacyUnit,IsPartyActor,
            [this](TWeakObjectPtr<AActor> Candidate) { return HUD->SelectReadyUnit(Candidate.Get()); });
    else PreviousLegacyUnit.Reset();
    HUD->SetCommandsEnabled(CommandWindow);
#if REDITUS_HUD_HAS_ATB
    // Play when this unit actually owns command input, not when another
    // character becomes ready in the background or the player backs out of a list.
    if (bUsingATB && CommandWindow && IsPartyActor && IsValid(HUD) && !HUD->IsMenuOpen() &&
        !HUD->bInputSuspended && !UGameplayStatics::IsGamePaused(this) && HUD->GetSelectedUnit()==CurrentActor)
        if (const auto* ATB=RunningATB(Controller))
        {
            const FReditusATBUnitView State=ATB->GetUnitState(CurrentActor);
            if (State.Phase==EReditusATBPhase::Ready)
            {
                const TWeakObjectPtr<AActor> UnitKey(CurrentActor);
                const int32* LastCycle=LastTurnCueCycles.Find(UnitKey);
                if (!LastCycle || *LastCycle!=State.CycleToken)
                {
                    LastTurnCueCycles.Add(UnitKey,State.CycleToken);
                    HUD->PlayTurnReadyCue();
                }
            }
        }
#endif
    if (NativeMenuSource) RefreshNativeMenuEntries(false);
    if (bRecruiting) ClearEnemyMenuSlowdown();
    else UpdateEnemyMenuSlowdown(Battle,CurrentActor);
    // Keep native list selection independent of mutable legacy action targets.
    AActor* Target=TargetWindow ? (bDraftActive ? DraftTarget.Get() : bExplicitTarget ? ExplicitEnemyTarget.Get() :
        Cast<AActor>(ObjectValue(CurrentActor,TEXT("currentTarget")))) : nullptr;
    const bool bGroup=TargetWindow && bDraftActive && bDraftGroup;
    UpdateEnemyBadges(Battle,Target,bGroup);
    if (!bExplicitTarget)
    {
        if (bGroup)
            HUD->SetTargetLabel(NSLOCTEXT("ReditusHUD","GroupTarget","ALL TARGETS"));
        else if (IsValid(Target)) HUD->SetTargetedEnemy(Target);
        else HUD->ClearTargetLabel();
    }
    if (!bExplicitSpeed && IsValid(Player)) HUD->SetDisplayedBattleSpeed(static_cast<float>(Number(Player,TEXT("BattleSpeed"),1.0)));
    const bool bWasShowingEnemyATBAnnouncement=bShowingEnemyATBAnnouncement;
    const auto WarningEnemies=Actors(Battle,TEXT("enemyUnits"));
    AActor* AnnouncedOverdrive=nullptr;
    bShowingEnemyATBAnnouncement=ShowExecutingEnemyAction(WarningEnemies,AnnouncedOverdrive);
    HUD->SetOverdriveWarning(EnemyOverdriveWarning(WarningEnemies,AnnouncedOverdrive));
    if (!bShowingEnemyATBAnnouncement && bReadLegacyBattle && bMirrorLegacyActionAnnouncement)
    {
        UUserWidget* Announcement=ChildMenu(ObjectValue(Controller,TEXT("battleUI")),TEXT("BP_ShowAttackElement"));
        if (IsValid(Announcement))
        {
            const ESlateVisibility SourceVisibility=Announcement->GetVisibility();
            const bool Shown=SourceVisibility!=ESlateVisibility::Hidden && SourceVisibility!=ESlateVisibility::Collapsed;
            FSlateBrush ElementIcon;
            if (UImage* SourceIcon=Cast<UImage>(NamedWidget(Announcement,TEXT("SkillElement"))))
                if (SourceIcon->GetVisibility()!=ESlateVisibility::Hidden && SourceIcon->GetVisibility()!=ESlateVisibility::Collapsed)
                    ElementIcon=SourceIcon->Brush;
            const FText AnnouncementLabel=WidgetText(Announcement,TEXT("SkillName"));
            UObject* ActiveSkill=ObjectValue(Controller,TEXT("currentSkill"));
            FName ActiveSkillID=NameValue(ActiveSkill,TEXT("SkillID"));
            // Player selection already stores its row ID on the acting unit;
            // legacy skill actors do not always receive their own SkillID.
            if (ActiveSkillID.IsNone()) ActiveSkillID=NameValue(ExecutingActor,TEXT("currentSkill"));
            FTextProperty* SkillNameField=CastField<FTextProperty>(Property(ActiveSkill,TEXT("name")));
            // Only override a notice belonging to this active skill. A regular-attack
            // notice must retain its AttackElement-to-texture mapping.
            if (Shown && IsValid(ActiveSkill) && !ActiveSkillID.IsNone() && SkillNameField &&
                AnnouncementLabel.EqualTo(SkillNameField->GetPropertyValue_InContainer(ActiveSkill)))
            {
                if (!IsValid(SkillDescriptions) && GetWorld() && GetWorld()->IsGameWorld())
                    SkillDescriptions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
                if (UObject* ConfiguredIcon=TableThumbnail(SkillDescriptions,ActiveSkillID))
                    ElementIcon=ThumbnailBrush(ConfiguredIcon);
            }
            HUD->SetActionAnnouncement(AnnouncementLabel,ElementIcon,Shown);
        }
        else HUD->ClearActionAnnouncement();
    }
    else if (!bShowingEnemyATBAnnouncement && bWasShowingEnemyATBAnnouncement)
        HUD->ClearActionAnnouncement();
    if (bHideLegacyActionsWidget)
    {
        if (UWidget* Old=Cast<UWidget>(ObjectValue(Controller,TEXT("BattleActionsUI"))))
        {
            const int32 Index=HiddenLegacyWidgets.IndexOfByKey(Old);
            if (Index==INDEX_NONE)
            {
                HiddenLegacyWidgets.Add(Old);
                PreviousLegacyVisibility.Add(Old->GetVisibility());
            }
            Old->SetVisibility(ESlateVisibility::Hidden);
        }
    }
    for (UWidget* Widget : HiddenLegacyWidgets) if (IsValid(Widget)) Widget->SetVisibility(ESlateVisibility::Hidden);
    for (UWidget* Widget : SuppressedMenuWidgets) if (IsValid(Widget)) { Widget->SetVisibility(ESlateVisibility::HitTestInvisible); Widget->SetRenderOpacity(0.f); }
    if (IsValid(HostedLegacyRoot)) { HostedLegacyRoot->SetVisibility(ESlateVisibility::HitTestInvisible); HostedLegacyRoot->SetRenderOpacity(0.f); }
}

void UReditusBattleHUDPresenterComponent::SetTargetedEnemy(AActor* Enemy)
{
    bExplicitTarget=true;
    ExplicitEnemyTarget=Enemy;
    if (HUD) HUD->SetTargetedEnemy(Enemy);
}
void UReditusBattleHUDPresenterComponent::SetTargetGroupLabel(FText Label)
{
    bExplicitTarget=true;
    ExplicitEnemyTarget.Reset();
    if (HUD) HUD->SetTargetLabel(Label);
}
void UReditusBattleHUDPresenterComponent::FollowLegacyTarget() { bExplicitTarget=false; ExplicitEnemyTarget.Reset(); RefreshBattleHUD(); }
void UReditusBattleHUDPresenterComponent::SetDisplayedBattleSpeed(float Multiplier)
{
    bExplicitSpeed=true;
    if (HUD) HUD->SetDisplayedBattleSpeed(Multiplier);
}

void UReditusBattleHUDPresenterComponent::SetLegacyWidgetsToHide(const TArray<UWidget*>& Widgets)
{
    for (int32 I=0; I<HiddenLegacyWidgets.Num(); ++I)
        if (IsValid(HiddenLegacyWidgets[I]) && PreviousLegacyVisibility.IsValidIndex(I))
            HiddenLegacyWidgets[I]->SetVisibility(PreviousLegacyVisibility[I]);
    HiddenLegacyWidgets.Reset(); PreviousLegacyVisibility.Reset();
    for (UWidget* Widget : Widgets)
        if (IsValid(Widget) && Widget!=HUD && !HiddenLegacyWidgets.Contains(Widget))
        {
            HiddenLegacyWidgets.Add(Widget);
            PreviousLegacyVisibility.Add(Widget->GetVisibility());
            Widget->SetVisibility(ESlateVisibility::Hidden);
        }
}

bool UReditusBattleHUDPresenterComponent::HandleCommand(AActor* Unit,EReditusHUDCommand Command)
{
    if (Command==EReditusHUDCommand::Run)
    {
        if (IsRunBlocked()) return false;
        if (IsTrainingBattle()) return OpenTrainingMenu(Unit);
    }
    const ReditusHUDInputPolicy::CommandRoute Route=ReditusHUDInputPolicy::ChooseCommandRoute(bRouteLegacyCommands,OnCommandRequested.IsBound());
    if (Route==ReditusHUDInputPolicy::CommandRoute::Legacy) return ExecuteLegacyCommand(Unit,Command);
    if (Route==ReditusHUDInputPolicy::CommandRoute::Blueprint)
    {
        LastRouteStatus=TEXT("Forwarded to Blueprint OnCommandRequested override");
        if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
        OnCommandRequested.Broadcast(Unit,Command);
        return true;
    }
    LastRouteStatus=TEXT("Route Legacy Commands is disabled and OnCommandRequested has no Blueprint handler");
    if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Warning,TEXT("%s"),*LastRouteStatus);
    return false;
}

bool UReditusBattleHUDPresenterComponent::ExecuteLegacyCommand(AActor* Unit,EReditusHUDCommand Command)
{
    if (!IsValid(Unit) || bRouting) return false;
    if (Command==EReditusHUDCommand::Run && IsRunBlocked()) return false;
    if (IsEscapeInputLocked() && Command!=EReditusHUDCommand::CycleBattleSpeed) return false;
    // Never promote a future ready entry by writing currentAttackingUnit.
    // Legacy commands are permitted only for the unit the existing controller owns.
    AActor* CurrentActor=CommandOwner(GetOwner());
    if (CurrentActor!=Unit)
    {
        LastRouteStatus=FString::Printf(TEXT("Command owner mismatch: selected=%s current=%s"),*GetNameSafe(Unit),*GetNameSafe(CurrentActor));
        if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
        return false;
    }
    if (Command==EReditusHUDCommand::Run && IsTrainingBattle()) return OpenTrainingMenu(Unit);
    if (Command==EReditusHUDCommand::Run && EscapeSettings.bEnabled && RunningATB(GetOwner()))
        return StartEscapeAttempt(Unit);
    FName Function;
    switch (Command)
    {
    case EReditusHUDCommand::Attack: Function=TEXT("SelectEnemy"); break;
    case EReditusHUDCommand::Tech: Function=TEXT("TechPressed"); break;
    case EReditusHUDCommand::Items: Function=TEXT("UseItem"); break;
    case EReditusHUDCommand::Defend: Function=TEXT("Defend"); break;
    case EReditusHUDCommand::Overdrive:
        if (!Boolean(Unit,TEXT("CanEnterOverdrive")) || !Boolean(Unit,TEXT("OverdriveEntered"))) return false;
        Function=TEXT("Overdrive"); break;
    case EReditusHUDCommand::Hack:
        if (NameValue(Unit,TEXT("CharacterID"))!=HackCharacterID) return false;
#if REDITUS_HUD_HAS_ATB
        if (IsValid(HUD) && RunningATB(GetOwner()))
        {
            TGuardValue<bool> Guard(bRouting,true);
            if (!IsValid(SkillDescriptions))
                SkillDescriptions=LoadObject<UDataTable>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_Skills.DT_Skills"));
            const FName HackID(TEXT("Hack"));
            const FHUDTableRow Row(SkillDescriptions,HackID);
            FText Message;
            if (!Row.Class(TEXT("LegacySkill")))
                Message=NSLOCTEXT("ReditusHUD","HackUnavailable","Hack is unavailable.");
            else if (Number(Unit,TEXT("currentMP"))<Row.Int(TEXT("MPCost")))
                Message=NSLOCTEXT("ReditusHUD","HackNeedsMP","Airloft needs more MP to use Hack.");
            else if (!CanUseATBListEntry(Unit,Command,Row) || Boolean(Unit,TEXT("isInputBlocked")) ||
                Boolean(Unit,TEXT("Is Confused")) || Boolean(Unit,TEXT("IsBerserk??")))
                Message=NSLOCTEXT("ReditusHUD","HackCannotUse","Airloft cannot use Hack right now.");
            else if (!UReditusPartyRosterView::CanRecruitRobot(Player))
                Message=NSLOCTEXT("ReditusHUD","HackRosterFull","No room for another robot. Free a slot in Party before using Hack.");
            else if (BeginATBListTargeting(Unit,HackID,Command)) return true;
            else Message=NSLOCTEXT("ReditusHUD","HackNoTargets","No eligible robots in this battle.");

            ClearNativeMenu();
            NativeMenuOwner=Unit;
            NativeMenuCommand=Command;
            HUD->ShowListStatus(NSLOCTEXT("ReditusHUD","HackHeading","HACK"),Message);
            RefreshBattleHUD();
            return true;
        }
#endif
        Function=TEXT("HackPressed"); break;
    case EReditusHUDCommand::Run: Function=TEXT("Run"); break;
    default: return false;
    }
    BeginNativeMenu(Unit,Command);
    TGuardValue<bool> Guard(bRouting,true);
    const bool Success=CallNoArgumentEvent(Unit,Function);
    if (Success && IsValid(HUD)) RecoverMenuPreparation(Unit,Command);
    if (!Success)
    {
        bAwaitingNativeMenu=false;
        if (IsValid(HUD) && PendingMenuOwner==Unit)
            HUD->ShowListStatus(FText::FromString(Command==EReditusHUDCommand::Items ? TEXT("ITEMS") : Command==EReditusHUDCommand::Overdrive ? TEXT("OVERDRIVE") : TEXT("SKILLS")),
                NSLOCTEXT("ReditusHUD","ChoiceCommandUnavailable","Choices are unavailable. Press Back to return."));
    }
    LastRouteStatus=FString::Printf(TEXT("%s: %s on %s"),Success ? TEXT("Called") : TEXT("Missing event"),*Function.ToString(),*GetNameSafe(Unit));
    if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
    if (!Success) UE_LOG(LogReditusBattleHUD,Warning,TEXT("HUD could not call %s on %s. Bind OnCommandRequested for this command."),*Function.ToString(),*GetNameSafe(Unit));
    RefreshBattleHUD();
    return Success;
}

AActor* UReditusBattleHUDPresenterComponent::FindTimedAttackOwner() const
{
    const auto HasOpenWindow=[this](AActor* Unit)
    {
        // E_SelectType::RegularAttack is 5 in both timed-attack Blueprints.
        return IsValid(Unit) && PartyUnits.Contains(Unit) && Number(Unit,TEXT("currentHP"))>0.0 &&
            !Boolean(Unit,TEXT("isStun")) && !Boolean(Unit,TEXT("Staggered")) && !Boolean(Unit,TEXT("IsSleeping")) &&
            Number(Unit,TEXT("SelectType"),-1.0)==5.0 && Boolean(Unit,TEXT("TimedAttackOpportunity"));
    };
#if REDITUS_HUD_HAS_ATB
    if (const auto* ATB=RunningATB(GetOwner()))
    {
        AActor* EndingAttack=nullptr;
        for (const FReditusATBUnitView& State:ATB->GetUnitStates())
        {
            // The unit waiting for menu input can differ from the actor
            // whose action owns the execution lane.
            const bool bExecuting=State.Phase==EReditusATBPhase::Executing;
            if (!bExecuting && State.Phase!=EReditusATBPhase::CycleEnd) continue;
            FReditusATBAction Action;
            const bool bOwnsWindow=HasOpenWindow(State.Unit) && ATB->GetPendingAction(State.Unit,Action) &&
                Action.Kind==EReditusATBActionKind::Attack;
            if (bExecuting) return bOwnsWindow ? State.Unit : nullptr;
            if (bOwnsWindow) EndingAttack=State.Unit;
        }
        // Some legacy attacks acknowledge their main hit before the animation
        // closes the bonus window. CycleEnd still owns the lane until acknowledged.
        return EndingAttack;
    }
#endif
    AActor* LegacyAttacker=Cast<AActor>(ObjectValue(GetOwner(),TEXT("currentAttackingUnit")));
    return HasOpenWindow(LegacyAttacker) ? LegacyAttacker : nullptr;
}

bool UReditusBattleHUDPresenterComponent::ForwardGameplayInput(FName ActionName,FKey Key)
{
    if (!IsValid(HUD) || bRouting) return false;
    if (IsEscapeInputLocked() && ActionName!=HUD->InputActions.Speed) return true;
    TGuardValue<bool> Guard(bRouting,true);
#if REDITUS_HUD_HAS_ATB
    AActor* BattleController=GetOwner();
    if (ReditusHackTargeting::IsRecruitmentActive(Player))
        return RouteHackDialogueInput(BattleController, Player, ActionName);
    if (!ActionName.IsNone() && ActionName==HUD->InputActions.ChangeParty && RunningATB(BattleController))
    {
        AActor* Unit=CommandOwner(BattleController);
        if (IsValid(Unit) && Unit==HUD->GetSelectedUnit() && !HUD->bInputSuspended &&
            !HUD->IsMenuOpen() && !HUD->IsTargetSelectionActive() &&
            !UGameplayStatics::IsGamePaused(this) && !Boolean(BattleController,TEXT("isBattleOver")))
        {
            ClearNativeMenu();
            NativeMenuOwner=Unit;
            NativeMenuCommand=EReditusHUDCommand::ChangeParty;
            RefreshNativeMenuEntries(true);
            RefreshBattleHUD();
        }
        return true;
    }
#endif
    if (!ActionName.IsNone() && ActionName==HUD->InputActions.TimedAttack)
    {
        AActor* Attacker=FindTimedAttackOwner();
        const bool bForwarded=ExecuteInputAction(Attacker,ActionName,Key,true);
        if (bLogCommandRouting)
            UE_LOG(LogReditusBattleHUD,Log,TEXT("Timed attack input on %s: %s"),*GetNameSafe(Attacker),
                bForwarded ? TEXT("forwarded") : Attacker ? TEXT("no bound input action") : TEXT("no open attack window"));
        return bForwarded;
    }
    AdoptLegacyAllyTargeting(CommandOwner(GetOwner()));
    if (RouteATBListTargetInput(ActionName))
    {
        RefreshBattleHUD();
        return true;
    }
    bool Routed=false;
    AActor* InputOwner=nullptr;
    if (ActionName==HUD->InputActions.Block || ActionName==HUD->InputActions.Speed)
    {
        Routed=ExecuteInputAction(Player,ActionName,Key);
        if (Routed) InputOwner=Player;
    }
    else
    {
        AActor* Unit=HUD->GetSelectedUnit();
        AActor* Current=CommandOwner(GetOwner());
#if REDITUS_HUD_HAS_ATB
        // A cached widget snapshot may predate a hit by one frame. Do not let
        // its input fall through to controller bindings for an incapacitated owner.
        if (RunningATB(GetOwner()) && (!IsValid(Current) || Unit!=Current)) return false;
#endif
        if (IsValid(Unit) && Unit==Current)
        {
#if REDITUS_HUD_HAS_ATB
            // Legacy up/down call actionsUI outside the target-selection branch.
            if (RunningATB(GetOwner()) && (ActionName==TEXT("MenuUp") || ActionName==TEXT("MenuDown")) &&
                Number(Unit,TEXT("SelectType"),-1.0)!=1.0 && !IsValid(ObjectValue(Unit,TEXT("actionsUI"))))
                return true;
#endif
            if (ActionName==HUD->InputActions.ChangeParty) CallNoArgumentEvent(Unit,TEXT("Reset Input"));
            Routed=ExecuteInputAction(Unit,ActionName,Key);
            if (Routed) InputOwner=Unit;
        }
        if (!Routed) { Routed=ExecuteInputAction(Player,ActionName,Key); if (Routed) InputOwner=Player; }
    }
    if (!Routed && OnUnroutedGameplayInput.IsBound())
    {
        OnUnroutedGameplayInput.Broadcast(ActionName,Key);
        Routed=true;
        InputOwner=GetOwner();
    }
    AActor* SelectedActor=IsValid(HUD) ? HUD->GetSelectedUnit() : nullptr;
    LastRouteStatus=FString::Printf(TEXT("%s input %s; receiver=%s; selected=%s; current=%s; command owner=%s; SelectType=%d; input blocked=%d; target set=%d"),Routed ? TEXT("Forwarded") : TEXT("Unrouted"),
        *ActionName.ToString(),*GetNameSafe(InputOwner),*GetNameSafe(SelectedActor),*GetNameSafe(ObjectValue(GetOwner(),TEXT("currentAttackingUnit"))),
        *GetNameSafe(CommandOwner(GetOwner())),static_cast<int32>(Number(SelectedActor,TEXT("SelectType"),-1.0)),
        Boolean(SelectedActor,TEXT("isInputBlocked")),Boolean(SelectedActor,TEXT("TargetSet")));
    if (bLogCommandRouting || (!Routed && ActionName==TEXT("MenuConfirm"))) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
    RefreshBattleHUD();
    return Routed;
}

bool UReditusBattleHUDPresenterComponent::SelectCommandUnit(AActor* Unit)
{
    if (IsEscapeInputLocked()) return false;
#if REDITUS_HUD_HAS_ATB
    AActor* Controller=GetOwner();
    if (auto* ATB=RunningATB(Controller))
    {
        AActor* Previous=CommandOwner(Controller);
        if (Unit==Previous && IsValid(Unit)) return true; // Following an existing BP handoff.
        if (!IsValid(HUD) || !IsValid(Player) || bRouting || bRefreshing || Boolean(Controller,TEXT("isBattleOver")) ||
            UGameplayStatics::IsGamePaused(this) || HUD->bInputSuspended || !IsValid(Previous) ||
            !PartyUnits.Contains(Unit) || !ATB->CanIssueCommands(Unit) || HUD->IsMenuOpen() || HUD->IsTargetSelectionActive() ||
            NativeMenuSource || PendingMenuOwner || bDraftActive || Boolean(Previous,TEXT("isInputBlocked")) ||
            Number(Previous,TEXT("SelectType"),-1.0)!=3.0) return false;
        TGuardValue<bool> Guard(bRouting,true);
        // Only command ownership changes. currentAttackingUnit, saved targets,
        // preparation, AMP, statuses and cycle tokens belong to their live action.
        UObject* PreviousCommand=ObjectValue(Controller,TEXT("CurrentCommandUnit"));
        if (!SetObjectValue(Controller,TEXT("ATBCommandUnit"),Unit)) return false;
        if ((Property(Controller,TEXT("CurrentCommandUnit")) && !SetObjectValue(Controller,TEXT("CurrentCommandUnit"),Unit)) ||
            !SetSelectionValue(Unit,3))
        {
            SetObjectValue(Controller,TEXT("ATBCommandUnit"),Previous);
            SetObjectValue(Controller,TEXT("CurrentCommandUnit"),PreviousCommand);
            return false;
        }
        SetBoolValue(Previous,TEXT("isInputBlocked"),true);
        RestoreATBListCommands(Unit);
        CallNoArgumentEvent(Unit,TEXT("TargetReset"));
        Unit->EnableInput(Player);
        SynchronizeCommandSelectionEffects(CommandOwner(Controller));
        return CommandOwner(Controller)==Unit && ATB->CanIssueCommands(Unit);
    }
#endif
    return true;
}

void UReditusBattleHUDPresenterComponent::ReconcileATBCommandContext()
{
#if REDITUS_HUD_HAS_ATB
    AActor* Controller=GetOwner();
    const auto* ATB=RunningATB(Controller);
    if (!ATB || !IsValid(HUD) || !IsValid(Player) || bRouting || HUD->bInputSuspended ||
        ReditusHackTargeting::IsRecruitmentActive(Player) ||
        UGameplayStatics::IsGamePaused(this) || Boolean(Controller,TEXT("isBattleOver"))) return;
    const auto Eligible=[this,ATB](AActor* Unit)
    {
        return IsValid(Unit) && PartyUnits.Contains(Unit) && ATB->CanIssueCommands(Unit);
    };
    AActor* RawOwner=Cast<AActor>(ObjectValue(Controller,TEXT("ATBCommandUnit")));
    // The reserve picker owns the ally that opened it until confirm or cancel.
    AActor* ReservePickerOwner=Cast<AActor>(ObjectValue(Controller,TEXT("Unit To Destroy")));
    if (ReservePickerOwner && !Eligible(ReservePickerOwner))
    {
        CallNoArgumentEvent(Controller,TEXT("OnUnitSwitchCancelled"));
        return;
    }
    AActor* Next=ReservePickerOwner ? ReservePickerOwner : (Eligible(RawOwner) ? RawOwner : nullptr);
    const bool bNativeOnlyMenuState=NativeMenuOwner && IsNativeOnlyMenu();
    const bool bNativeOnlyMenuOpen=bNativeOnlyMenuState && HUD->IsNativeListOpen();
    if (bNativeOnlyMenuOpen && Eligible(NativeMenuOwner)) Next=NativeMenuOwner;
    // A late legacy cleanup may clear ownership while a valid list/draft is
    // open. Preserve its eligible owner before considering another ready ally.
    if (!Next && bDraftActive && Eligible(DraftOwner.Get()) &&
        ATB->GetUnitState(DraftOwner.Get()).CycleToken==DraftCycle) Next=DraftOwner.Get();
    if (!Next && Eligible(PendingMenuOwner)) Next=PendingMenuOwner;
    if (!Next && Eligible(NativeMenuOwner)) Next=NativeMenuOwner;
    if (!Next)
        for (const auto& State:ATB->GetUnitStates())
            if (Eligible(State.Unit)) { Next=State.Unit; break; }

    const bool LostMenu=(NativeMenuSource && NativeMenuOwner!=Next) ||
        (NativeMenuOwner && NativeMenuOwner!=Next) || (PendingMenuOwner && PendingMenuOwner!=Next) ||
        (bNativeOnlyMenuState && !bNativeOnlyMenuOpen) ||
        (HUD->IsNativeListOpen() && !NativeMenuSource && !PendingMenuOwner && !bNativeOnlyMenuOpen);
    const bool LostDraft=bDraftActive && (DraftOwner.Get()!=Next || !Next ||
        ATB->GetUnitState(Next).CycleToken!=DraftCycle);
    if (LostMenu || LostDraft || (!Next && HUD->IsMenuOpen()))
    {
        // Do not call the old Cancel handler: it can restart the new owner's turn.
        ClearNativeMenu();
        ClearATBListTargeting();
        HUD->CloseListMenu();
        HUD->SetTargetSelectionActive(false);
        bExplicitTarget=false;
        ExplicitEnemyTarget.Reset();
    }
    if (!Next)
    {
        if (RawOwner) SetObjectValue(Controller,TEXT("ATBCommandUnit"),nullptr);
        if (RawOwner && ObjectValue(Controller,TEXT("CurrentCommandUnit"))==RawOwner)
            SetObjectValue(Controller,TEXT("CurrentCommandUnit"),nullptr);
        return;
    }

    const bool Changed=Next!=RawOwner;
    const bool OwnedSurface=ReservePickerOwner==Next || (NativeMenuOwner==Next && NativeMenuSource) || PendingMenuOwner==Next ||
        (bDraftActive && DraftOwner.Get()==Next) || HUD->IsMenuOpen();
    const int32 Selection=static_cast<int32>(Number(Next,TEXT("SelectType"),-1.0));
    const bool Blocked=Boolean(Next,TEXT("isInputBlocked"));
    const bool RootSurface=Selection==0 || Selection==3;
    const bool RestoreRoot=!OwnedSurface && (Changed || (RootSurface &&
        (Selection!=3 || Blocked || Boolean(Next,TEXT("Confirmed")) || Boolean(Next,TEXT("TargetSet")))));
    const bool SyncCompatibility=Property(Controller,TEXT("CurrentCommandUnit")) &&
        ObjectValue(Controller,TEXT("CurrentCommandUnit"))!=Next;
    if (!Changed && !SyncCompatibility && !RestoreRoot) return;

    TGuardValue<bool> Guard(bRouting,true);
    UObject* PreviousCommand=ObjectValue(Controller,TEXT("CurrentCommandUnit"));
    if (!SetObjectValue(Controller,TEXT("ATBCommandUnit"),Next)) return;
    if (SyncCompatibility && !SetObjectValue(Controller,TEXT("CurrentCommandUnit"),Next))
    {
        SetObjectValue(Controller,TEXT("ATBCommandUnit"),RawOwner);
        SetObjectValue(Controller,TEXT("CurrentCommandUnit"),PreviousCommand);
        return;
    }
    if (RestoreRoot)
    {
        // Only a READY unit reaches this path. Leave the executing actor,
        // action token, targets, AMP and start/end callbacks untouched.
        ClearATBListTargeting();
        HUD->SetTargetSelectionActive(false);
        bExplicitTarget=false;
        ExplicitEnemyTarget.Reset();
        RestoreATBListCommands(Next);
        if (!IsValid(HUD) || !IsValid(Controller) || RunningATB(Controller)!=ATB || !Eligible(Next) ||
            ObjectValue(Controller,TEXT("ATBCommandUnit"))!=Next) return;
        CallNoArgumentEvent(Next,TEXT("TargetReset"));
        if (!IsValid(Controller) || RunningATB(Controller)!=ATB || !Eligible(Next)) return;
        Next->EnableInput(Player);
    }
    LastRouteStatus=FString::Printf(TEXT("Recovered ATB command context: %s -> %s; cycle=%d; SelectType=%d; blocked=%d; restored root=%d"),
        *GetNameSafe(RawOwner),*GetNameSafe(Next),ATB->GetUnitState(Next).CycleToken,Selection,Blocked,RestoreRoot);
    if (bLogCommandRouting) UE_LOG(LogReditusBattleHUD,Log,TEXT("%s"),*LastRouteStatus);
#endif
}

void UReditusBattleHUDPresenterComponent::SynchronizeCommandSelectionEffects(AActor* CommandUnit)
{
    TArray<AActor*> Units=PartyUnits;
    for (const auto& Card:DisplaySlots) if (IsValid(Card.Unit)) Units.AddUnique(Card.Unit);
    if (IsValid(CommandUnit)) Units.AddUnique(CommandUnit);
    for (AActor* Unit:Units)
        if (auto* FX=CommandSelectionEffect(Unit))
        {
            const bool Show=IsValid(CommandUnit) && Unit==CommandUnit && Number(Unit,TEXT("currentHP"))>0.0;
            FX->SetVisibility(Show);
            FX->SetHiddenInGame(!Show);
        }
}

void UReditusBattleHUDPresenterComponent::HandleSelection(AActor* Unit)
{
    OnSelectedUnitChanged.Broadcast(Unit);
    RefreshBattleHUD();
}
void UReditusBattleHUDPresenterComponent::HandleDevice(EReditusHUDInputDevice Device)
{
    if (!bSyncLegacyDeviceFlag || !IsValid(Player)) return;
    if (FBoolProperty* Field=CastField<FBoolProperty>(Property(Player,TEXT("IsUsingKeyboard"))))
        Field->SetPropertyValue_InContainer(Player,Device==EReditusHUDInputDevice::KeyboardMouse);
}
