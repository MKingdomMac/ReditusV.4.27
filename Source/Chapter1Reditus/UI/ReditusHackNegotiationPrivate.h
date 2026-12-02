#pragma once

#include "Camera/CameraComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ChildActorComponent.h"
#include "Components/ScaleBox.h"
#include "Engine/Texture2D.h"
#include "HAL/PlatformTime.h"
#include "Slate/SlateTextureAtlasInterface.h"

// Included by the battle HUD presenter, alongside its existing BP accessors.
namespace
{
    struct FHackCameraState
    {
        TWeakObjectPtr<UCameraComponent> Camera;
        FTransform Relative;
        float FieldOfView = 0.f;
        float OrthoWidth = 0.f;
        float AspectRatio = 0.f;
        ECameraProjectionMode::Type Projection = ECameraProjectionMode::Perspective;
        bool bConstrainAspect = false;
        bool bPawnRotation = false;
        bool bAbsoluteLocation = false;
        bool bAbsoluteRotation = false;
        bool bAbsoluteScale = false;

        void Capture(UCameraComponent* Component)
        {
            if (!IsValid(Component)) return;
            Camera = Component;
            Relative = Component->GetRelativeTransform();
            FieldOfView = Component->FieldOfView;
            OrthoWidth = Component->OrthoWidth;
            AspectRatio = Component->AspectRatio;
            Projection = Component->ProjectionMode;
            bConstrainAspect = Component->bConstrainAspectRatio;
            bPawnRotation = Component->bUsePawnControlRotation;
            bAbsoluteLocation = Component->IsUsingAbsoluteLocation();
            bAbsoluteRotation = Component->IsUsingAbsoluteRotation();
            bAbsoluteScale = Component->IsUsingAbsoluteScale();
        }

        void Restore() const
        {
            auto* Component = Camera.Get();
            if (!Component) return;
            Component->SetAbsolute(bAbsoluteLocation, bAbsoluteRotation, bAbsoluteScale);
            Component->SetRelativeTransform(Relative);
            Component->SetFieldOfView(FieldOfView);
            Component->SetOrthoWidth(OrthoWidth);
            Component->AspectRatio = AspectRatio;
            Component->ProjectionMode = Projection;
            Component->bConstrainAspectRatio = bConstrainAspect;
            Component->bUsePawnControlRotation = bPawnRotation;
        }
    };

    struct FHackNegotiationScene
    {
        TWeakObjectPtr<UObject> Skill;
        TWeakObjectPtr<UObject> Battle;
        TWeakObjectPtr<UReditusBattleHUDWidget> Widget;
        ESlateVisibility HUDVisibility = ESlateVisibility::Visible;
        TWeakObjectPtr<AActor> StaticView;
        TWeakObjectPtr<AActor> FrontView;
        FHackCameraState StaticCamera;
        FHackCameraState FrontCamera;
        FTransform BattleView;
        FVector CropPosition = FVector::ZeroVector;
        float CropLens = 0.f;
        double ZoomStarted = -1.0;
        TWeakObjectPtr<UUserWidget> Dialogue;
        TWeakObjectPtr<UWidget> Portrait;
        TMap<TWeakObjectPtr<AActor>, bool> HiddenEnemies;
        TMap<TWeakObjectPtr<USceneComponent>, bool> HiddenIndicators;
    };

    TMap<TWeakObjectPtr<UReditusBattleHUDPresenterComponent>, FHackNegotiationScene> HackScenes;

    UUserWidget* ActiveHackDialogue(AActor* Controller, APlayerController* Player)
    {
        auto* Widget = Cast<UUserWidget>(ObjectValue(ObjectValue(Controller, TEXT("currentSkill")), TEXT("DialogueWidget")));
        if (!IsValid(Widget) || !Widget->IsInViewport() || !Widget->IsVisible()) return nullptr;
        if (Widget->GetOwningPlayer() && Widget->GetOwningPlayer() != Player) return nullptr;
        return Widget;
    }

    bool IsHackMinigameView(APlayerController* Player)
    {
        AActor* View = IsValid(Player) ? Player->GetViewTarget() : nullptr;
        if (!IsValid(View)) return false;
        if (View->GetClass()->GetFName() == TEXT("BP_HackMinigame_C")) return true;
        AActor* Parent = View->GetParentActor();
        return IsValid(Parent) && Parent->GetClass()->GetFName() == TEXT("BP_HackMinigame_C");
    }

    bool RouteHackDialogueInput(AActor* Controller, APlayerController* Player, FName Action)
    {
        const bool bNavigation = Action == TEXT("MenuUp") || Action == TEXT("MenuDown");
        const bool bConfirm = Action == TEXT("MenuConfirm");
        if ((!bNavigation && !bConfirm) || IsHackMinigameView(Player)) return false;
        auto* Dialogue = ActiveHackDialogue(Controller, Player);
        if (!Dialogue) return true;
        if (!Dialogue->GetIsEnabled() || Boolean(Dialogue, TEXT("isUIInputBlocked"))) return true;
        const auto IsShown = [Dialogue](FName Name)
        {
            const auto* Entry = NamedWidget(Dialogue, Name);
            return IsValid(Entry) && Entry->IsVisible();
        };
        if (Boolean(Dialogue, TEXT("Unable to Give Input")) && !IsShown(TEXT("InputImage"))) return true;
        const auto* Replies = Cast<UPanelWidget>(NamedWidget(Dialogue, TEXT("PlayerVBox")));
        const bool bHasReplies = Replies && Replies->GetChildrenCount() > 0;
        if (bHasReplies || (bConfirm && IsShown(TEXT("NextButtonContainer"))))
            CallNoArgumentEvent(Dialogue, Action);
        return true;
    }

    void ShowHackPortrait(FHackNegotiationScene& Scene, UUserWidget* Dialogue, UObject* Art)
    {
        auto* Canvas = Cast<UCanvasPanel>(Dialogue->GetRootWidget());
        if (!Canvas || !Dialogue->WidgetTree || !IsValid(Art)) return;
        auto* Image = Dialogue->WidgetTree->ConstructWidget<UImage>();
        if (auto* Texture = Cast<UTexture2D>(Art)) Image->SetBrushFromTexture(Texture, true);
        else if (auto* Sprite = Cast<UPaperSprite>(Art))
        {
            FSlateBrush Brush = ThumbnailBrush(Sprite);
            Brush.ImageSize = Sprite->GetSlateAtlasData().GetSourceDimensions();
            Image->SetBrush(Brush);
        }
        // The dialogue presenter uses this named column when reserving text
        // space. Reuse it if the same dialogue widget is shown again.
        auto* Scale = FindObject<UScaleBox>(Dialogue->WidgetTree, TEXT("ReditusHackPortrait"));
        if (!Scale)
            Scale = Dialogue->WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("ReditusHackPortrait"));
        Scale->RemoveFromParent();
        Scale->SetStretch(EStretch::ScaleToFit);
        Scale->SetVisibility(ESlateVisibility::HitTestInvisible);
        Scale->SetContent(Image);
        auto* PortraitSlot = Canvas->AddChildToCanvas(Scale);
        // The choice frame occupies the middle 64% and the conversation sits below.
        PortraitSlot->SetAnchors(FAnchors(0.025f, 0.735f, 0.17f, 0.94f));
        PortraitSlot->SetOffsets(FMargin(0.f));
        PortraitSlot->SetZOrder(10);
        Scene.Portrait = Scale;
    }

    FBox HackSpriteBounds(AActor* Unit)
    {
        static const FName Visuals[] = {TEXT("Pixel2D"), TEXT("SkeletalMesh")};
        for (FName Name : Visuals)
            if (const auto* Visual = Cast<UPrimitiveComponent>(ObjectValue(Unit, Name)))
                if (Visual->IsVisible() && Visual->Bounds.BoxExtent.SizeSquared() > 1.f)
                    return Visual->Bounds.GetBox();
        const FVector BoundsCenter = Unit->GetActorLocation() + FVector(0.f, 0.f, 45.f);
        const FVector BoundsExtent(30.f, 30.f, 50.f);
        return FBox(BoundsCenter - BoundsExtent, BoundsCenter + BoundsExtent);
    }

    void FrameHackNegotiation(FHackNegotiationScene& Scene, APlayerController* Player, AActor* Airloft, AActor* Robot)
    {
        FBox Subjects(ForceInit);
        for (AActor* Unit : {Airloft, Robot})
        {
            const FBox Bounds = HackSpriteBounds(Unit);
            for (int32 Corner = 0; Corner < 8; ++Corner)
            {
                const FVector Point(Corner & 1 ? Bounds.Max.X : Bounds.Min.X,
                                    Corner & 2 ? Bounds.Max.Y : Bounds.Min.Y,
                                    Corner & 4 ? Bounds.Max.Z : Bounds.Min.Z);
                Subjects += Scene.BattleView.InverseTransformPositionNoScale(Point);
            }
        }
        const auto& Camera = Scene.StaticCamera;
        Scene.CropPosition = Scene.BattleView.GetLocation();
        Scene.CropLens = Camera.Projection == ECameraProjectionMode::Orthographic ? Camera.OrthoWidth : Camera.FieldOfView;
        if (Subjects.Min.X <= 1.f) return;
        int32 Width = 0;
        int32 Height = 0;
        Player->GetViewportSize(Width, Height);
        const float Aspect = !Camera.bConstrainAspect && Height > 0 && Width > 0 ?
            static_cast<float>(Width) / static_cast<float>(Height) : FMath::Max(1.f, Camera.AspectRatio);
        const FVector Center = Subjects.GetCenter();
        const FVector Extent = Subjects.GetExtent();
        Scene.CropPosition = Scene.BattleView.TransformPositionNoScale(FVector(0.f, Center.Y, Center.Z));
        const float HalfWidth = FMath::Max(Extent.Y, Extent.Z * Aspect) * 1.25f;
        const float RequiredLens = Camera.Projection == ECameraProjectionMode::Orthographic ? HalfWidth * 2.f :
            FMath::RadiansToDegrees(2.f * FMath::Atan(HalfWidth / Subjects.Min.X));
        Scene.CropLens = FMath::Clamp(RequiredLens, Scene.CropLens * 0.65f, Scene.CropLens);
    }

    void ApplyHackView(FHackNegotiationScene& Scene)
    {
        const double Elapsed = FPlatformTime::Seconds() - Scene.ZoomStarted;
        const float Weight = Scene.ZoomStarted < 0.0 ? 0.f : FMath::SmoothStep(0.f, 0.42f, static_cast<float>(Elapsed));
        const FTransform& Original = Scene.BattleView;
        const bool bOrtho = Scene.StaticCamera.Projection == ECameraProjectionMode::Orthographic;
        const float Lens = FMath::Lerp(bOrtho ? Scene.StaticCamera.OrthoWidth : Scene.StaticCamera.FieldOfView, Scene.CropLens, Weight);
        const FVector Location = FMath::Lerp(Original.GetLocation(), Scene.CropPosition, Weight);
        for (UCameraComponent* Camera : {Scene.StaticCamera.Camera.Get(), Scene.FrontCamera.Camera.Get()})
        {
            if (!Camera) continue;
            Camera->SetWorldLocationAndRotation(Location, Original.GetRotation());
            if (bOrtho) Camera->SetOrthoWidth(Lens);
            else Camera->SetFieldOfView(Lens);
        }
    }

    void EndHackScene(UReditusBattleHUDPresenterComponent* Presenter, APlayerController* Player,
                      bool bRestoreHUD, bool bResumeBattle)
    {
        const TWeakObjectPtr<UReditusBattleHUDPresenterComponent> Key(Presenter);
        FHackNegotiationScene Scene;
        if (!HackScenes.RemoveAndCopyValue(Key, Scene)) return;
        UE_LOG(LogReditusBattleHUD, Log, TEXT("Hack negotiation v3 ended; restoring the battle scene."));
        if (auto* Portrait = Scene.Portrait.Get()) Portrait->RemoveFromParent();
        Scene.StaticCamera.Restore();
        if (bResumeBattle && IsValid(Player) && Scene.StaticView.IsValid())
            Player->SetViewTargetWithBlend(Scene.StaticView.Get(), 0.f);
        Scene.FrontCamera.Restore();
        for (const auto& Entry : Scene.HiddenEnemies)
            if (auto* Unit = Entry.Key.Get())
                if (Number(Unit, TEXT("currentHP")) > 0 && !Boolean(Unit, TEXT("IsDead?")))
                    Unit->SetActorHiddenInGame(Entry.Value);
        for (const auto& Entry : Scene.HiddenIndicators)
            if (auto* Indicator = Entry.Key.Get()) Indicator->SetHiddenInGame(Entry.Value);
        if (bRestoreHUD)
            if (auto* Widget = Scene.Widget.Get()) Widget->SetVisibility(Scene.HUDVisibility);
    }

    bool RefreshHackScene(UReditusBattleHUDPresenterComponent* Presenter, UReditusBattleHUDWidget* HUD,
                          APlayerController* Player, AActor* Controller, UObject* Battle,
                          UDataTable*& PartyDefinitions)
    {
        const TWeakObjectPtr<UReditusBattleHUDPresenterComponent> Key(Presenter);
        UObject* Skill = ReditusHackTargeting::ActiveSkill(Controller, Player);
        auto* Airloft = Cast<AActor>(ObjectValue(Controller, TEXT("currentAttackingUnit")));
        auto* Robot = Cast<AActor>(ObjectValue(Controller, TEXT("currentTargetUnit")));
        auto* Previous = HackScenes.Find(Key);
        if (Previous && (!Skill || !IsValid(Robot) || Previous->Battle.Get() != Battle ||
                         Previous->Skill.Get() != Skill))
        {
            EndHackScene(Presenter, Player, true, Previous->Battle.Get() == Battle && IsValid(Battle) &&
                !Boolean(Controller, TEXT("isBattleOver")));
            Previous = nullptr;
        }
        if (!Skill || !IsValid(Airloft) || !IsValid(Robot) || !IsValid(Battle) || !IsValid(Player)) return false;

        auto& Scene = Previous ? *Previous : HackScenes.FindOrAdd(Key);
        if (!Previous)
        {
            Scene.Skill = Skill;
            Scene.Battle = Battle;
            Scene.Widget = HUD;
            Scene.HUDVisibility = HUD->GetVisibility();
            Scene.StaticView = Cast<AActor>(ObjectValue(Battle, TEXT("staticCamera")));
            auto* FrontMount = Cast<UChildActorComponent>(ObjectValue(Airloft, TEXT("FrontCameraActor")));
            Scene.FrontView = IsValid(FrontMount) ? FrontMount->GetChildActor() : nullptr;
            if (auto* StaticView = Scene.StaticView.Get())
                if (auto* Camera = StaticView->FindComponentByClass<UCameraComponent>())
                {
                    Scene.StaticCamera.Capture(Camera);
                    Scene.BattleView = Camera->GetComponentTransform();
                    Scene.CropPosition = Scene.BattleView.GetLocation();
                    Scene.CropLens = Camera->ProjectionMode == ECameraProjectionMode::Orthographic ? Camera->OrthoWidth : Camera->FieldOfView;
                    if (auto* FrontView = Scene.FrontView.Get())
                        if (auto* Front = FrontView->FindComponentByClass<UCameraComponent>())
                        {
                            // Bp_Hack can switch to this attached camera during its animation.
                            // Give both view targets the same side-on shot through the blend.
                            Scene.FrontCamera.Capture(Front);
                            Front->SetAbsolute(true, true, Scene.FrontCamera.bAbsoluteScale);
                            Front->bUsePawnControlRotation = false;
                            Front->ProjectionMode = Camera->ProjectionMode;
                            Front->AspectRatio = Camera->AspectRatio;
                            Front->bConstrainAspectRatio = Camera->bConstrainAspectRatio;
                        }
                }
            static const FName Indicators[] = {TEXT("EnemyUnitWidget"), TEXT("TargetIconWidget"), TEXT("AggroIndicator")};
            for (AActor* Unit : Actors(Battle, TEXT("AllUnits")))
                for (FName Name : Indicators)
                    if (auto* Indicator = Cast<USceneComponent>(ObjectValue(Unit, Name)))
                    {
                        Scene.HiddenIndicators.Add(TWeakObjectPtr<USceneComponent>(Indicator), Boolean(Indicator, TEXT("bHiddenInGame")));
                        Indicator->SetHiddenInGame(true);
                    }
            for (AActor* Enemy : Actors(Battle, TEXT("enemyUnits")))
                if (Enemy != Robot)
                {
                    Scene.HiddenEnemies.Add(TWeakObjectPtr<AActor>(Enemy), Enemy->IsHidden());
                    Enemy->SetActorHiddenInGame(true);
                }
            UE_LOG(LogReditusBattleHUD, Log, TEXT("Hack negotiation v3 active: skill=%s; target=%s; static camera=%s; HUD hidden."),
                *GetNameSafe(Skill), *GetNameSafe(Robot), *GetNameSafe(Scene.StaticView.Get()));
        }
        HUD->SetVisibility(ESlateVisibility::Hidden);
        auto* Dialogue = ActiveHackDialogue(Controller, Player);
        if (Scene.StaticCamera.Camera.IsValid())
        {
            if (Scene.ZoomStarted < 0.0 && (Dialogue || Boolean(Airloft, TEXT("IsHacking")) ||
                (Scene.FrontView.IsValid() && Player->GetViewTarget() == Scene.FrontView.Get())))
            {
                FrameHackNegotiation(Scene, Player, Airloft, Robot);
                Scene.ZoomStarted = FPlatformTime::Seconds();
            }
            ApplyHackView(Scene);
            // Use the static shot throughout the Hack introduction and the conversation.
            if (!IsHackMinigameView(Player) && Player->GetViewTarget() != Scene.StaticView.Get())
                Player->SetViewTargetWithBlend(Scene.StaticView.Get(), 0.f);
        }
        if (Scene.Dialogue.Get() != Dialogue)
        {
            if (auto* Portrait = Scene.Portrait.Get()) Portrait->RemoveFromParent();
            Scene.Portrait.Reset();
            Scene.Dialogue = Dialogue;
            if (Dialogue)
            {
                const FName RecruitID = NameValue(Robot, TEXT("RecruitedUnit"));
                if (!IsValid(PartyDefinitions))
                    PartyDefinitions = LoadObject<UDataTable>(nullptr, TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/DataTable/DT_PartyMembers.DT_PartyMembers"));
                UObject* Art = TableThumbnail(PartyDefinitions, RecruitID, TEXT("BigImage"));
                if (!Art) Art = TableThumbnail(PartyDefinitions, RecruitID, TEXT("BattleImage"));
                ShowHackPortrait(Scene, Dialogue, Art);
                UE_LOG(LogReditusBattleHUD, Log, TEXT("Hack negotiation v3 dialogue=%s; recruit=%s; portrait=%s; keyboard/gamepad routing active."),
                    *GetNameSafe(Dialogue), *RecruitID.ToString(), *GetNameSafe(Art));
                if (!Dialogue->HasUserFocus(Player) && !Dialogue->HasUserFocusedDescendants(Player))
                {
                    SetBoolValue(Dialogue, TEXT("bIsFocusable"), true);
                    FInputModeGameAndUI Mode;
                    Mode.SetWidgetToFocus(Dialogue->TakeWidget());
                    Player->SetInputMode(Mode);
                }
            }
        }
        return true;
    }
}
