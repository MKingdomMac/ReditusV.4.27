#include "ReditusRuinsMap.h"
#include "ReditusDialoguePatrol.h"
#include "AIController.h"
#include "ReditusStoryQuestLibrary.h"
#include "Engine/DataTable.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Sight.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/BrushComponent.h"
#include "Engine/TriggerVolume.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/Level.h"
#include "MapViewComponent.h"
#include "MapIconComponent.h"
#include "MapQuestMarkerLibrary.h"
#include "MapTrackerComponent.h"
#include "ReditusSequenceSkip.h"
#include "Components/WidgetComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "PaperFlipbookComponent.h"
#include "Widgets/Images/SImage.h"
#include "Rendering/DrawElements.h"
#include "UObject/UnrealType.h"
#include "UObject/UObjectIterator.h"

namespace
{
    template<typename T> T* ObjectField(UObject* Owner, FName Key)
    {
        const auto* P = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Key) : nullptr;
        return P ? Cast<T>(P->GetObjectPropertyValue_InContainer(Owner)) : nullptr;
    }
    bool ReadRuinsFlag(UObject* Owner, FName Key)
    {
        const auto* P = IsValid(Owner) ? FindFProperty<FBoolProperty>(Owner->GetClass(), Key) : nullptr;
        return P && P->GetPropertyValue_InContainer(Owner);
    }
    // The original dispatch runs once when the bet is accepted. A restored world has new controllers.
    bool BetActive(APlayerController* PC)
    {
        FDataTableRowHandle Bet;
        Bet.DataTable=FindObject<UDataTable>(nullptr,TEXT("/Game/Reditus/Story/DT_QuestCatalog.DT_QuestCatalog"));
        if (!Bet.DataTable) return false;
        Bet.RowName=TEXT("Story_SideQuests_DeepHeremus_FindSomethingNice");
        uint8 State=0;
        UReditusStoryQuestLibrary::GetStoryQuestStatus(PC,Bet,State);
        // Quest library returns status 2 while the quest is in progress.
        if (State!=2) return false;
        auto* Flags=FindFProperty<FMapProperty>(PC->GetClass(),TEXT("StoryBasedBools"));
        if (!Flags) return false;
        auto* Key=CastField<FByteProperty>(Flags->KeyProp);
        auto* Value=CastField<FBoolProperty>(Flags->ValueProp);
        if (!Key || !Key->Enum || !Value) return false;
        const int64 Spotted=Key->Enum->GetValueByNameString(TEXT("NewEnumerator2"));
        if (Spotted==INDEX_NONE) return false;
        FScriptMapHelper Data(Flags,Flags->ContainerPtrToValuePtr<void>(PC));
        for (int32 I=0; I<Data.GetMaxIndex(); ++I)
            if (Data.IsValidIndex(I) && Key->GetPropertyValue(Data.GetKeyPtr(I))==Spotted)
                return !Value->GetPropertyValue(Data.GetValuePtr(I));
        return true;
    }
    // The patrol controller updates IsSeen, but one Blueprint ends that execution path at Print String.
    // Use the existing level delegate for the bet, respecting the volume and the stored result.
    void ReportSight(UWorld* World,APlayerController* PC)
    {
        auto* State=World->GetGameState();
        auto* Mode=FindFProperty<FByteProperty>(PC->GetClass(),TEXT("gameState"));
        if (!State || ReadRuinsFlag(PC,TEXT("isInputBlocked")) || !Mode || !Mode->Enum ||
            Mode->GetPropertyValue_InContainer(PC)!=Mode->Enum->GetValueByNameString(TEXT("NewEnumerator0"))) return;
        auto* P=FindFProperty<FMulticastDelegateProperty>(State->GetClass(),TEXT("WasSeen"));
        if (!P || !P->SignatureFunction || P->SignatureFunction->ParmsSize!=0) return;
        auto* Event=P->GetMulticastDelegate(P->ContainerPtrToValuePtr<void>(State));
        auto* Level=World->PersistentLevel ? World->PersistentLevel->GetLevelScriptActor() : nullptr;
        if (!Level || !Event || !BetActive(PC)) return;
        if (Event->GetAllObjects().Contains(Level))
        {
            Event->ProcessMulticastDelegate<UObject>(nullptr);
            return;
        }
        // A companion can unbind the event while the leader is still inside the watch area.
        // Tick checks the leader against the same volume before either reporting path.
        auto* Spotted=Level->FindFunction(TEXT("Seen"));
        if (Spotted && Spotted->ParmsSize==0) Level->ProcessEvent(Spotted,nullptr);
    }
}

bool UReditusRuinsChecks::HasRecoveredFind(AActor* Cache)
{
    if (!IsValid(Cache)) return false;
    const auto* P = FindFProperty<FObjectPropertyBase>(Cache->GetClass(), TEXT("Billboard"));
    return P && !IsValid(P->GetObjectPropertyValue_InContainer(Cache));
}

void UReditusRuinsMap::AttachLayers(APlayerController* PC)
{
    Layers.RemoveAll([](auto L){return !L.IsValid() || !L->GetParent();});
    // The plugin creates independent UMG maps for the HUD and expanded map.
    for (TObjectIterator<UUserWidget> It; It; ++It)
    {
        UUserWidget* Mini = *It;
        if (!IsValid(Mini) || Mini->GetClass()->GetFName()!=TEXT("Minimap_C") || Mini->GetWorld()!=GetWorld()) continue;
        if (Layers.ContainsByPredicate([&](auto L){return L.IsValid() && L->Mini.Get()==Mini;})) continue;
        auto* Canvas = Cast<UCanvasPanel>(Mini->GetWidgetFromName(TEXT("Canvas_IconsBelowFog")));
        if (!Canvas) continue;
        auto* Overlay = CreateWidget<UReditusSightLayer>(PC);
        if (!Overlay) continue;
        Overlay->Mini = Mini;
        Overlay->SetVisibility(ESlateVisibility::HitTestInvisible);
        Overlay->SetClipping(EWidgetClipping::ClipToBounds);
        auto* Slot = Canvas->AddChildToCanvas(Overlay);
        Slot->SetAnchors(FAnchors(0.f,0.f,1.f,1.f));
        Slot->SetOffsets(FMargin(0));
        Slot->SetZOrder(-1);
        Layers.Add(Overlay);
    }
}

void UReditusRuinsMap::UpdateServiceMarkers(APlayerController* PC, APawn* Player)
{
    auto* GameState = GetWorld()->GetGameState();
    auto* Tracker = GameState ? GameState->FindComponentByClass<UMapTrackerComponent>() : nullptr;
    if (!IsValid(Tracker)) return;
    const auto& Icons = Tracker->GetMapIcons();
    for (auto It = ServiceMarkers.CreateIterator(); It; ++It)
    {
        if (It.Key().IsValid() && It.Value().IsValid() && Icons.Contains(It.Key().Get())) continue;
        if (auto* Widget = It.Value().Get()) Widget->DestroyComponent();
        It.RemoveCurrent();
    }

    auto* GI = GetWorld()->GetGameInstance();
    auto* Scenes = GI ? GI->GetSubsystem<UReditusSequenceSkipSubsystem>() : nullptr;
    const auto* State = IsValid(PC) ? FindFProperty<FByteProperty>(PC->GetClass(), TEXT("gameState")) : nullptr;
    const bool Exploring = State && State->Enum && IsValid(Player) && PC->InputEnabled() &&
        State->GetPropertyValue_InContainer(PC) == State->Enum->GetValueByNameString(TEXT("NewEnumerator0")) &&
        !ReadRuinsFlag(PC, TEXT("isInputBlocked")) && !(Scenes && Scenes->FindSequencePlayer(PC));
    const auto* Style = GetDefault<UMapQuestMarkerStyle>();
    for (auto* Icon : Icons)
    {
        AActor* Owner = IsValid(Icon) ? Icon->GetOwner() : nullptr;
        if (!IsValid(Owner) || !Owner->GetRootComponent()) continue;
        auto* Widget = ServiceMarkers.FindRef(Icon).Get();
        if (!Exploring || Icon->OverheadMarker == EMapOverheadMarkerMode::Hide || Owner->IsHidden() || !Icon->IsIconVisible() || !Icon->GetIconTexture() ||
            FVector::DistSquared(Owner->GetActorLocation(), Player->GetActorLocation()) > FMath::Square(1400.f))
        {
            if (Widget && Widget->IsVisible()) Widget->SetVisibility(false);
            continue;
        }
        if (!Widget)
        {
            // Match the base Blueprints so copies and child travel sites inherit the marker.
            static const FName Shop(TEXT("BP_ShopBase_C")), Forge(TEXT("BP_ForgeBase_C")),
                Save(TEXT("BP_SavePoint_C")), Travel(TEXT("BP_FastTravel_C"));
            const UClass* Kind = Owner->GetClass();
            while (Kind && Kind->GetFName() != Shop && Kind->GetFName() != Forge &&
                Kind->GetFName() != Save && Kind->GetFName() != Travel)
                Kind = Kind->GetSuperClass();
            if (!Kind && Icon->OverheadMarker != EMapOverheadMarkerMode::Show) continue;

            const FName Type = Kind ? Kind->GetFName() : NAME_None;
            // Ignore sparks and interaction volumes when finding the top of the anvil.
            FVector Top = Owner->GetActorLocation();
            if (Type == Forge) Top.Z += 48.f;
            else if (Type == Travel) Top.Z += 112.f;
            else if (Type == Save) Top.Z += 70.f;
            else
            {
                auto* Sprite = Owner->FindComponentByClass<UPaperFlipbookComponent>();
                if (Sprite && Sprite->GetFlipbook())
                    Top = Sprite->Bounds.Origin + FVector(0, 0, Sprite->Bounds.BoxExtent.Z);
                else Top.Z += 80.f;
            }

            // Generated shop glyphs use the same portrait grid as quest markers.
            const auto* Texture = Icon->GetIconTexture();
            const float Size = Style->OverheadSize.X;
            const bool Portrait = Texture->GetSizeY() > Texture->GetSizeX();
            auto Brush = MakeShared<FSlateBrush>();
            Brush->SetResourceObject(Icon->GetIconTexture());
            Brush->ImageSize = Portrait ? Style->OverheadSize : FVector2D(Size, Size);
            Widget = NewObject<UWidgetComponent>(Owner, NAME_None, RF_Transient);
            Widget->SetWidgetSpace(EWidgetSpace::Screen);
            Widget->SetDrawSize(Brush->ImageSize);
            Widget->SetPivot(FVector2D(.5f, 1.f));
            Widget->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Widget->SetupAttachment(Owner->GetRootComponent());
            Widget->SetSlateWidget(SNew(SImage)
                .Image_Lambda([Brush]() -> const FSlateBrush* { return &Brush.Get(); })
                .ColorAndOpacity(Icon->GetIconDrawColor())
                .Visibility(EVisibility::HitTestInvisible));
            Owner->AddInstanceComponent(Widget);
            Widget->RegisterComponent();
            Widget->SetWorldLocation(Top + Style->OverheadOffset + FVector(0, 0, Icon->OverheadHeightOffset));
            ServiceMarkers.Add(Icon, Widget);
        }
        if (!Widget->IsVisible()) Widget->SetVisibility(true);
    }
}

void UReditusRuinsMap::Deinitialize()
{
    for (const auto& Pair : ServiceMarkers)
        if (auto* Widget = Pair.Value.Get()) Widget->DestroyComponent();
    ServiceMarkers.Reset();
    for (auto L:Layers) if (L.IsValid()) L->RemoveFromParent();
    Layers.Reset();
    Guards.Reset();
    WatchArea.Reset();
    Sight.Reset();
    Super::Deinitialize();
}

TStatId UReditusRuinsMap::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UReditusRuinsMap,STATGROUP_Tickables);
}

void UReditusRuinsMap::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    UWorld* W=GetWorld();
    if (!W || !W->IsGameWorld() || W->GetNetMode() == NM_DedicatedServer) return;
    const float Now=W->GetTimeSeconds();
    if (Now<NextRead) return;
    NextRead=Now+.085f;
    Sight.Reset();
    APlayerController* PC=W->GetFirstPlayerController();
    APawn* Player=PC ? PC->GetPawn() : nullptr;
    UpdateServiceMarkers(PC, Player);
    // Only the stealth quest and its sight overlays are local to the ruins.
    if (!IsValid(Player) || !W->GetMapName().EndsWith(TEXT("DeepHeremus"))) return;
    const FVector At=Player->GetActorLocation();
    // The placed rectangular trigger also owns the Blueprint overlap events.
    // Use its footprint so moving the yard keeps the HUD and the bet together.
    if (!WatchArea.IsValid())
    {
        if (Now < NextSearch) return;
        for (TActorIterator<ATriggerVolume> It(W); It; ++It)
            if (It->ActorHasTag(TEXT("RuinsWatchArea"))) { WatchArea = *It; break; }
        if (!WatchArea.IsValid()) { NextSearch=Now+1.2f; return; }
    }
    const FBox Yard = WatchArea->GetBrushComponent()->Bounds.GetBox();
    if (!Yard.ExpandBy(900.f).IsInsideXY(At)) return;
    const bool InYard = Yard.IsInsideXY(At);
    if (Now>=NextSearch)
    {
        NextSearch=Now+1.2f;
        AttachLayers(PC);
        Guards.Reset();
        const bool bWatching=BetActive(PC);
        for(TActorIterator<APawn> It(W);It;++It)
        {
            if (!It->ActorHasTag(TEXT("RuinsLookout"))) continue;
            Guards.Add(*It);
            if (auto* AI=It->GetController())
            {
                if (auto* Watch=FindFProperty<FBoolProperty>(AI->GetClass(),TEXT("ShouldNotBeSeen")))
                    Watch->SetPropertyValue_InContainer(AI,bWatching);
            }
        }
    }
    for(auto Ref:Guards)
    {
        APawn* Guard=Ref.Get();
        if(!Guard || Guard->IsHidden() || FVector::DistSquared2D(At,Guard->GetActorLocation())>FMath::Square(4250.f)) continue;
        auto* AI=Cast<AAIController>(Guard->GetController());
        auto* Perception=AI ? AI->FindComponentByClass<UAIPerceptionComponent>() : nullptr;
        auto* Config=Perception ? Cast<UAISenseConfig_Sight>(Perception->GetSenseConfig(UAISense::GetSenseID<UAISense_Sight>())) : nullptr;
        if (!Config || Config->SightRadius<=0) continue;
        FVector Eye,Forward;
        Perception->GetLocationAndDirection(Eye,Forward);
        Forward=Forward.GetSafeNormal2D();
        if (Forward.IsNearlyZero()) continue;
        FRuinsSight& Cone=Sight.AddDefaulted_GetRef();
        Cone.Eye=Eye;
        const auto* Seen=Perception->GetActorInfo(*Player);
        Cone.bAlert=Seen && Seen->IsSenseActive(UAISense::GetSenseID<UAISense_Sight>()) &&
            !ReadRuinsFlag(AI,TEXT("PlayerIsCloaked"));
        if (InYard && Cone.bAlert && !UReditusDialoguePatrol::IsHeld(W) && ReadRuinsFlag(AI,TEXT("ShouldNotBeSeen"))) ReportSight(W,PC);
        const float Radius=Cone.bAlert ? Config->LoseSightRadius : Config->SightRadius;
        FCollisionQueryParams Params(SCENE_QUERY_STAT(RuinsSight),true,Guard);
        Params.AddIgnoredActor(Player);
        // Use the same visibility channel, eye height and peripheral half-angle as UE4 sight.
        constexpr int32 Rays=24;
        for(int32 I=0;I<=Rays;++I)
        {
            const float A=Config->PeripheralVisionAngleDegrees*(2.f*I/Rays-1.f);
            const FVector Ray=Forward.RotateAngleAxis(A,FVector::UpVector);
            const FVector End=Eye+Ray*Radius;
            FHitResult Hit;
            Cone.Rim.Add(W->LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Params) ? Hit.ImpactPoint : End);
        }
    }
}

int32 UReditusSightLayer::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const
{
    auto* Map=Mini.Get();
    auto* MapView=ObjectField<UMapViewComponent>(Map,TEXT("MapViewComp"));
    if (!MapView) MapView=ObjectField<UMapViewComponent>(Map,TEXT("Map View Comp"));
    if (!MapView && GetOwningPlayerPawn()) MapView=GetOwningPlayerPawn()->FindComponentByClass<UMapViewComponent>();
    auto* Info=GetWorld() ? GetWorld()->GetSubsystem<UReditusRuinsMap>() : nullptr;
    const FVector2D Size=G.GetLocalSize();
    if(!IsValid(MapView)||!Info||Size.GetMin()<4) return Layer;
    const bool Circle=ReadRuinsFlag(Map,TEXT("bIsCircular"));
    auto Project=[&](const FVector& V){
        float X,Y;
        MapView->GetViewCoordinates(V,Circle,X,Y);
        return FVector2D(X,Y)*Size;
    };
    const auto Paint=G.ToPaintGeometry();
    for (const auto& Cone:Info->Sight)
    {
        FVector2D Base=Project(Cone.Eye);
        const FVector2D Center=Size*.5f;
        const float R=Center.GetMin()-1.5f;
        const FVector2D Offset=Base-Center;
        FLinearColor Color=Cone.bAlert ? FLinearColor(1,.064f,.025f) : FLinearColor(1,.62f,.105f);
        TArray<FVector2D,TInlineAllocator<25>> Rim;
        float MaxLength=0;
        for (const auto& World:Cone.Rim)
        {
            const FVector2D Ray=Project(World)-Base;
            MaxLength=FMath::Max(MaxLength,Ray.Size());
            Rim.Add(Ray);
        }
        if (MaxLength<1.f || Rim.Num()<2) continue;
        if (Circle && Offset.SizeSquared()>FMath::Square(R+MaxLength)) continue;
        if (!Circle && (Base.X< -MaxLength || Base.Y< -MaxLength ||
            Base.X>Size.X+MaxLength || Base.Y>Size.Y+MaxLength)) continue;
        // Clip each stroke. A lookout beyond the rim can still see part of the map.
        const int32 Bands=FMath::Clamp(FMath::CeilToInt(MaxLength/2.f),3,50);
        TArray<FVector2D> Points;
        Points.Reserve(Rim.Num()+3);
        for(int32 I=1;I<=Bands;++I)
        {
            const float T=float(I)/Bands;
            const float Thickness=I==Bands ? 1.8f : MaxLength/Bands+.55f;
            Color.A=I==Bands ? .98f : .44f-.20f*T;
            auto Flush=[&](){
                if (Points.Num()>1)
                    FSlateDrawElement::MakeLines(Out,Layer+1,Paint,Points,ESlateDrawEffect::None,Color,true,Thickness);
                Points.Reset();
            };
            auto Stroke=[&](FVector2D A,FVector2D B){
                const FVector2D D=B-A;
                const float LenSq=D.SizeSquared();
                if (LenSq<KINDA_SMALL_NUMBER) return;
                if (Circle)
                {
                    const FVector2D P=A-Center;
                    const float Dot=FVector2D::DotProduct(P,D);
                    const float Disc=Dot*Dot-LenSq*(P.SizeSquared()-R*R);
                    if (Disc<=0) {Flush();return;}
                    const float Root=FMath::Sqrt(Disc);
                    const float First=FMath::Max(0.f,(-Dot-Root)/LenSq);
                    const float Last=FMath::Min(1.f,(-Dot+Root)/LenSq);
                    if (First>=Last) {Flush();return;}
                    B=A+Last*D;
                    A+=First*D;
                }
                if (Points.Num() && !Points.Last().Equals(A,.01f)) Flush();
                if (!Points.Num()) Points.Add(A);
                Points.Add(B);
            };
            if (I==Bands) Stroke(Base,Base+Rim[0]);
            for(int32 J=1;J<Rim.Num();++J) Stroke(Base+T*Rim[J-1],Base+T*Rim[J]);
            if (I==Bands) Stroke(Base+Rim.Last(),Base);
            Flush();
        }
    }
    return Layer+1;
}

