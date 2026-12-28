#include "ReditusBattleHUDWidget.h"
#include "ReditusBattleHUDPresenterComponent.h"
#include "../ATB/ReditusHackTargeting.h"
#include "ReditusTutorialPrivate.h"
#include "ReditusBattleHUDPolicy.h"
#include "ReditusBattleHUDInputPolicy.h"
#include "ReditusBattleHUDSkin.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/PrimitiveComponent.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/Spacer.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Font.h"
#include "Engine/LocalPlayer.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "GameFramework/InputSettings.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"
#include "Styling/CoreStyle.h"
#include "Styling/SlateBrush.h"
#include "Brushes/SlateColorBrush.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

namespace
{
    constexpr int32 MenuRows = 8;
    constexpr float BottomPanelHeight = 224.f;
    const EReditusHUDCommand CommandOrder[] = {
        EReditusHUDCommand::Attack, EReditusHUDCommand::Tech,
        EReditusHUDCommand::Items, EReditusHUDCommand::Defend,
        EReditusHUDCommand::ChangeParty, EReditusHUDCommand::Run,
        EReditusHUDCommand::ReadyAlly, EReditusHUDCommand::Hack
    };

    FText Text(const TCHAR* Value) { return FText::FromString(Value); }

    FText Numbers(float Current, float Maximum)
    {
        const auto Number = [](float Value) {
            return FText::AsNumber(FMath::IsFinite(Value) ? FMath::Max(0, FMath::RoundToInt(Value)) : 0);
        };
        return FText::Format(NSLOCTEXT("ReditusHUD", "ResourcePair", "{0}/{1}"), Number(Current), Number(Maximum));
    }

    template <typename Effect>
    constexpr auto ProtectedEnemyEffect(int) -> decltype(Effect::Protected)
    {
        return Effect::Protected;
    }

    template <typename Effect>
    constexpr Effect ProtectedEnemyEffect(...)
    {
        return Effect::Count;
    }

    struct FEnemyEffectArtwork
    {
        EReditusEnemyEffect Effect;
        uint8 GlyphIndex;
        const TCHAR* Label;
    };

    const FEnemyEffectArtwork* FindEnemyEffectArtwork(uint8 Kind)
    {
        using E = EReditusEnemyEffect;
        const E Effect = static_cast<E>(Kind);
        if (Effect == E::Count) return nullptr;

        // Glyph indices refer to the artwork slots in ReditusHUDSkin.
        static constexpr FEnemyEffectArtwork Artwork[] = {
            {E::Staggered, 0, TEXT("STAGGERED")},
            {E::Poison, 1, TEXT("POISON")},
            {E::Stun, 2, TEXT("STUN")},
            {E::Blind, 3, TEXT("BLIND")},
            {E::Sleep, 4, TEXT("SLEEP")},
            {E::Confusion, 5, TEXT("CONFUSION")},
            {E::Charm, 6, TEXT("CHARMED")},
            {E::Berserk, 7, TEXT("BERSERK")},
            {E::Taunt, 8, TEXT("TAUNTED")},
            {E::Exhausted, 9, TEXT("EXHAUSTED")},
            {E::Swallowed, 10, TEXT("SWALLOWED")},
            {E::Regen, 11, TEXT("REGEN")},
            {E::GuardUp, 12, TEXT("GUARD UP")},
            {ProtectedEnemyEffect<E>(0), 13, TEXT("PROTECTED")},
            {E::AccuracyUp, 14, TEXT("ACCURACY UP")},
            {E::CriticalUp, 15, TEXT("CRITICAL UP")},
            {E::Counter, 16, TEXT("COUNTER")},
            {E::AmpBlock, 22, TEXT("AMP BLOCK")},
            {E::Slow, ReditusHUDSkin::SlowGlyph, TEXT("SLOW")},
        };
        for (const FEnemyEffectArtwork& Entry : Artwork)
        {
            if (Entry.Effect == Effect) return &Entry;
        }
        return nullptr;
    }

    constexpr float OdinFullChargeSeconds = 3.f;
    const FName UpdateOdinSkillHoldName(TEXT("UpdateOdinSkillHold"));
    const FName ReleaseOdinSkillHoldName(TEXT("ReleaseOdinSkillHold"));

    UObject* ReadChargeObject(UObject* Owner, FName Name)
    {
        const auto* Property = IsValid(Owner) ? FindFProperty<FObjectPropertyBase>(Owner->GetClass(), Name) : nullptr;
        return Property ? Property->GetObjectPropertyValue_InContainer(Owner) : nullptr;
    }

    UObject* PendingOdinSkill(APlayerController* Player)
    {
        if (!IsValid(Player)) return nullptr;
        const UEnum* Enum = nullptr;
        int64 Value = INDEX_NONE;
        const auto* Property = FindFProperty<FProperty>(Player->GetClass(), TEXT("Skill Input Control"));
        if (const auto* EnumProperty = CastField<FEnumProperty>(Property))
        {
            Enum = EnumProperty->GetEnum();
            Value = EnumProperty->GetUnderlyingProperty()->GetSignedIntPropertyValue(
                EnumProperty->ContainerPtrToValuePtr<void>(Player));
        }
        else if (const auto* ByteProperty = CastField<FByteProperty>(Property))
        {
            Enum = ByteProperty->Enum;
            Value = ByteProperty->GetPropertyValue_InContainer(Player);
        }
        if (!Enum || Enum->GetFName() != TEXT("E_SkillsRequiringInput")) return nullptr;

        const FString Entry = Enum->GetNameStringByValue(Value);
        if (Entry != TEXT("NewEnumerator0") && Entry != TEXT("NewEnumerator2") && Entry != TEXT("NewEnumerator3"))
            return nullptr;

        UObject* BattleController = ReadChargeObject(Player, TEXT("battleController"));
        UObject* Attacker = ReadChargeObject(BattleController, TEXT("currentAttackingUnit"));
        UObject* Skill = ReadChargeObject(Attacker, TEXT("SpecialInputSkill"));
        return IsValid(Skill) ? Skill : nullptr;
    }

    bool HasOdinChargeEvents(APlayerController* Player)
    {
        const UFunction* Update = Player->FindFunction(UpdateOdinSkillHoldName);
        const UFunction* Release = Player->FindFunction(ReleaseOdinSkillHoldName);
        return Update && Update->NumParms == 1 && Update->ParmsSize == sizeof(float) &&
            FindFProperty<FFloatProperty>(Update, TEXT("HeldSeconds")) &&
            Release && Release->NumParms == 0;
    }

    FName HackDialogueAction(const FKey& Key)
    {
        if (Key == EKeys::Up || Key == EKeys::W || Key == EKeys::Gamepad_DPad_Up || Key == EKeys::Gamepad_LeftStick_Up)
            return TEXT("MenuUp");
        if (Key == EKeys::Down || Key == EKeys::S || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Gamepad_LeftStick_Down)
            return TEXT("MenuDown");
        if (Key == EKeys::E || Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
            return TEXT("MenuConfirm");
        return NAME_None;
    }

    /** Captures only the owning battle's keys inside the game widget path.
     * Menus and gameplay clicks share the same RequestCommand route.
     */
    class FHUDInputObserver final : public IInputProcessor
    {
    public:
        explicit FHUDInputObserver(UReditusBattleHUDWidget* InHUD) : HUD(InHUD) {}
        virtual void Tick(const float, FSlateApplication&, TSharedRef<ICursor>) override
        {
            if (OdinChargeKey.IsValid()) AdvanceOdinCharge(false);
        }
        virtual bool HandleKeyDownEvent(FSlateApplication&, const FKeyEvent& Event) override
        {
            if (!CanObserve(Event.GetUserIndex())) return false;
            if (HUD->ObserveEscapeButton(Event.GetKey(),true,Event.IsRepeat())) return true;
            if (ReditusHackTargeting::IsRecruitmentActive(HUD->GetOwningPlayer()))
            {
                if (!Event.IsRepeat()) HUD->ObserveKey(Event.GetKey());
                return RouteHackKey(Event.GetKey(), Event.IsRepeat());
            }
            if (!Event.IsRepeat()) HUD->ObserveKey(Event.GetKey());
            if (CaptureOdinChargePress(Event)) return true;
            if (HUD->bCaptureBattleInput && HUD->HasGameInputFocus())
                return HUD->HandleBattleKeyDown(Event.GetKey(),Event.IsRepeat());
            if (HUD->bCaptureBattleInput && HUD->HasGameInputFocus(true))
                return HUD->HandleTimedAttackKeyDown(Event.GetKey(),Event.IsRepeat());
            return false;
        }
        virtual bool HandleKeyUpEvent(FSlateApplication&, const FKeyEvent& Event) override
        {
            if (CanObserve(Event.GetUserIndex()) && HackKeysDown.Remove(Event.GetKey()) > 0) return true;
            if (!CanObserve(Event.GetUserIndex())) return false;
            const FKey Key = Event.GetKey();
            if (HUD->ObserveEscapeButton(Key,false)) return true;
            if (OdinKeysDown.Remove(Key) > 0)
            {
                if (Key == OdinChargeKey) AdvanceOdinCharge(true);
                return true;
            }
            const bool Owned=HUD->HandleBattleKeyUp(Event.GetKey());
            return Owned && HUD->bCaptureBattleInput && HUD->HasGameInputFocus(true);
        }
        virtual bool HandleAnalogInputEvent(FSlateApplication&, const FAnalogInputEvent& Event) override
        {
            const float Value = Event.GetAnalogValue();
            const float Previous = PreviousAxes.FindRef(Event.GetKey());
            PreviousAxes.Add(Event.GetKey(), Value);
            if (CanObserve(Event.GetUserIndex()) && HUD->ObserveEscapeAxis(Event.GetKey(),Value)) return true;
            if (CanObserve(Event.GetUserIndex()) && Event.GetKey() == EKeys::Gamepad_LeftY)
            {
                const int32 Up = ReditusHUDInputPolicy::TriggerEdge(FMath::Max(0.f, Previous), FMath::Max(0.f, Value));
                const int32 Down = ReditusHUDInputPolicy::TriggerEdge(FMath::Max(0.f, -Previous), FMath::Max(0.f, -Value));
                if (Up < 0) HackKeysDown.Remove(EKeys::Gamepad_LeftStick_Up);
                if (Down < 0) HackKeysDown.Remove(EKeys::Gamepad_LeftStick_Down);
                if (ReditusHackTargeting::IsRecruitmentActive(HUD->GetOwningPlayer()))
                {
                    const FKey Direction = Up > 0 ? EKeys::Gamepad_LeftStick_Up : Down > 0 ? EKeys::Gamepad_LeftStick_Down : FKey();
                    if (Direction.IsValid())
                    {
                        HUD->ObserveKey(Direction);
                        return RouteHackKey(Direction, false);
                    }
                    return HackKeysDown.Contains(EKeys::Gamepad_LeftStick_Up) || HackKeysDown.Contains(EKeys::Gamepad_LeftStick_Down);
                }
            }
            if (CanObserve(Event.GetUserIndex()) && ReditusHUDPolicy::MeaningfulAnalog(Previous, Value))
                HUD->ObserveKey(Event.GetKey());
            if ((FMath::Abs(Value)>0.30f || FMath::Abs(Previous)>0.30f) && CanObserve(Event.GetUserIndex()) && HUD->bCaptureBattleInput && HUD->HasGameInputFocus())
                return HUD->HandleBattleAnalog(Event.GetKey(),Previous,Value);
            return false;
        }
        virtual bool HandleMouseMoveEvent(FSlateApplication&, const FPointerEvent& Event) override
        {
            if (CanObserve(Event.GetUserIndex())) HUD->ObserveMouseMovement(Event.GetCursorDelta().SizeSquared());
            return false;
        }
        virtual bool HandleMouseButtonDownEvent(FSlateApplication&, const FPointerEvent& Event) override
        {
            if (CanObserve(Event.GetUserIndex())) HUD->ObserveKey(Event.GetEffectingButton());
            return false;
        }
    private:
        TSet<FKey> HackKeysDown;

        bool RouteHackKey(const FKey& Key, bool bRepeat)
        {
            const FName Action = HackDialogueAction(Key);
            if (Action.IsNone() || !HUD->HasGameInputFocus(true) || !HUD->GameplayInputRouter.IsBound()) return false;
            const bool bOwned = HackKeysDown.Contains(Key);
            // Slate can deliver the same stick push as both a key edge and an analog threshold.
            if ((!bRepeat && bOwned) || (bRepeat && (!bOwned || Action == TEXT("MenuConfirm"))))
                return true;
            if (!HUD->GameplayInputRouter.Execute(Action, Key)) return false;
            HackKeysDown.Add(Key);
            return true;
        }

        TWeakObjectPtr<UReditusBattleHUDWidget> HUD;
        TMap<FKey,float> PreviousAxes;
        TSet<FKey> OdinKeysDown;
        FKey OdinChargeKey;
        TWeakObjectPtr<UObject> ChargedSkill;
        float OdinChargeStartedAt = 0.f;

        bool CaptureOdinChargePress(const FKeyEvent& Event)
        {
            const FKey Key = Event.GetKey();
            // These are the keys displayed by the existing ATB skill prompt.
            if (Key != EKeys::E && Key != EKeys::Gamepad_FaceButton_Right) return false;
            if (Event.IsRepeat() && OdinKeysDown.Contains(Key)) return true;
            if (!Event.IsRepeat()) OdinKeysDown.Remove(Key);
            if (!HUD->bCaptureBattleInput || !HUD->HasGameInputFocus(true)) return false;

            APlayerController* Player = HUD->GetOwningPlayer();
            UObject* PendingSkill = PendingOdinSkill(Player);
            if (!PendingSkill || !HasOdinChargeEvents(Player) || !Player->GetWorld()) return false;

            // A key held from target confirmation has to be pressed again.
            if (Event.IsRepeat()) return true;
            OdinKeysDown.Add(Key);
            if (ChargedSkill.Get() != PendingSkill)
            {
                ChargedSkill = PendingSkill;
                OdinChargeKey = Key;
                OdinChargeStartedAt = Player->GetWorld()->GetTimeSeconds();
                AdvanceOdinCharge(false);
            }
            return true;
        }

        void AdvanceOdinCharge(bool bReleased)
        {
            APlayerController* Player = HUD.IsValid() ? HUD->GetOwningPlayer() : nullptr;
            UObject* Skill = ChargedSkill.Get();
            UWorld* World = IsValid(Player) ? Player->GetWorld() : nullptr;
            if (!World || !Skill || !HUD->bCaptureBattleInput ||
                !HUD->HasGameInputFocus(true) || PendingOdinSkill(Player) != Skill)
            {
                OdinChargeKey = FKey();
                ChargedSkill.Reset();
                return;
            }

            float HeldSeconds = FMath::Clamp(World->GetTimeSeconds() - OdinChargeStartedAt, 0.f, OdinFullChargeSeconds);
            const bool bFinish = bReleased || HeldSeconds >= OdinFullChargeSeconds;
            if (UFunction* Update = Player->FindFunction(UpdateOdinSkillHoldName))
                Player->ProcessEvent(Update, &HeldSeconds);
            if (bFinish)
            {
                // Keep the physical key claimed through its release even if
                // a full charge has already fired the spell.
                OdinChargeKey = FKey();
                ChargedSkill.Reset();
                if (PendingOdinSkill(Player) == Skill)
                    if (UFunction* Release = Player->FindFunction(ReleaseOdinSkillHoldName))
                        Player->ProcessEvent(Release, nullptr);
            }
        }

        bool CanObserve(uint32 UserIndex) const
        {
            if (!HUD.IsValid() || !HUD->IsInViewport()) return false;
            const ULocalPlayer* Player = HUD->GetOwningLocalPlayer();
            return !Player || Player->GetControllerId() < 0 || static_cast<uint32>(Player->GetControllerId()) == UserIndex;
        }
    };
}

UReditusBattleHUDButton::UReditusBattleHUDButton(const FObjectInitializer& Initializer) : Super(Initializer)
{
    IsFocusable = false;
}

void UReditusBattleHUDButton::Configure(UReditusBattleHUDWidget* OwnerHUD, EReditusHUDCommand InCommand, int32 InIndex)
{
    HUD = OwnerHUD;
    Command = InCommand;
    Index = InIndex;
    OnClicked.AddUniqueDynamic(this, &UReditusBattleHUDButton::Clicked);
    OnHovered.AddUniqueDynamic(this, &UReditusBattleHUDButton::Hovered);
}

void UReditusBattleHUDButton::Clicked() { if (IsValid(HUD)) HUD->HandleButton(Command, Index); }
void UReditusBattleHUDButton::Hovered() { if (IsValid(HUD)) HUD->HandleHover(Command, Index); }

UReditusBattleHUDWidget::UReditusBattleHUDWidget(const FObjectInitializer& Initializer) : Super(Initializer)
{
    bIsFocusable = true;
    ReadyUnitText=NSLOCTEXT("ReditusHUD","ReadyLabel","READY");
    ReadyUnitSwitchText=NSLOCTEXT("ReditusHUD","ReadyAllyLabel","READY ALLY");
    KeyboardBackKey=EKeys::B;
    GamepadBackKey=EKeys::Gamepad_FaceButton_Right;
    static ConstructorHelpers::FObjectFinderOptional<UFont> ExistingFont(
        TEXT("/Game/DialogueSystem/Font/final_fantasy_36_font_Font.final_fantasy_36_font_Font"));
    PixelFont = ExistingFont.Get();
    AmpIconWidgetClass=LoadClass<UUserWidget>(nullptr,TEXT("/Game/TurnBasedJRPGTemplate/Blueprints/UI/AmpUIcon.AmpUIcon_C"));

    const auto Glyph = [this](FName Key, const TCHAR* Asset) {
        const FString Path = FString::Printf(TEXT("/Game/textures/ButtonIcons/Xbox/%s.%s"), Asset, Asset);
        if (UTexture2D* Texture = LoadObject<UTexture2D>(nullptr, *Path)) GlyphTextures.Add(Key, Texture);
    };
    Glyph(EKeys::Gamepad_FaceButton_Bottom.GetFName(), TEXT("XboxOne_A"));
    Glyph(EKeys::Gamepad_FaceButton_Right.GetFName(), TEXT("XboxOne_B"));
    static ConstructorHelpers::FObjectFinderOptional<UTexture2D> OdinKeyboardEGlyph(
        TEXT("/Game/PushableActorProject/Blueprints/BasicPush/Texture/UI/T_PushKeyboard_E.T_PushKeyboard_E"));
    if (UTexture2D* KeyboardETexture = OdinKeyboardEGlyph.Get())
    {
        GlyphTextures.Add(EKeys::E.GetFName(), KeyboardETexture);
    }
    Glyph(EKeys::Gamepad_FaceButton_Left.GetFName(), TEXT("XboxOne_X"));
    Glyph(EKeys::Gamepad_FaceButton_Top.GetFName(), TEXT("XboxOne_Y"));
    Glyph(EKeys::Gamepad_LeftShoulder.GetFName(), TEXT("XboxOne_LB"));
    Glyph(EKeys::Gamepad_RightShoulder.GetFName(), TEXT("XboxOne_RB"));
    Glyph(EKeys::Gamepad_LeftTrigger.GetFName(), TEXT("XboxOne_LT"));
    Glyph(EKeys::Gamepad_RightTrigger.GetFName(), TEXT("XboxOne_RT"));
    Glyph(EKeys::Gamepad_Special_Left.GetFName(), TEXT("XboxOne_Windows"));
    Glyph(EKeys::Gamepad_Special_Right.GetFName(), TEXT("XboxOne_Menu"));
    Glyph(EKeys::Gamepad_RightThumbstick.GetFName(), TEXT("XboxOne_Right_Stick"));
    KeyboardShortcuts.Add(EReditusHUDCommand::Attack, EKeys::One);
    KeyboardShortcuts.Add(EReditusHUDCommand::Tech, EKeys::Two);
    KeyboardShortcuts.Add(EReditusHUDCommand::Items, EKeys::Three);
    KeyboardShortcuts.Add(EReditusHUDCommand::Defend, EKeys::Four);
    KeyboardShortcuts.Add(EReditusHUDCommand::Overdrive, EKeys::Five);
    KeyboardShortcuts.Add(EReditusHUDCommand::Hack, EKeys::Six);
    KeyboardShortcuts.Add(EReditusHUDCommand::Run, EKeys::R);
    KeyboardShortcuts.Add(EReditusHUDCommand::ChangeParty, EKeys::Z);
    KeyboardShortcuts.Add(EReditusHUDCommand::ReadyAlly, EKeys::Seven);
}

FSlateFontInfo UReditusBattleHUDWidget::Font(int32 Size) const
{
    FSlateFontInfo Result = PixelFont ? FSlateFontInfo(PixelFont, Size) : FCoreStyle::GetDefaultFontStyle("Bold", Size);
    Result.OutlineSettings.OutlineSize = 1;
    Result.OutlineSettings.OutlineColor = FLinearColor::Black;
    return Result;
}

void UReditusBattleHUDWidget::InitializeSkin()
{
    if (GoldFrameBrush.GetResourceObject()) return;
    const auto BuildBrush=[this](const ReditusHUDSkin::Image& Artwork,FMargin SliceMargin) {
        FSlateBrush Result=FSlateColorBrush(Panel);
        UTexture2D* SkinTexture=UTexture2D::CreateTransient(Artwork.Width,Artwork.Height,PF_B8G8R8A8);
        if (!SkinTexture || !SkinTexture->PlatformData || SkinTexture->PlatformData->Mips.Num()==0) return Result;
        SkinTexture->SRGB=true;
        SkinTexture->NeverStream=true;
        SkinTexture->Filter=TF_Bilinear;
        SkinTexture->AddressX=TA_Clamp;
        SkinTexture->AddressY=TA_Clamp;
        SkinTexture->LODGroup=TEXTUREGROUP_UI;
        FTexture2DMipMap& SkinMip=SkinTexture->PlatformData->Mips[0];
        FColor* Destination=reinterpret_cast<FColor*>(SkinMip.BulkData.Lock(LOCK_READ_WRITE));
        if (!Destination) { SkinMip.BulkData.Unlock(); return Result; }
        for (int32 I=0; I<Artwork.Width*Artwork.Height; ++I)
        {
            const ReditusHUDSkin::Pixel& Ink=Artwork.Pixels[static_cast<std::size_t>(I)];
            Destination[I]=FColor(Ink.R,Ink.G,Ink.B,Ink.A);
        }
        SkinMip.BulkData.Unlock();
        SkinTexture->UpdateResource();
        SkinTextures.Add(SkinTexture);
        Result=FSlateBrush();
        Result.SetResourceObject(SkinTexture);
        Result.ImageSize=FVector2D(Artwork.Width,Artwork.Height);
        Result.DrawAs=ESlateBrushDrawType::Box;
        Result.Margin=SliceMargin;
        Result.TintColor=FSlateColor(FLinearColor::White);
        return Result;
    };
    GoldFrameBrush=BuildBrush(ReditusHUDSkin::Frame(),FMargin(1.f/6.f));
    SelectedFrameBrush=BuildBrush(ReditusHUDSkin::Frame(true),FMargin(1.f/6.f));
    SilverFrameBrush=BuildBrush(ReditusHUDSkin::Frame(false,true),FMargin(1.f/6.f));
    SelectionHaloBrush=BuildBrush(ReditusHUDSkin::Halo(),FMargin(1.f/6.f));
    GaugeBackgroundBrush=BuildBrush(ReditusHUDSkin::Bar(false),FMargin(0.125f,0.25f));
    GaugeFillBrush=BuildBrush(ReditusHUDSkin::Bar(true),FMargin(0.125f,0.25f));
    ResolvedAmpBrush=AmpImageBrush;
    if (!ResolvedAmpBrush.GetResourceObject() && AmpIconWidgetClass && GetOwningPlayer())
    {
        AmpIconTemplate=CreateWidget<UUserWidget>(GetOwningPlayer(),AmpIconWidgetClass);
        if (AmpIconTemplate && AmpIconTemplate->WidgetTree)
        {
            TArray<UWidget*> IconWidgets;
            AmpIconTemplate->WidgetTree->GetAllWidgets(IconWidgets);
            for (UWidget* IconWidget : IconWidgets)
            {
                UImage* ExistingImage=Cast<UImage>(IconWidget);
                if (ExistingImage && ExistingImage->Brush.GetResourceObject())
                {
                    ResolvedAmpBrush=ExistingImage->Brush;
                    ResolvedAmpBrush.TintColor=FSlateColor(ResolvedAmpBrush.TintColor.GetSpecifiedColor()*ExistingImage->ColorAndOpacity);
                    break;
                }
            }
        }
    }
    if (!ResolvedAmpBrush.GetResourceObject()) ResolvedAmpBrush=BuildBrush(ReditusHUDSkin::AmpPoint(),FMargin(0.f));
    ResolvedAmpBrush.DrawAs=ESlateBrushDrawType::Image;
    ResolvedAmpBrush.ImageSize=FVector2D(22.f,22.f);
    ResolvedStaminaBrush=StaminaImageBrush;
    if (!ResolvedStaminaBrush.GetResourceObject())
        ResolvedStaminaBrush=BuildBrush(ReditusHUDSkin::StaminaFigure(),FMargin(0.f));
    ResolvedStaminaBrush.DrawAs=ESlateBrushDrawType::Image;
    ResolvedStaminaBrush.ImageSize=FVector2D(24.f,24.f);
    for (int32 Kind=0; Kind<ReditusHUDSkin::BadgeGlyphCount; ++Kind)
    {
        FSlateBrush Glyph=BuildBrush(ReditusHUDSkin::EnemyBadgeGlyph(Kind),FMargin(0.f));
        Glyph.DrawAs=ESlateBrushDrawType::Image;
        EnemyGlyphBrushes.Add(Glyph);
    }
}

void UReditusBattleHUDWidget::RefreshAmpImages(UHorizontalBox* IconHost,TArray<UImage*>& Images,int32 Total,int32 Committed)
{
    if (!IconHost) return;
    // A down-only ScaleBox on the card fits the existing art into narrow cards.
    // Keep every represented point; no cached layout geometry or resize tick.
    const int32 VisibleCount=FMath::Clamp(Total,0,8);
    if (Images.Num()!=VisibleCount)
    {
        IconHost->ClearChildren();
        Images.Reset();
        for (int32 I=0; I<VisibleCount; ++I)
        {
            UImage* Point=WidgetTree->ConstructWidget<UImage>();
            Point->SetBrush(ResolvedAmpBrush);
            Point->SetVisibility(ESlateVisibility::HitTestInvisible);
            USizeBox* PointSize=WidgetTree->ConstructWidget<USizeBox>();
            PointSize->SetWidthOverride(22.f);
            PointSize->SetHeightOverride(22.f);
            PointSize->AddChild(Point);
            UHorizontalBoxSlot* PointPlacement=IconHost->AddChildToHorizontalBox(PointSize);
            PointPlacement->SetPadding(FMargin(2.f,0.f));
            PointPlacement->SetVerticalAlignment(VAlign_Center);
            Images.Add(Point);
        }
    }
    for (int32 I=0; I<Images.Num(); ++I) Images[I]->SetRenderOpacity(I<Committed ? 1.f : 0.34f);
}

UTextBlock* UReditusBattleHUDWidget::MakeText(FText Value, int32 Size)
{
    UTextBlock* Result = WidgetTree->ConstructWidget<UTextBlock>();
    Result->SetText(Value);
    Result->SetFont(Font(Size));
    Result->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    Result->SetShadowOffset(FVector2D(1.f,1.f));
    Result->SetShadowColorAndOpacity(FLinearColor(0.f,0.f,0.f,0.9f));
    Result->SetVisibility(ESlateVisibility::HitTestInvisible);
    return Result;
}

void UReditusBattleHUDWidget::Place(UCanvasPanel* Canvas, UWidget* Widget, float X, float Y, float W, float H)
{
    UCanvasPanelSlot* LayoutSlot = Canvas->AddChildToCanvas(Widget);
    LayoutSlot->SetPosition(FVector2D(X,Y));
    LayoutSlot->SetSize(FVector2D(W,H));
}

void UReditusBattleHUDWidget::PlaceStretchX(UCanvasPanel* Canvas, UWidget* Widget, float Left, float Y, float Right, float H, float MinAnchor, float MaxAnchor)
{
    UCanvasPanelSlot* LayoutSlot = Canvas->AddChildToCanvas(Widget);
    LayoutSlot->SetAnchors(FAnchors(MinAnchor,0.f,MaxAnchor,0.f));
    LayoutSlot->SetOffsets(FMargin(Left,Y,Right,H));
}

UBorder* UReditusBattleHUDWidget::MakeFrame(UWidget* Content, FMargin FramePadding)
{
    UBorder* Outer = WidgetTree->ConstructWidget<UBorder>();
    Outer->SetBrush(GoldFrameBrush);
    Outer->SetBrushColor(FLinearColor::White);
    Outer->SetPadding(FMargin(2.f));
    Outer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    UBorder* Inner = WidgetTree->ConstructWidget<UBorder>();
    Inner->SetBrushColor(FLinearColor::Transparent);
    Inner->SetPadding(FramePadding);
    Inner->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Inner->AddChild(Content);
    Outer->AddChild(Inner);
    return Outer;
}

UReditusBattleHUDWidget::FButtonView UReditusBattleHUDWidget::MakeButton(EReditusHUDCommand Command, FText Label, int32 Index)
{
    FButtonView View;
    const bool MenuEntry=Command==EReditusHUDCommand::SelectMenuEntry;
    View.Command = Command;
    View.Index = Index;
    View.Button = WidgetTree->ConstructWidget<UReditusBattleHUDButton>();
    View.Button->Configure(this, Command, Index);
    UHorizontalBox* Contents = WidgetTree->ConstructWidget<UHorizontalBox>();
    View.Glyph = WidgetTree->ConstructWidget<UImage>();
    View.Glyph->SetVisibility(ESlateVisibility::HitTestInvisible);
    const bool Compact = Command==EReditusHUDCommand::IncreaseAmp || Command==EReditusHUDCommand::DecreaseAmp ||
        Command==EReditusHUDCommand::Run || Command==EReditusHUDCommand::Block || Command==EReditusHUDCommand::Cancel ||
        Command==EReditusHUDCommand::ToggleAlternate || Command==EReditusHUDCommand::Overdrive;
    View.GlyphBox = WidgetTree->ConstructWidget<USizeBox>();
    View.GlyphBox->SetWidthOverride(Compact ? 24.f : 32.f);
    View.GlyphBox->SetHeightOverride(Compact ? 24.f : 32.f);
    View.GlyphBox->AddChild(View.Glyph);
    UHorizontalBoxSlot* GlyphSlot = Contents->AddChildToHorizontalBox(View.GlyphBox);
    GlyphSlot->SetVerticalAlignment(VAlign_Center);
    GlyphSlot->SetPadding(FMargin(MenuEntry ? 1.f : 4.f,0.f));
    View.Key = MakeText(FText::GetEmpty(), 15);
    Contents->AddChildToHorizontalBox(View.Key)->SetVerticalAlignment(VAlign_Center);
    if (MenuEntry)
    {
        View.GlyphBox->SetVisibility(ESlateVisibility::Collapsed);
        View.Key->SetVisibility(ESlateVisibility::Collapsed);
        View.Icon=WidgetTree->ConstructWidget<UImage>();
        View.Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        USizeBox* IconSize=WidgetTree->ConstructWidget<USizeBox>();
        IconSize->SetWidthOverride(26.f);
        IconSize->SetHeightOverride(26.f);
        IconSize->AddChild(View.Icon);
        UHorizontalBoxSlot* IconPlacement=Contents->AddChildToHorizontalBox(IconSize);
        IconPlacement->SetVerticalAlignment(VAlign_Center);
        IconPlacement->SetPadding(FMargin(2.f,0.f));
    }
    View.Label = MakeText(Label, Compact ? 17 : Command == EReditusHUDCommand::SelectMenuEntry ? 18 : 20);
    UWidget* LabelContent=View.Label;
    const bool bFitLabel = MenuEntry || Command == EReditusHUDCommand::Run;
    if (bFitLabel)
    {
        UScaleBox* NameScale=WidgetTree->ConstructWidget<UScaleBox>();
        NameScale->SetStretch(EStretch::ScaleToFit);
        NameScale->SetStretchDirection(EStretchDirection::DownOnly);
        auto* NamePlacement=CastChecked<UScaleBoxSlot>(NameScale->AddChild(View.Label));
        NamePlacement->SetHorizontalAlignment(MenuEntry ? HAlign_Left : HAlign_Center);
        NamePlacement->SetVerticalAlignment(VAlign_Center);
        LabelContent=NameScale;
    }
    UHorizontalBoxSlot* LabelSlot = Contents->AddChildToHorizontalBox(LabelContent);
    LabelSlot->SetPadding(FMargin(MenuEntry ? 3.f : 8.f,0.f));
    LabelSlot->SetVerticalAlignment(VAlign_Center);
    if (bFitLabel) LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    if (MenuEntry)
    {
        View.Detail = MakeText(FText::GetEmpty(),16);
        View.Detail->SetJustification(ETextJustify::Right);
        USizeBox* DetailSize = WidgetTree->ConstructWidget<USizeBox>();
        View.DetailBox=DetailSize;
        DetailSize->SetMinDesiredWidth(28.f);
        DetailSize->AddChild(View.Detail);
        Contents->AddChildToHorizontalBox(DetailSize)->SetVerticalAlignment(VAlign_Center);
    }
    UButtonSlot* ContentPlacement=CastChecked<UButtonSlot>(View.Button->AddChild(Contents));
    if (bFitLabel) ContentPlacement->SetHorizontalAlignment(HAlign_Fill);
    FButtonStyle Style = View.Button->WidgetStyle;
    Style.Normal = Command==EReditusHUDCommand::CycleBattleSpeed ? GoldFrameBrush : SilverFrameBrush;
    Style.Hovered = SelectedFrameBrush;
    Style.Pressed = SelectedFrameBrush;
    Style.Disabled = SilverFrameBrush;
    Style.NormalPadding=FMargin(MenuEntry ? 3.f : 8.f,3.f);
    Style.PressedPadding=Style.NormalPadding;
    View.Button->SetStyle(Style);
    return View;
}

TSharedRef<SWidget> UReditusBattleHUDWidget::RebuildWidget()
{
    if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("NativeHUDTree"));
    BuildLayout();
    return Super::RebuildWidget();
}

void UReditusBattleHUDWidget::BuildLayout()
{
    InitializeSkin();
    Cards.Reset(); Buttons.Reset(); ListButtons.Reset(); UtilityButtons.Reset();
    // Use the actual player viewport. A fixed 16:9 ScaleBox left unused side
    // margins in shorter windows and lifted the HUD above the viewport bottom.
    DesignCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    DesignCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetTree->RootWidget = DesignCanvas;

    EnemyBadges.Reset();
    DisplayedEnemyDetails.Reset();
    EnemyBadgeCanvas=WidgetTree->ConstructWidget<UCanvasPanel>();
    EnemyBadgeCanvas->SetVisibility(ESlateVisibility::HitTestInvisible);
    UCanvasPanelSlot* EnemyLayer=DesignCanvas->AddChildToCanvas(EnemyBadgeCanvas);
    EnemyLayer->SetAnchors(FAnchors(0.f,0.f,1.f,1.f));
    EnemyLayer->SetOffsets(FMargin(0.f));

    UVerticalBox* TargetContent=WidgetTree->ConstructWidget<UVerticalBox>();
    TargetName=MakeText(TargetLabel,24);
    TargetName->SetColorAndOpacity(FSlateColor(Gold));
    TargetContent->AddChildToVerticalBox(TargetName);
    TargetDetails=WidgetTree->ConstructWidget<UVerticalBox>();
    TargetContent->AddChildToVerticalBox(TargetDetails);
    TargetConfirm=MakeButton(EReditusHUDCommand::Attack,NSLOCTEXT("ReditusHUD","ConfirmTarget","CONFIRM"));
    FButtonStyle TargetConfirmStyle=TargetConfirm.Button->WidgetStyle;
    TargetConfirmStyle.Normal=SelectedFrameBrush;
    TargetConfirm.Button->SetStyle(TargetConfirmStyle);
    TargetContent->AddChildToVerticalBox(TargetConfirm.Button)->SetPadding(FMargin(0.f,6.f,0.f,0.f));
    TargetFrame=MakeFrame(TargetContent,FMargin(14.f,8.f));
    TargetFrame->SetVisibility(ESlateVisibility::Collapsed);
    UCanvasPanelSlot* TargetPlacement=DesignCanvas->AddChildToCanvas(TargetFrame);
    TargetPlacement->SetPosition(FVector2D(16.f,16.f));
    TargetPlacement->SetAutoSize(true);

    UHorizontalBox* ActionContent=WidgetTree->ConstructWidget<UHorizontalBox>();
    ActionElement=WidgetTree->ConstructWidget<UImage>();
    ActionElement->SetVisibility(ESlateVisibility::HitTestInvisible);
    ActionElementBox=WidgetTree->ConstructWidget<USizeBox>();
    ActionElementBox->SetWidthOverride(36.f);
    ActionElementBox->SetHeightOverride(36.f);
    UBorder* ActionIconFrame=WidgetTree->ConstructWidget<UBorder>();
    ActionIconFrame->SetBrush(SilverFrameBrush);
    ActionIconFrame->SetBrushColor(FLinearColor::White);
    ActionIconFrame->SetPadding(FMargin(4.f));
    ActionIconFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
    ActionIconFrame->AddChild(ActionElement);
    ActionElementBox->AddChild(ActionIconFrame);
    UHorizontalBoxSlot* ElementPlacement=ActionContent->AddChildToHorizontalBox(ActionElementBox);
    ElementPlacement->SetVerticalAlignment(VAlign_Center);
    ElementPlacement->SetPadding(FMargin(0.f,0.f,10.f,0.f));
    ActionName=MakeText(FText::GetEmpty(),25);
    ActionName->SetColorAndOpacity(FSlateColor(Gold));
    ActionContent->AddChildToHorizontalBox(ActionName)->SetVerticalAlignment(VAlign_Center);
    OdinChargeGlyph = WidgetTree->ConstructWidget<UImage>();
    OdinChargeGlyph->SetVisibility(ESlateVisibility::Collapsed);
    UHorizontalBoxSlot* OdinGlyphPlacement = ActionContent->AddChildToHorizontalBox(OdinChargeGlyph);
    OdinGlyphPlacement->SetVerticalAlignment(VAlign_Center);
    OdinGlyphPlacement->SetPadding(FMargin(8.f, 0.f));

    OdinChargeTail = MakeText(NSLOCTEXT("ReditusHUD", "OdinChargeTail", "TO CHARGE"), 25);
    OdinChargeTail->SetColorAndOpacity(FSlateColor(Gold));
    OdinChargeTail->SetVisibility(ESlateVisibility::Collapsed);
    ActionContent->AddChildToHorizontalBox(OdinChargeTail)->SetVerticalAlignment(VAlign_Center);
    ActionFrame=MakeFrame(ActionContent,FMargin(14.f,6.f));
    UCanvasPanelSlot* ActionPlacement=DesignCanvas->AddChildToCanvas(ActionFrame);
    ActionPlacement->SetAnchors(FAnchors(0.5f,0.f));
    ActionPlacement->SetAlignment(FVector2D(0.5f,0.f));
    ActionPlacement->SetPosition(FVector2D(0.f,16.f));
    ActionPlacement->SetAutoSize(true);

    // Keep a full gauge visible alongside the current action and any queued notices.
    UVerticalBox* Alerts=WidgetTree->ConstructWidget<UVerticalBox>();
    OverdriveWarningText=MakeText(FText::GetEmpty(),25);
    OverdriveWarningText->SetJustification(ETextJustify::Center);
    OverdriveWarningText->SetAutoWrapText(true);
    OverdriveWarningText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f,0.48f,0.16f)));
    USizeBox* WarningSize=WidgetTree->ConstructWidget<USizeBox>();
    WarningSize->SetMaxDesiredWidth(820.f);
    WarningSize->AddChild(OverdriveWarningText);
    OverdriveWarningFrame=MakeFrame(WarningSize,FMargin(18.f,8.f));
    OverdriveWarningFrame->SetVisibility(ESlateVisibility::Collapsed);
    auto* WarningSlot=Alerts->AddChildToVerticalBox(OverdriveWarningFrame);
    WarningSlot->SetHorizontalAlignment(HAlign_Center);
    WarningSlot->SetPadding(FMargin(0.f,0.f,0.f,8.f));

    NoticeText=MakeText(FText::GetEmpty(),23);
    NoticeText->SetAutoWrapText(true);
    NoticeText->SetJustification(ETextJustify::Center);
    NoticeText->SetColorAndOpacity(Gold);
    USizeBox* NoticeSize=WidgetTree->ConstructWidget<USizeBox>();
    NoticeSize->SetWidthOverride(820.f);
    NoticeSize->AddChild(NoticeText);
    NoticeFrame=MakeFrame(NoticeSize,FMargin(20.f,10.f));
    NoticeFrame->SetVisibility(ESlateVisibility::Collapsed);
    Alerts->AddChildToVerticalBox(NoticeFrame)->SetHorizontalAlignment(HAlign_Center);
    auto* NoticePlacement=DesignCanvas->AddChildToCanvas(Alerts);
    NoticePlacement->SetAnchors(FAnchors(0.5f,0.f));
    NoticePlacement->SetAlignment(FVector2D(0.5f,0.f));
    NoticePlacement->SetPosition(FVector2D(0.f,90.f));
    NoticePlacement->SetAutoSize(true);
    NoticePlacement->SetZOrder(90);

    FButtonView Speed = MakeButton(EReditusHUDCommand::CycleBattleSpeed,Text(TEXT("BATTLE SPEED 1x")));
    SpeedText = Speed.Label;
    UtilityButtons.Add(Speed);
    Place(DesignCanvas,Speed.Button,-326.f,16.f,310.f,55.f);
    CastChecked<UCanvasPanelSlot>(Speed.Button->Slot)->SetAnchors(FAnchors(1.f,0.f));

    const float SideMargin = FMath::Max(0.f,BottomHUDSideMargin);
    const float BottomInset = FMath::Max(0.f,BottomHUDInset);
    const float PartyShare = FMath::Clamp(PartyWidthFraction,0.55f,0.70f);
    UCanvasPanel* Bottom = WidgetTree->ConstructWidget<UCanvasPanel>();
    Bottom->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    UBorder* BottomFrame = MakeFrame(Bottom,FMargin(4.f));
    UCanvasPanelSlot* BottomPlacement = DesignCanvas->AddChildToCanvas(BottomFrame);
    BottomPlacement->SetAnchors(FAnchors(0.f,1.f,1.f,1.f));
    BottomPlacement->SetOffsets(FMargin(SideMargin,-BottomPanelHeight-BottomInset,SideMargin,BottomPanelHeight));

    PartyCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    PartyCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    PlaceStretchX(Bottom,PartyCanvas,0.f,0.f,12.f,204.f,0.f,PartyShare);
    CommandRegion = WidgetTree->ConstructWidget<UCanvasPanel>();
    CommandRegion->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    PlaceStretchX(Bottom,CommandRegion,0.f,0.f,0.f,212.f,PartyShare,1.f);
    const EReditusHUDCommand AmpCommands[] = {EReditusHUDCommand::DecreaseAmp,EReditusHUDCommand::IncreaseAmp};
    const TCHAR* AmpLabels[] = {TEXT("- AMP"),TEXT("+ AMP")};
    for (int32 I=0; I<2; ++I)
    {
        FButtonView Button = MakeButton(AmpCommands[I],Text(AmpLabels[I]));
        UtilityButtons.Add(Button);
        Place(CommandRegion,Button.Button,I*132.f,0.f,126.f,32.f);
    }
    FButtonView Overdrive=MakeButton(EReditusHUDCommand::Overdrive,Text(TEXT("OVERDRIVE")));
    UtilityButtons.Add(Overdrive);
    Place(CommandRegion,Overdrive.Button,-262.f,0.f,262.f,32.f);
    CastChecked<UCanvasPanelSlot>(Overdrive.Button->Slot)->SetAnchors(FAnchors(1.f,0.f));

    CommandCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    CommandCanvas->SetVisibility(ESlateVisibility::Collapsed);
    PlaceStretchX(CommandRegion,CommandCanvas,0.f,38.f,0.f,174.f);
    for (int32 I=0; I<8; ++I)
    {
        const EReditusHUDCommand Command = CommandOrder[I];
        FButtonView Button = MakeButton(Command,Command==EReditusHUDCommand::ReadyAlly ? ReadyUnitSwitchText : CommandLabel(Command));
        Buttons.Add(Button);
        const int32 Face=I%4;
        const float LeftEdge=Face==1 ? 0.f : Face==2 ? 0.60f : 0.30f;
        const float RightEdge=LeftEdge+0.40f;
        const float Y=Face==3 ? 0.f : Face==0 ? 112.f : 56.f;
        PlaceStretchX(CommandCanvas,Button.Button,2.f,Y,2.f,46.f,LeftEdge,RightEdge);
    }
    FButtonView More=MakeButton(EReditusHUDCommand::ToggleAlternate,Text(TEXT("HOLD\nMORE")));
    More.Label->SetFont(Font(13));
    UtilityButtons.Add(More);
    PlaceStretchX(CommandCanvas,More.Button,2.f,54.f,2.f,50.f,0.40f,0.60f);

    // The list fills its host: two scrolling entry columns and a description column.
    MenuHost = WidgetTree->ConstructWidget<UOverlay>();
    MenuHost->SetVisibility(ESlateVisibility::Collapsed);
    PlaceStretchX(CommandRegion,MenuHost,0.f,0.f,0.f,212.f);
    ListCanvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    ListCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    UOverlaySlot* ListPlacement=MenuHost->AddChildToOverlay(ListCanvas);
    ListPlacement->SetHorizontalAlignment(HAlign_Fill);
    ListPlacement->SetVerticalAlignment(VAlign_Fill);
    MenuHeader = MakeText(FText::GetEmpty(),24);
    MenuHeader->SetColorAndOpacity(FSlateColor(Gold));
    PlaceStretchX(ListCanvas,MenuHeader,2.f,0.f,6.f,30.f,0.f,0.66f);
    EntryScroll=WidgetTree->ConstructWidget<UScrollBox>();
    EntryScroll->SetOrientation(Orient_Vertical);
    EntryScroll->SetScrollBarVisibility(ESlateVisibility::Visible);
    EntryScroll->SetClipping(EWidgetClipping::ClipToBounds);
    PlaceStretchX(ListCanvas,EntryScroll,0.f,34.f,6.f,176.f,0.f,0.66f);
    EntryRows=WidgetTree->ConstructWidget<UVerticalBox>();
    UScrollBoxSlot* RowsPlacement=CastChecked<UScrollBoxSlot>(EntryScroll->AddChild(EntryRows));
    RowsPlacement->SetHorizontalAlignment(HAlign_Fill);
    RowsPlacement->SetVerticalAlignment(VAlign_Top);
    UTextBlock* DescriptionHeading=MakeText(Text(TEXT("DESCRIPTION")),18);
    DescriptionHeading->SetColorAndOpacity(FSlateColor(Gold));
    PlaceStretchX(ListCanvas,DescriptionHeading,12.f,2.f,4.f,28.f,0.66f,1.f);
    MenuDescription = MakeText(FText::GetEmpty(),ListDescriptionSize);
    MenuDescription->SetAutoWrapText(true);
    UScrollBox* DescriptionScroll=WidgetTree->ConstructWidget<UScrollBox>();
    DescriptionScroll->SetOrientation(Orient_Vertical);
    DescriptionScroll->SetClipping(EWidgetClipping::ClipToBounds);
    UScrollBoxSlot* DescriptionPlacement=CastChecked<UScrollBoxSlot>(DescriptionScroll->AddChild(MenuDescription));
    DescriptionPlacement->SetHorizontalAlignment(HAlign_Fill);
    PlaceStretchX(ListCanvas,DescriptionScroll,12.f,34.f,4.f,176.f,0.66f,1.f);
    for (const float DividerPosition : {0.33f,0.66f})
    {
        UBorder* Divider=WidgetTree->ConstructWidget<UBorder>();
        Divider->SetBrushColor(FLinearColor(Gold.R,Gold.G,Gold.B,0.30f));
        Divider->SetPadding(FMargin(0.f));
        Divider->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(ListCanvas,Divider,0.f,34.f,1.f,176.f);
        CastChecked<UCanvasPanelSlot>(Divider->Slot)->SetAnchors(FAnchors(DividerPosition,0.f));
    }
    if (HostedMenu) MenuHost->AddChildToOverlay(HostedMenu);
    Party.SetNum(ReditusHUDPolicy::MaxActiveUnits);
    BuildCards();
    BuildEscapeOverlay();
    Refresh();
}

void UReditusBattleHUDWidget::BuildCards()
{
    if (!PartyCanvas) return;
    PartyCanvas->ClearChildren();
    Cards.Reset();
    const int32 Count = ReditusHUDPolicy::MaxActiveUnits;
    const auto Bar = [this](FLinearColor Color) {
        UProgressBar* Result = WidgetTree->ConstructWidget<UProgressBar>();
        FProgressBarStyle Style;
        Style.BackgroundImage = GaugeBackgroundBrush;
        Style.FillImage = GaugeFillBrush;
        Result->WidgetStyle = Style;
        Result->SetFillColorAndOpacity(Color);
        Result->SetVisibility(ESlateVisibility::HitTestInvisible);
        return Result;
    };
    for (int32 I=0; I<Count; ++I)
    {
        const float LeftEdge=static_cast<float>(I)/Count;
        const float RightEdge=static_cast<float>(I+1)/Count;
        const float LeftInset=I==0 ? 0.f : 4.f;
        const float RightInset=I==Count-1 ? 0.f : 4.f;
        FCard Card;
        Card.SelectionGlow=WidgetTree->ConstructWidget<UImage>();
        Card.SelectionGlow->SetBrush(SelectionHaloBrush);
        Card.SelectionGlow->SetVisibility(ESlateVisibility::HitTestInvisible);
        PlaceStretchX(PartyCanvas,Card.SelectionGlow,LeftInset-4.f,-4.f,RightInset-4.f,212.f,LeftEdge,RightEdge);
        UCanvasPanel* Content = WidgetTree->ConstructWidget<UCanvasPanel>();
        Card.Content=Content;
        Content->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Card.Frame = MakeFrame(Content,FMargin(5.f));
        PlaceStretchX(PartyCanvas,Card.Frame,LeftInset,0.f,RightInset,204.f,LeftEdge,RightEdge);
        UReditusBattleHUDButton* Select = WidgetTree->ConstructWidget<UReditusBattleHUDButton>();
        Card.Select=Select;
        Select->Configure(this,EReditusHUDCommand::SelectPartyCard,I);
        FButtonStyle Transparent = Select->WidgetStyle;
        Transparent.Normal = FSlateColorBrush(FLinearColor::Transparent);
        Transparent.Hovered = FSlateColorBrush(FLinearColor(1.f,1.f,1.f,0.05f));
        Transparent.Pressed = FSlateColorBrush(FLinearColor(1.f,1.f,1.f,0.10f));
        Transparent.Disabled = FSlateColorBrush(FLinearColor::Transparent);
        Select->SetStyle(Transparent);
        PlaceStretchX(Content,Select,0.f,0.f,0.f,190.f);
        Card.Portrait = WidgetTree->ConstructWidget<UImage>();
        Card.Portrait->SetVisibility(ESlateVisibility::HitTestInvisible);
        UScaleBox* PortraitScale = WidgetTree->ConstructWidget<UScaleBox>();
        PortraitScale->SetStretch(EStretch::ScaleToFit);
        PortraitScale->SetVisibility(ESlateVisibility::HitTestInvisible);
        PortraitScale->AddChild(Card.Portrait);
        UBorder* PortraitSurround=MakeFrame(PortraitScale,FMargin(3.f));
        PortraitSurround->SetBrush(SilverFrameBrush);
        Place(Content,PortraitSurround,2.f,33.f,88.f,130.f);
        Card.Name = MakeText(FText::GetEmpty(),22);
        Card.Name->SetColorAndOpacity(FSlateColor(Gold));
        Card.Name->SetClipping(EWidgetClipping::ClipToBounds);
        PlaceStretchX(Content,Card.Name,8.f,0.f,106.f,29.f);
        Card.ReadyLabel=MakeText(FText::GetEmpty(),16);
        Card.ReadyLabel->SetColorAndOpacity(FSlateColor(Gold));
        Card.ReadyLabel->SetJustification(ETextJustify::Right);
        Place(Content,Card.ReadyLabel,-106.f,2.f,94.f,25.f);
        CastChecked<UCanvasPanelSlot>(Card.ReadyLabel->Slot)->SetAnchors(FAnchors(1.f,0.f));
        Card.StatusIconRow=WidgetTree->ConstructWidget<UHorizontalBox>();
        Card.StatusIconRow->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Card.StatusIconRow->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Content,Card.StatusIconRow,-106.f,0.f,94.f,29.f);
        CastChecked<UCanvasPanelSlot>(Card.StatusIconRow->Slot)->SetAnchors(FAnchors(1.f,0.f));
        const float X = 94.f;
        Card.HPBar = Bar(FLinearColor(0.f,0.85f,0.28f,1.f));
        Card.MPBar = Bar(FLinearColor(0.f,0.40f,0.95f,1.f));
        Card.ATBBar = Bar(FLinearColor(1.f,0.72f,0.06f,1.f));
        Card.ODBar = Bar(FLinearColor(0.65f,0.15f,1.f,1.f));
        UProgressBar* Bars[] = {Card.HPBar,Card.MPBar,Card.ATBBar,Card.ODBar};
        const TCHAR* Labels[] = {TEXT("HP"),TEXT("MP"),TEXT("ATB"),TEXT("OD")};
        for (int32 J=0; J<4; ++J)
        {
            Place(Content,MakeText(Text(Labels[J]),15),X,39.f+J*31.f,38.f,20.f);
            PlaceStretchX(Content,Bars[J],X+39.f,42.f+J*31.f,8.f,18.f);
        }
        Card.HPDestinationBar=Bar(FLinearColor(0.f,0.85f,0.28f,1.f));
        FProgressBarStyle DestinationStyle=Card.HPDestinationBar->WidgetStyle;
        DestinationStyle.BackgroundImage.DrawAs=ESlateBrushDrawType::NoDrawType;
        Card.HPDestinationBar->WidgetStyle=DestinationStyle;
        PlaceStretchX(Content,Card.HPDestinationBar,X+39.f,42.f,8.f,18.f);
        Card.HPDestinationBar->SetVisibility(ESlateVisibility::Collapsed);
        Card.HP = MakeText(FText::GetEmpty(),15);
        Card.MP = MakeText(FText::GetEmpty(),15);
        Card.ATB = MakeText(FText::GetEmpty(),15);
        Card.OD = MakeText(FText::GetEmpty(),15);
        UTextBlock* Values[] = {Card.HP,Card.MP,Card.ATB,Card.OD};
        for (int32 J=0; J<4; ++J)
        {
            Values[J]->SetJustification(ETextJustify::Right);
            PlaceStretchX(Content,Values[J],X+39.f,40.f+J*31.f,8.f,20.f);
        }
        // The portrait's existing footer stays separate from the AMP controls.
        Card.StaminaIcon=WidgetTree->ConstructWidget<UImage>();
        Card.StaminaIcon->SetBrush(ResolvedStaminaBrush);
        Card.StaminaIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
        Place(Content,Card.StaminaIcon,8.f,167.f,24.f,24.f);
        Card.Stamina=MakeText(FText::GetEmpty(),20);
        Card.Stamina->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Content,Card.Stamina,38.f,166.f,48.f,26.f);
        Card.Amp = MakeText(FText::GetEmpty(),15);
        Place(Content,Card.Amp,94.f,169.f,82.f,23.f);
        Card.AmpIcons=WidgetTree->ConstructWidget<UHorizontalBox>();
        Card.AmpIcons->SetVisibility(ESlateVisibility::HitTestInvisible);
        Card.AmpIcons->SetClipping(EWidgetClipping::ClipToBounds);
        UScaleBox* AmpScale=WidgetTree->ConstructWidget<UScaleBox>();
        AmpScale->SetStretch(EStretch::ScaleToFit);
        AmpScale->SetStretchDirection(EStretchDirection::DownOnly);
        AmpScale->SetVisibility(ESlateVisibility::HitTestInvisible);
        UScaleBoxSlot* AmpPlacement=CastChecked<UScaleBoxSlot>(AmpScale->AddChild(Card.AmpIcons));
        AmpPlacement->SetHorizontalAlignment(HAlign_Left);
        AmpPlacement->SetVerticalAlignment(VAlign_Center);
        PlaceStretchX(Content,AmpScale,176.f,168.f,8.f,24.f);
        Cards.Add(Card);
    }
}

void UReditusBattleHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (!InputObserver.IsValid() && FSlateApplication::IsInitialized())
    {
        InputObserver = MakeShared<FHUDInputObserver>(this);
        FSlateApplication::Get().RegisterInputPreProcessor(InputObserver,0);
    }
    Refresh();
}

void UReditusBattleHUDWidget::NativeDestruct()
{
    if (InputObserver.IsValid() && FSlateApplication::IsInitialized())
        FSlateApplication::Get().UnregisterInputPreProcessor(InputObserver);
    InputObserver.Reset();
    Super::NativeDestruct();
}

const FReditusBattleHUDUnit* UReditusBattleHUDWidget::Selected() const
{
    return Party.IsValidIndex(SelectedIndex) ? &Party[SelectedIndex] : nullptr;
}

AActor* UReditusBattleHUDWidget::GetSelectedUnit() const
{
    const FReditusBattleHUDUnit* Data = Selected();
    return Data && IsValid(Data->Unit) ? Data->Unit : nullptr;
}

void UReditusBattleHUDWidget::SetPartySnapshot(const TArray<FReditusBattleHUDUnit>& Units)
{
    AActor* Previous = GetSelectedUnit();
    Party.SetNum(ReditusHUDPolicy::MaxActiveUnits);
    // Inputs are display positions, not a compact living-actor array. Keep KO
    // snapshots whose actor has been destroyed, and leave unused slots blank.
    TArray<FReditusBattleHUDUnit> Snapshot=Units;
    for (int32 I=0; I<Party.Num(); ++I)
    {
        Party[I]=Snapshot.IsValidIndex(I) ? Snapshot[I] : FReditusBattleHUDUnit();
    }
    SelectedIndex = Party.IndexOfByPredicate([Previous](const FReditusBattleHUDUnit& Data) {
        return Previous && Data.Unit==Previous && IsValid(Data.Unit) && Data.HP>0.f;
    });
    if (SelectedIndex == INDEX_NONE)
    {
        SelectedIndex = Party.IndexOfByPredicate([](const FReditusBattleHUDUnit& Data) {
            return IsValid(Data.Unit) && Data.HP > 0.f && Data.bReadyForCommands;
        });
        if (SelectedIndex == INDEX_NONE)
            SelectedIndex=Party.IndexOfByPredicate([](const FReditusBattleHUDUnit& Data) { return IsValid(Data.Unit) && Data.HP>0.f; });
    }
    if (IsMenuOpen())
    {
        const FReditusBattleHUDUnit* Owner=Selected();
        if (!Owner || Owner->Unit!=MenuOwner || !IsValid(MenuOwner) || Owner->HP<=0.f)
        {
            AActor* PreviousOwner=MenuOwner;
            CloseListMenu();
            OnMenuCancelled.Broadcast(PreviousOwner);
        }
    }
    if (Cards.Num()!=ReditusHUDPolicy::MaxActiveUnits) BuildCards();
    Refresh();
    if (Previous != GetSelectedUnit()) OnSelectedUnitChanged.Broadcast(GetSelectedUnit());
}

bool UReditusBattleHUDWidget::SelectReadyUnit(AActor* Unit)
{
    if (ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return false;
    const int32 Index = Party.IndexOfByPredicate([Unit](const FReditusBattleHUDUnit& Data) {
        return Data.Unit == Unit && IsValid(Unit) && Data.HP>0.f && Data.bCanAct && Data.bReadyForCommands && !Data.bQueued;
    });
    if (Index == INDEX_NONE || IsMenuOpen() || bTargetSelectionActive) return false;
    // A rejected handoff must not move the portrait highlight away from the
    // actor that actually owns commands (for example, after a stagger hit).
    if (SelectionRouter.IsBound() && !SelectionRouter.Execute(Unit)) return false;
    AActor* Previous = GetSelectedUnit();
    SelectedIndex = Index;
    Refresh();
    if (Previous != Unit) OnSelectedUnitChanged.Broadcast(Unit);
    return true;
}

void UReditusBattleHUDWidget::SetReadyUnitOrder(const TArray<AActor*>& Units)
{
    ReadyUnitOrder.Reset();
    for (AActor* Unit : Units) if (IsValid(Unit)) ReadyUnitOrder.AddUnique(TWeakObjectPtr<AActor>(Unit));
}

void UReditusBattleHUDWidget::SetCommandsEnabled(bool bEnabled)
{
    const bool WasEnabled = bCommandsEnabled;
    bCommandsEnabled = bEnabled;
    if (!bEnabled && !IsMenuOpen()) SetAlternateCommands(false);
    Refresh();
    if (!WasEnabled && bEnabled && bAutoFocusCommandPanel && !IsMenuOpen()) FocusCommands();
}

void UReditusBattleHUDWidget::SetReactionWindow(bool bEnabled)
{
    if (bReactionWindow == bEnabled) return;
    bReactionWindow = bEnabled;
    Refresh();
}

void UReditusBattleHUDWidget::SetTargetSelectionActive(bool bEnabled)
{
    if (bTargetSelectionActive==bEnabled) return;
    bTargetSelectionActive=bEnabled;
    if (bEnabled)
    {
        SetAlternateCommands(false);
        SelectedCommand=0;
    }
    else { TargetLabel=FText::GetEmpty(); TargetEnemy.Reset(); }
    Refresh();
}

void UReditusBattleHUDWidget::SetTargetedEnemy(AActor* Enemy)
{
    FText Name;
    if (IsValid(Enemy))
    {
        if (const FTextProperty* Property = FindFProperty<FTextProperty>(Enemy->GetClass(),TEXT("title")))
            Name = Property->GetPropertyValue_InContainer(Enemy);
    }
    TargetEnemy=Enemy;
    TargetLabel=Name;
    RefreshTargetDisplay();
}

void UReditusBattleHUDWidget::SetTargetLabel(FText Label)
{
    TargetLabel = Label;
    TargetEnemy.Reset();
    RefreshTargetDisplay();
}

void UReditusBattleHUDWidget::ClearTargetLabel() { SetTargetLabel(FText::GetEmpty()); }

UImage* UReditusBattleHUDWidget::MakeEnemyGlyph(int32 Glyph,float Size)
{
    UImage* Image=WidgetTree->ConstructWidget<UImage>();
    if (EnemyGlyphBrushes.IsValidIndex(Glyph))
    {
        FSlateBrush Brush=EnemyGlyphBrushes[Glyph];
        Brush.ImageSize=FVector2D(Size,Size);
        Image->SetBrush(Brush);
    }
    return Image;
}

void UReditusBattleHUDWidget::SetEnemyStatusViews(const TArray<FReditusEnemyHUDView>& Views)
{
    EnemyStatusViews=Views;
    if (!EnemyBadgeCanvas) return;
    const float TargetIconSize=23.f*(FMath::IsFinite(EnemyTargetIconScale) ? FMath::Clamp(EnemyTargetIconScale,.1f,10.f) : 3.f);
    for (auto It=EnemyBadges.CreateIterator(); It; ++It)
        if (!It.Key().IsValid() || !Views.ContainsByPredicate([&It](const FReditusEnemyHUDView& View){return View.Unit==It.Key().Get();}))
        {
            It.Value().Stack->RemoveFromParent();
            It.RemoveCurrent();
        }
    for (const FReditusEnemyHUDView& View:Views)
    {
        if (!IsValid(View.Unit)) continue;
        FEnemyBadge& Badge=EnemyBadges.FindOrAdd(TWeakObjectPtr<AActor>(View.Unit));
        if (!Badge.Stack)
        {
            Badge.Stack=WidgetTree->ConstructWidget<UVerticalBox>();
            Badge.Stack->SetVisibility(ESlateVisibility::Collapsed);
            Badge.Diamond=MakeEnemyGlyph(19,TargetIconSize);
            Badge.Stack->AddChildToVerticalBox(Badge.Diamond)->SetHorizontalAlignment(HAlign_Center);
            Badge.Strip=WidgetTree->ConstructWidget<UHorizontalBox>();
            Badge.Frame=MakeFrame(Badge.Strip,FMargin(6.f,3.f));
            Badge.Stack->AddChildToVerticalBox(Badge.Frame);
            Badge.Notch=MakeEnemyGlyph(21,15.f);
            UVerticalBoxSlot* Notch=Badge.Stack->AddChildToVerticalBox(Badge.Notch);
            Notch->SetHorizontalAlignment(HAlign_Center);
            Notch->SetPadding(FMargin(0.f,-3.f,0.f,-6.f));
            UCanvasPanelSlot* BadgeSlot=EnemyBadgeCanvas->AddChildToCanvas(Badge.Stack);
            BadgeSlot->SetAutoSize(true);
            BadgeSlot->SetAlignment(FVector2D(.5f,1.f));
        }
        const bool bSelected=View.bTargeted;
        TArray<uint8> Icons;
        for (const FReditusEnemyHUDEffect& Effect : View.Effects)
        {
            if (const FEnemyEffectArtwork* Artwork = FindEnemyEffectArtwork(Effect.Kind))
            {
                Icons.Add(Artwork->GlyphIndex);
            }
        }
        const bool bHasStrip=View.MaxStamina>0 || Icons.Num()>0;
        const FVector2D TargetIconDimensions(TargetIconSize,TargetIconSize);
        if (Badge.Diamond->Brush.ImageSize!=TargetIconDimensions)
        {
            FSlateBrush TargetBrush=Badge.Diamond->Brush;
            TargetBrush.ImageSize=TargetIconDimensions;
            Badge.Diamond->SetBrush(TargetBrush);
        }
        Badge.Diamond->SetVisibility(bSelected ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Badge.Frame->SetVisibility(bHasStrip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Badge.Notch->SetVisibility(bHasStrip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Badge.Frame->SetBrush(bSelected ? GoldFrameBrush : SilverFrameBrush);
        CastChecked<UCanvasPanelSlot>(Badge.Stack->Slot)->SetZOrder(bSelected ? 1 : 0);
        if (EnemyGlyphBrushes.IsValidIndex(21))
        {
            FSlateBrush Notch=EnemyGlyphBrushes[bSelected ? 20 : 21];
            Notch.ImageSize=FVector2D(15.f,15.f);
            Badge.Notch->SetBrush(Notch);
        }

        if (Badge.Stamina==View.Stamina && Badge.MaxStamina==View.MaxStamina && Badge.Icons==Icons) continue;
        Badge.Stamina=View.Stamina;
        Badge.MaxStamina=View.MaxStamina;
        Badge.Icons=MoveTemp(Icons);
        Badge.Strip->ClearChildren();
        const auto Add=[&Badge](UWidget* Child,float Right=2.f)
        {
            auto* EntrySlot=Badge.Strip->AddChildToHorizontalBox(Child);
            EntrySlot->SetVerticalAlignment(VAlign_Center);
            EntrySlot->SetPadding(FMargin(0.f,0.f,Right,0.f));
        };
        if (View.MaxStamina>6)
        {
            UProgressBar* Gauge=WidgetTree->ConstructWidget<UProgressBar>();
            FProgressBarStyle Style;
            Style.BackgroundImage=GaugeBackgroundBrush;
            Style.FillImage=GaugeFillBrush;
            Gauge->WidgetStyle=Style;
            Gauge->SetFillColorAndOpacity(Gold);
            Gauge->SetPercent(static_cast<float>(View.Stamina)/View.MaxStamina);
            USizeBox* Box=WidgetTree->ConstructWidget<USizeBox>();
            Box->SetWidthOverride(34.f); Box->SetHeightOverride(8.f); Box->AddChild(Gauge);
            Add(Box,4.f);
            Add(MakeText(FText::FromString(FString::Printf(TEXT("%d/%d"),View.Stamina,View.MaxStamina)),12));
        }
        else for (int32 Pip=0; Pip<View.MaxStamina; ++Pip)
            Add(MakeEnemyGlyph(Pip<View.Stamina ? 17 : 18,14.f));
        if (Badge.Icons.Num()>0 && View.MaxStamina>0)
        {
            UImage* Divider=WidgetTree->ConstructWidget<UImage>();
            FSlateColorBrush Brush(FLinearColor(.46f,.36f,.20f,1.f));
            Brush.ImageSize=FVector2D(1.f,12.f);
            Divider->SetBrush(Brush);
            Add(Divider,5.f);
        }
        for (int32 I=0; I<FMath::Min(3,Badge.Icons.Num()); ++I)
            Add(MakeEnemyGlyph(Badge.Icons[I],16.f));
        if (Badge.Icons.Num()>3)
            Add(MakeText(FText::FromString(FString::Printf(TEXT("+%d"),Badge.Icons.Num()-3)),12),0.f);
    }
    RefreshTargetDisplay();
}

void UReditusBattleHUDWidget::RefreshTargetDisplay()
{
    if (!TargetFrame || !TargetName || !TargetDetails || !TargetConfirm.Button) return;
    const bool bShow=bTargetSelectionActive && !IsMenuOpen();
    TargetFrame->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    if (!bShow) return;
    TargetName->SetText(TargetLabel.IsEmpty() ? NSLOCTEXT("ReditusHUD","SelectTarget","SELECT TARGET") : TargetLabel);
    TargetConfirm.Button->SetIsEnabled(CanExecuteCommand(EReditusHUDCommand::Attack));
    const auto* View=EnemyStatusViews.FindByPredicate([this](const FReditusEnemyHUDView& Data){return Data.Unit==TargetEnemy.Get();});
    if (!View)
    {
        DisplayedEnemyDetails.Reset();
        TargetDetails->ClearChildren();
        return;
    }
    if (DisplayedEnemyDetails.Get()==View->Unit && DisplayedEnemyStamina==View->Stamina &&
        DisplayedEnemyMaxStamina==View->MaxStamina && DisplayedEnemyEffects==View->Effects) return;
    DisplayedEnemyDetails=View->Unit;
    DisplayedEnemyStamina=View->Stamina;
    DisplayedEnemyMaxStamina=View->MaxStamina;
    DisplayedEnemyEffects=View->Effects;
    TargetDetails->ClearChildren();
    UImage* Rule=WidgetTree->ConstructWidget<UImage>();
    FSlateColorBrush GoldRule(FLinearColor(.7f,.48f,.20f,1.f));
    GoldRule.ImageSize=FVector2D(1.f,1.f);
    Rule->SetBrush(GoldRule);
    TargetDetails->AddChildToVerticalBox(Rule)->SetPadding(FMargin(0.f,5.f,0.f,6.f));
    if (View->MaxStamina>0)
        TargetDetails->AddChildToVerticalBox(MakeText(FText::Format(NSLOCTEXT("ReditusHUD","EnemyStamina","STAMINA   {0} / {1}"),
            FText::AsNumber(View->Stamina),FText::AsNumber(View->MaxStamina)),17));
    for (const auto& Effect:View->Effects)
    {
        const FEnemyEffectArtwork* Artwork = FindEnemyEffectArtwork(Effect.Kind);
        if (!Artwork) continue;
        UHorizontalBox* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
        auto* Icon=Row->AddChildToHorizontalBox(MakeEnemyGlyph(Artwork->GlyphIndex,16.f));
        Icon->SetPadding(FMargin(0.f,0.f,7.f,0.f));
        Icon->SetVerticalAlignment(VAlign_Center);
        FText Name=FText::FromString(Artwork->Label);
        if (Effect.Turns>0)
            Name=FText::Format(Effect.Turns==1 ? NSLOCTEXT("ReditusHUD","EnemyEffectTurn","{0}   {1} TURN") :
                NSLOCTEXT("ReditusHUD","EnemyEffectTurns","{0}   {1} TURNS"),Name,FText::AsNumber(Effect.Turns));
        Row->AddChildToHorizontalBox(MakeText(Name,17))->SetVerticalAlignment(VAlign_Center);
        TargetDetails->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.f,3.f,0.f,0.f));
    }
}

void UReditusBattleHUDWidget::UpdateEnemyBadgePositions(const FGeometry& Geometry)
{
    if (!GetOwningPlayer() || EnemyBadges.Num()==0) return;
    const FVector2D Size=Geometry.GetLocalSize();
    const auto Project=[this](const FVector& World,FVector2D& Point)
    {
        return UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),World,Point,true) &&
            FMath::IsFinite(Point.X) && FMath::IsFinite(Point.Y);
    };
    for (const auto& View:EnemyStatusViews)
    {
        FEnemyBadge* Badge=EnemyBadges.Find(TWeakObjectPtr<AActor>(View.Unit));
        if (!Badge) continue;
        FVector2D Point=FVector2D::ZeroVector;
        bool bProjected=false;
        if (IsValid(View.Unit) && !View.Unit->IsHidden())
        {
            const FBox Bounds=IsValid(View.Sprite) ? View.Sprite->Bounds.GetBox() : FBox(ForceInit);
            if (Bounds.IsValid)
            {
                bProjected=Project(Bounds.GetCenter(),Point);
                // A sprite crossing the camera plane has no reliable screen edge.
                for (int32 Corner=0; bProjected && Corner<8; ++Corner)
                {
                    const FVector World(Corner&1 ? Bounds.Max.X : Bounds.Min.X,
                        Corner&2 ? Bounds.Max.Y : Bounds.Min.Y, Corner&4 ? Bounds.Max.Z : Bounds.Min.Z);
                    FVector2D Edge;
                    bProjected=Project(World,Edge);
                    if (bProjected) Point.Y=FMath::Min(Point.Y,Edge.Y);
                }
            }
            else if (IsValid(View.FallbackAnchor))
                bProjected=Project(View.FallbackAnchor->GetComponentLocation()+FVector(0.f,0.f,28.f),Point);
        }
        Point.Y-=FMath::Max(0.f,EnemyBadgeGap);
        const float Headroom=FMath::Max(24.f,Badge->Stack->GetDesiredSize().Y);
        const bool bOnScreen=bProjected && Point.X>0.f && Point.X<Size.X && Point.Y>=Headroom && Point.Y<Size.Y;
        Badge->Stack->SetVisibility(bOnScreen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (bOnScreen) CastChecked<UCanvasPanelSlot>(Badge->Stack->Slot)->SetPosition(Point);
    }
}

void UReditusBattleHUDWidget::SetOverdriveWarning(const FText& Label)
{
    if (!OverdriveWarningFrame || !OverdriveWarningText) return;
    if (!OverdriveWarningText->GetText().EqualTo(Label)) OverdriveWarningText->SetText(Label);
    OverdriveWarningFrame->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UReditusBattleHUDWidget::SetActionAnnouncement(FText Label,const FSlateBrush& ElementIcon,bool bVisible)
{
    ActionLabel=Label;
    ActionElementBrush=ElementIcon;
    bActionVisible=bVisible && !Label.IsEmpty();
    APlayerController* Player = GetOwningPlayer();
    const bool bShowOdinCharge = bCaptureBattleInput && !bInputSuspended &&
        PendingOdinSkill(Player) && HasOdinChargeEvents(Player);
    const bool bChargeUsesXbox = InputDevice == EReditusHUDInputDevice::Xbox;
    const FKey OdinPromptKey = bChargeUsesXbox ? EKeys::Gamepad_FaceButton_Right : EKeys::E;
    UTexture2D* OdinChargeTexture = bShowOdinCharge ? GlyphTextures.FindRef(OdinPromptKey.GetFName()) : nullptr;
    const bool bShowChargeGlyph = OdinChargeGlyph && OdinChargeTail && IsValid(OdinChargeTexture);
    const ESlateVisibility ChargeGlyphVisibility = bShowChargeGlyph
        ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed;

    if (OdinChargeGlyph)
    {
        if (bShowChargeGlyph && OdinChargeGlyph->Brush.GetResourceObject() != OdinChargeTexture)
        {
            FSlateBrush ChargeBrush;
            ChargeBrush.SetResourceObject(OdinChargeTexture);
            ChargeBrush.DrawAs = ESlateBrushDrawType::Image;
            const float Aspect = static_cast<float>(OdinChargeTexture->GetSizeX()) /
                FMath::Max(1, OdinChargeTexture->GetSizeY());
            ChargeBrush.ImageSize = FVector2D(28.f * Aspect, 28.f);
            OdinChargeGlyph->SetBrush(ChargeBrush);
        }
        OdinChargeGlyph->SetVisibility(ChargeGlyphVisibility);
    }
    if (OdinChargeTail)
    {
        OdinChargeTail->SetVisibility(ChargeGlyphVisibility);
    }

    FText OdinChargeAnnouncementText = ActionLabel;
    if (bShowChargeGlyph)
    {
        OdinChargeAnnouncementText = NSLOCTEXT("ReditusHUD", "OdinChargeLead", "HOLD");
    }
    else if (bShowOdinCharge)
    {
        OdinChargeAnnouncementText = bChargeUsesXbox
            ? NSLOCTEXT("ReditusHUD", "OdinChargeGamepad", "HOLD B TO CHARGE")
            : NSLOCTEXT("ReditusHUD", "OdinChargeKeyboard", "HOLD E TO CHARGE");
    }
    if (ActionName)
    {
        ActionName->SetText(OdinChargeAnnouncementText);
    }
    if (ActionElement) ActionElement->SetBrush(ActionElementBrush);
    if (ActionElementBox) ActionElementBox->SetVisibility(ActionElementBrush.GetResourceObject() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (ActionFrame) ActionFrame->SetVisibility(bActionVisible || bShowOdinCharge ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UReditusBattleHUDWidget::ClearActionAnnouncement()
{
    SetActionAnnouncement(FText::GetEmpty(),FSlateBrush(),false);
}

void UReditusBattleHUDWidget::SetDisplayedBattleSpeed(float Multiplier)
{
    DisplayedSpeed = FMath::IsFinite(Multiplier) && Multiplier > 0.f ? Multiplier : 1.f;
    if (SpeedText) SpeedText->SetText(FText::Format(NSLOCTEXT("ReditusHUD","Speed","BATTLE SPEED {0}x"),FText::AsNumber(DisplayedSpeed)));
}

void UReditusBattleHUDWidget::SetInputDevice(EReditusHUDInputDevice Device)
{
    if (InputDevice == Device) return;
    InputDevice = Device;
    Refresh();
    OnInputDeviceChanged.Broadcast(Device);
}

void UReditusBattleHUDWidget::ObserveKey(const FKey& Key)
{
    if (bAutomaticGlyphSwitching) SetInputDevice(Key.IsGamepadKey() ? EReditusHUDInputDevice::Xbox : EReditusHUDInputDevice::KeyboardMouse);
}

void UReditusBattleHUDWidget::ObserveMouseMovement(float DistanceSquared)
{
    if (bAutomaticGlyphSwitching && DistanceSquared > 4.f) SetInputDevice(EReditusHUDInputDevice::KeyboardMouse);
}

FText UReditusBattleHUDWidget::CommandLabel(EReditusHUDCommand Command)
{
    switch (Command)
    {
    case EReditusHUDCommand::Attack: return Text(TEXT("ATTACK"));
    case EReditusHUDCommand::Tech: return Text(TEXT("SKILL"));
    case EReditusHUDCommand::Items: return Text(TEXT("ITEM"));
    case EReditusHUDCommand::Defend: return Text(TEXT("DEFEND"));
    case EReditusHUDCommand::Overdrive: return Text(TEXT("OVERDRIVE"));
    case EReditusHUDCommand::Hack: return Text(TEXT("HACK"));
    case EReditusHUDCommand::ChangeParty: return Text(TEXT("CHANGE"));
    case EReditusHUDCommand::Run: return Text(TEXT("RUN"));
    case EReditusHUDCommand::ReadyAlly: return Text(TEXT("READY ALLY"));
    case EReditusHUDCommand::ToggleAlternate: return Text(TEXT("MORE"));
    default: return FText::GetEmpty();
    }
}

bool UReditusBattleHUDWidget::MatchesAction(FName Action, const FKey& Key) const
{
    TArray<FInputActionKeyMapping> Mappings;
    if (const APlayerController* PC=GetOwningPlayer())
        if (PC->PlayerInput) Mappings=PC->PlayerInput->GetKeysForAction(Action);
    if (Mappings.Num()==0) GetDefault<UInputSettings>()->GetActionMappingByName(Action,Mappings);
    return Mappings.ContainsByPredicate([Key](const FInputActionKeyMapping& Mapping) { return Mapping.Key == Key; });
}

FKey UReditusBattleHUDWidget::KeyForAction(FName Action) const
{
    TArray<FInputActionKeyMapping> Mappings;
    if (const APlayerController* PC=GetOwningPlayer())
        if (PC->PlayerInput) Mappings=PC->PlayerInput->GetKeysForAction(Action);
    if (Mappings.Num()==0) GetDefault<UInputSettings>()->GetActionMappingByName(Action,Mappings);
    for (const FInputActionKeyMapping& Mapping : Mappings)
        if (Mapping.Key.IsGamepadKey() == (InputDevice == EReditusHUDInputDevice::Xbox)) return Mapping.Key;
    return FKey();
}

FKey UReditusBattleHUDWidget::KeyForCommand(EReditusHUDCommand Command) const
{
    const bool Gamepad=InputDevice==EReditusHUDInputDevice::Xbox;
    if (bTargetSelectionActive && Command==EReditusHUDCommand::Attack)
        return Gamepad ? GamepadKeys.Bottom : KeyboardConfirmKey;
    if (Gamepad)
    {
        for (int32 I=0; I<8; ++I) if (CommandOrder[I]==Command)
        {
            const FKey Faces[] = {GamepadKeys.Bottom,GamepadKeys.Left,GamepadKeys.Right,GamepadKeys.Top};
            return Faces[I%4];
        }
    }
    else if (bAlternateCommands)
    {
        for (int32 I=4; I<8; ++I) if (CommandOrder[I]==Command)
            if (const FKey* Key=KeyboardShortcuts.Find(CommandOrder[I%4])) return *Key;
    }
    switch (Command)
    {
    case EReditusHUDCommand::IncreaseAmp: return Gamepad ? GamepadKeys.IncreaseAmp : KeyForAction(InputActions.IncreaseAmp);
    case EReditusHUDCommand::DecreaseAmp: return Gamepad ? GamepadKeys.DecreaseAmp : KeyForAction(InputActions.DecreaseAmp);
    case EReditusHUDCommand::Block: return Gamepad ? GamepadKeys.Block : KeyboardBlockKey;
    case EReditusHUDCommand::CycleBattleSpeed: return KeyForAction(InputActions.Speed);
    case EReditusHUDCommand::Cancel: return Gamepad ? GamepadBackKey : KeyboardBackKey;
    case EReditusHUDCommand::ToggleAlternate: return Gamepad ? GamepadKeys.More : KeyboardMoreKey;
    case EReditusHUDCommand::SelectMenuEntry: return Gamepad ? GamepadKeys.Bottom : KeyboardConfirmKey;
    case EReditusHUDCommand::Overdrive:
        if (Gamepad) return GamepadKeys.Overdrive;
        break;
    default: break;
    }
    if (const FKey* Key=KeyboardShortcuts.Find(Command)) return *Key;
    return FKey();
}

bool UReditusBattleHUDWidget::RouteGameplayInput(FName Action, FKey Key)
{
    if (GameplayInputRouter.IsBound() && GameplayInputRouter.Execute(Action,Key)) return true;
    if (!OnGameplayInputRequested.IsBound()) return false;
    OnGameplayInputRequested.Broadcast(Action,Key);
    return true;
}

bool UReditusBattleHUDWidget::IsRunBlocked() const
{
    return !bAllowRun || (IsValid(EscapePresenter) ? EscapePresenter->IsRunBlocked()
        : ReditusHackTargeting::HasFlag(GetOwningPlayer(),TEXT("Can'tFlee")));
}

bool UReditusBattleHUDWidget::CanExecuteCommand(EReditusHUDCommand Command) const
{
    return CanSelectCommand(Command) && (Command!=EReditusHUDCommand::Run || !IsRunBlocked());
}

// A ready character can select Run to learn why escape is unavailable.
bool UReditusBattleHUDWidget::CanSelectCommand(EReditusHUDCommand Command) const
{
    if (bInputSuspended || UGameplayStatics::IsGamePaused(this) ||
        ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return false;
    if (Command==EReditusHUDCommand::CycleBattleSpeed) return true;
    if (EscapePresenter && EscapePresenter->IsEscapeInputLocked()) return false;
    if (Command==EReditusHUDCommand::Block) return IsValid(GetOwningPlayer());
    if (Command==EReditusHUDCommand::Cancel) return IsMenuOpen() || (bTargetSelectionActive && IsValid(GetSelectedUnit()));
    if (Command==EReditusHUDCommand::ToggleAlternate) return bCommandsEnabled && !IsMenuOpen();
    const FReditusBattleHUDUnit* Data=Selected();
    if (bTargetSelectionActive && !IsMenuOpen())
        return Command==EReditusHUDCommand::Attack && Data && IsValid(Data->Unit) && Data->HP>0.f && Data->bCanAct;
    const bool Allowed=Data && !Data->bQueued && ReditusHUDPolicy::CanCommand(IsValid(Data->Unit),Data->HP,Data->bCanAct,Data->bReadyForCommands,bCommandsEnabled);
    if (!Allowed) return false;
    if (bCampHackGuide && Command!=EReditusHUDCommand::Hack && Command!=EReditusHUDCommand::ChangeParty
        && Command!=EReditusHUDCommand::ReadyAlly && Command!=EReditusHUDCommand::Items) return false;
    if (IsMenuOpen() && Command!=EReditusHUDCommand::IncreaseAmp && Command!=EReditusHUDCommand::DecreaseAmp) return false;
    switch (Command)
    {
    case EReditusHUDCommand::Overdrive: return ReditusHUDPolicy::CanOverdrive(Allowed,Data->bCanOverdrive,Data->bOverdriveEntered);
    case EReditusHUDCommand::Hack: return Data->bCanHack;
    case EReditusHUDCommand::ChangeParty: return bAllowPartyChanges;
    case EReditusHUDCommand::IncreaseAmp: return Data->CommittedAmp<Data->TotalAmp;
    case EReditusHUDCommand::DecreaseAmp: return Data->CommittedAmp>0;
    case EReditusHUDCommand::ReadyAlly:
    {
        int32 Count=0;
        for (const FReditusBattleHUDUnit& Entry : Party)
            if (IsValid(Entry.Unit) && Entry.HP>0.f && Entry.bCanAct && Entry.bReadyForCommands && !Entry.bQueued) ++Count;
        return Count>1;
    }
    default: return true;
    }
}

bool UReditusBattleHUDWidget::RequestCommand(EReditusHUDCommand Command)
{
    if (!CanSelectCommand(Command))
    {
        LastInputStatus=FString::Printf(TEXT("Unavailable: %s; commands=%d owner=%s"),*CommandLabel(Command).ToString(),bCommandsEnabled,*GetNameSafe(GetSelectedUnit()));
        if (bLogInput) UE_LOG(LogTemp,Log,TEXT("Battle HUD: %s"),*LastInputStatus);
        return false;
    }
    if (Command==EReditusHUDCommand::Run && IsRunBlocked())
    {
        const FText Message=NSLOCTEXT("ReditusHUD","RunBlocked","You can't flee from this battle.");
        LastInputStatus=Message.ToString();
        // Interrupt ordinary notices immediately, then resume them. Repeated
        // selections refresh this one message without filling the queue.
        if (NoticeRemaining>0.f && !CurrentBattleNotice.EqualTo(Message))
            NoticeQueue.Insert(FNotice{CurrentBattleNotice,NoticeRemaining},0);
        DisplayBattleNotice(Message,2.f);
        return true; // Consume the input before the presenter or Blueprint can start Run.
    }
    if (bTargetSelectionActive && Command==EReditusHUDCommand::Attack && !IsMenuOpen())
    {
        AActor* ConfirmingUnit=GetSelectedUnit();
        const bool Routed=RouteGameplayInput(TEXT("MenuConfirm"),KeyForCommand(Command));
        LastInputStatus=FString::Printf(TEXT("Target confirm %s on %s"),Routed ? TEXT("dispatched") : TEXT("has no route"),*GetNameSafe(ConfirmingUnit));
        if (bLogInput) UE_LOG(LogTemp,Log,TEXT("Battle HUD: %s"),*LastInputStatus);
        return Routed;
    }
    if (Command==EReditusHUDCommand::ToggleAlternate) { SetAlternateCommands(!bAlternateCommands); return true; }
    if (Command==EReditusHUDCommand::ReadyAlly)
    {
        if (!ReadyUnitSwitchAction.IsNone() && RouteGameplayInput(ReadyUnitSwitchAction,KeyForCommand(Command))) return true;
        return CycleReadyAlly();
    }
    for (int32 I=0; I<Buttons.Num(); ++I)
        if (Buttons[I].Command==Command && (I>=4)==bAlternateCommands) SelectedCommand=I;
    if (Command == EReditusHUDCommand::Cancel && IsMenuOpen()) { CancelListMenu(); return true; }
    FName Action;
    if (Command == EReditusHUDCommand::Block) Action = InputActions.Block;
    else if (Command == EReditusHUDCommand::IncreaseAmp) Action = InputActions.IncreaseAmp;
    else if (Command == EReditusHUDCommand::DecreaseAmp) Action = InputActions.DecreaseAmp;
    else if (Command == EReditusHUDCommand::ChangeParty) Action = InputActions.ChangeParty;
    else if (Command == EReditusHUDCommand::CycleBattleSpeed) Action = InputActions.Speed;
    else if (Command == EReditusHUDCommand::Cancel) Action = TEXT("MenuCancel");
    if (!Action.IsNone() && RouteGameplayInput(Action,KeyForCommand(Command))) return true;
    bool Routed = CommandRouter.IsBound() && CommandRouter.Execute(GetSelectedUnit(),Command);
    if (!Routed && OnCommandRequested.IsBound())
    {
        OnCommandRequested.Broadcast(GetSelectedUnit(),Command);
        Routed = true;
    }
    LastInputStatus=FString::Printf(TEXT("%s: %s (%s)"),Routed ? TEXT("Dispatched") : TEXT("No route"),*CommandLabel(Command).ToString(),*GetNameSafe(GetSelectedUnit()));
    if (bLogInput) UE_LOG(LogTemp,Log,TEXT("Battle HUD: %s"),*LastInputStatus);
    if (Routed && Command==EReditusHUDCommand::Attack) PlayConfirmCue();
    return Routed;
}

void UReditusBattleHUDWidget::HandleButton(EReditusHUDCommand Command, int32 Index)
{
    if (Command == EReditusHUDCommand::SelectPartyCard)
    {
        if (Party.IsValidIndex(Index)) SelectReadyUnit(Party[Index].Unit);
    }
    else if (Command == EReditusHUDCommand::SelectMenuEntry)
    {
        const int32 EntryIndex = Index;
        if (CanChooseMenuEntry() && MenuEntries.IsValidIndex(EntryIndex))
        {
            SelectedMenuIndex = EntryIndex;
            if (MenuEntries[EntryIndex].bEnabled) OnMenuEntryChosen.Broadcast(GetSelectedUnit(),MenuEntries[EntryIndex].ID);
            else RefreshMenu();
        }
    }
    else RequestCommand(Command);
    if (bCommandsEnabled && !HostedMenu) FocusCommands();
}

void UReditusBattleHUDWidget::HandleHover(EReditusHUDCommand Command, int32 Index)
{
    if (Command == EReditusHUDCommand::SelectMenuEntry && bListOpen)
    {
        const int32 Entry = Index;
        if (MenuEntries.IsValidIndex(Entry)) SelectedMenuIndex = Entry;
        RefreshMenu();
        RefreshGlyphs();
    }
    else
    {
        for (int32 I=0; I<Buttons.Num(); ++I) if (Buttons[I].Command == Command) SelectedCommand = I;
        Refresh();
    }
}

void UReditusBattleHUDWidget::SetAlternateCommands(bool bEnabled)
{
    const bool Next=bEnabled && bCommandsEnabled && !IsMenuOpen();
    if (bAlternateCommands==Next) return;
    bAlternateCommands=Next;
    SelectedCommand=SelectedCommand%4+(Next ? 4 : 0);
    if (Next && bCampHackGuide && CanExecuteCommand(EReditusHUDCommand::Hack))
        for (int32 Index=4; Index<Buttons.Num(); ++Index)
            if (Buttons[Index].Command==EReditusHUDCommand::Hack) { SelectedCommand=Index; break; }
    Refresh();
}

void UReditusBattleHUDWidget::MoveCommandSelection(int32 Horizontal,int32 Vertical)
{
    const int32 PreviousCommand=SelectedCommand;
    const int32 Offset=bAlternateCommands ? 4 : 0;
    bool Enabled[4];
    for (int32 I=0; I<4; ++I) Enabled[I]=CanSelectCommand(CommandOrder[Offset+I]);
    SelectedCommand=Offset+ReditusHUDInputPolicy::CrossMove(SelectedCommand%4,Horizontal,Vertical,Enabled);
    if (PreviousCommand!=SelectedCommand) PlayNavigationCue();
    Refresh();
}

bool UReditusBattleHUDWidget::CycleReadyAlly()
{
    if (!CanExecuteCommand(EReditusHUDCommand::ReadyAlly)) return false;
    if (ReadyUnitOrder.Num()>0)
    {
        const int32 Current=ReadyUnitOrder.IndexOfByPredicate([this](const TWeakObjectPtr<AActor>& Entry)
        { return Entry.Get()==GetSelectedUnit(); });
        for (int32 Step=1; Step<=ReadyUnitOrder.Num(); ++Step)
        {
            const int32 Index=ReditusHUDInputPolicy::Wrap(Current+Step,ReadyUnitOrder.Num());
            AActor* Candidate=ReadyUnitOrder[Index].Get();
            if (Candidate!=GetSelectedUnit() && SelectReadyUnit(Candidate)) return true;
        }
        return false;
    }
    // Explicit snapshots without an ATB component retain their supplied order.
    for (int32 Step=1; Step<=Party.Num(); ++Step)
    {
        const int32 Index=ReditusHUDInputPolicy::Wrap(SelectedIndex+Step,Party.Num());
        if (Index!=SelectedIndex && Party[Index].bCanAct && !Party[Index].bQueued && SelectReadyUnit(Party[Index].Unit)) return true;
    }
    return false;
}

bool UReditusBattleHUDWidget::CanChooseMenuEntry() const
{
    if (bInputSuspended || UGameplayStatics::IsGamePaused(this) ||
        ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return false;
    const FReditusBattleHUDUnit* Data=Selected();
    return Data && Data->Unit==MenuOwner && ReditusHUDPolicy::CanCommand(IsValid(Data->Unit),Data->HP,
        Data->bCanAct,Data->bReadyForCommands,bCommandsEnabled);
}

void UReditusBattleHUDWidget::MoveMenuSelection(int32 Horizontal,int32 Vertical)
{
    const int32 PreviousEntry=SelectedMenuIndex;
    SelectedMenuIndex=ReditusHUDInputPolicy::ListMove(SelectedMenuIndex,Horizontal,Vertical,MenuEntries.Num());
    if (PreviousEntry!=SelectedMenuIndex) PlayNavigationCue();
    RefreshMenu();
    RefreshGlyphs();
    RevealMenuSelection();
}

void UReditusBattleHUDWidget::ChangeMenuPage(int32 Direction)
{
    const int32 PreviousEntry=SelectedMenuIndex;
    SelectedMenuIndex=ReditusHUDInputPolicy::PageMove(SelectedMenuIndex,Direction,MenuEntries.Num(),MenuRows);
    if (PreviousEntry!=SelectedMenuIndex) PlayNavigationCue();
    RefreshMenu();
    RefreshGlyphs();
    RevealMenuSelection();
}

void UReditusBattleHUDWidget::PlayNavigationCue()
{
    if (!bPlayNavigationSound || NavigationSoundVolume<=0.f || bInputSuspended || !GetWorld() || !GetWorld()->IsGameWorld() ||
        UGameplayStatics::IsGamePaused(this) || !GetOwningPlayer() || !GetOwningPlayer()->IsLocalController()) return;
    if (!NavigationSound) NavigationSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Sounds/JrpgBlueprintSounds/CUE_MenuNavigation.CUE_MenuNavigation"));
    if (NavigationSound) UGameplayStatics::PlaySound2D(this,NavigationSound,FMath::Clamp(NavigationSoundVolume,0.f,1.f));
}

void UReditusBattleHUDWidget::PlayTurnReadyCue()
{
    if (!bPlayTurnReadySound || TurnReadySoundVolume<=0.f || bInputSuspended || !GetWorld() || !GetWorld()->IsGameWorld() ||
        UGameplayStatics::IsGamePaused(this) || !GetOwningPlayer() || !GetOwningPlayer()->IsLocalController()) return;
    if (!TurnReadySound)
    {
        if (!NavigationSound) NavigationSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Sounds/JrpgBlueprintSounds/CUE_MenuNavigation.CUE_MenuNavigation"));
        TurnReadySound=NavigationSound;
    }
    if (TurnReadySound) UGameplayStatics::PlaySound2D(this,TurnReadySound,FMath::Clamp(TurnReadySoundVolume,0.f,1.f));
}

void UReditusBattleHUDWidget::PlayConfirmCue()
{
    if (!bPlayConfirmSound || ConfirmSoundVolume<=0.f || bInputSuspended || !GetWorld() || !GetWorld()->IsGameWorld() ||
        UGameplayStatics::IsGamePaused(this) || !GetOwningPlayer() || !GetOwningPlayer()->IsLocalController()) return;
    if (!ConfirmSound) ConfirmSound=LoadObject<USoundBase>(nullptr,TEXT("/Game/Sounds/JrpgBlueprintSounds/CUE_Confirm.CUE_Confirm"));
    if (ConfirmSound) UGameplayStatics::PlaySound2D(this,ConfirmSound,FMath::Clamp(ConfirmSoundVolume,0.f,1.f));
}

bool UReditusBattleHUDWidget::ChooseSelectedMenuEntry()
{
    if (!CanChooseMenuEntry() || !MenuEntries.IsValidIndex(SelectedMenuIndex) || !MenuEntries[SelectedMenuIndex].bEnabled) return false;
    const FName ID=MenuEntries[SelectedMenuIndex].ID;
    OnMenuEntryChosen.Broadcast(GetSelectedUnit(),ID);
    return true;
}

void UReditusBattleHUDWidget::ShowListMenu(FText Title, const TArray<FReditusBattleHUDMenuEntry>& Entries)
{
    if (HostedMenu) SetHostedMenu(nullptr);
    MenuTitle = Title;
    MenuStatus=FText::GetEmpty();
    MenuEntries = Entries;
    SelectedMenuIndex = MenuEntries.IndexOfByPredicate([](const FReditusBattleHUDMenuEntry& Entry){return Entry.bEnabled;});
    if (SelectedMenuIndex==INDEX_NONE && MenuEntries.Num()>0) SelectedMenuIndex=0;
    MenuOwner=GetSelectedUnit();
    bListOpen = true;
    if (EntryScroll) EntryScroll->SetScrollOffset(0.f);
    SetAlternateCommands(false);
    Refresh();
    RevealMenuSelection();
    FocusCommands();
}

void UReditusBattleHUDWidget::ShowListStatus(FText Title,FText Message)
{
    ShowListMenu(Title,TArray<FReditusBattleHUDMenuEntry>());
    MenuStatus=Message;
    RefreshMenu();
}

void UReditusBattleHUDWidget::CloseListMenu()
{
    bListOpen = false;
    MenuEntries.Reset();
    MenuStatus=FText::GetEmpty();
    SelectedMenuIndex = INDEX_NONE;
    MenuOwner=nullptr;
    if (HostedMenu) { HostedMenu->RemoveFromParent(); HostedMenu=nullptr; }
    SetAlternateCommands(PressedKeys.Contains(GamepadKeys.More) || PressedKeys.Contains(KeyboardMoreKey));
    Refresh();
}

void UReditusBattleHUDWidget::UpdateListEntries(const TArray<FReditusBattleHUDMenuEntry>& Entries)
{
    if (!bListOpen) return;
    const FName Previous=MenuEntries.IsValidIndex(SelectedMenuIndex) ? MenuEntries[SelectedMenuIndex].ID : NAME_None;
    const int32 OldIndex=SelectedMenuIndex;
    const bool CountChanged=MenuEntries.Num()!=Entries.Num();
    MenuEntries=Entries;
    MenuStatus=FText::GetEmpty();
    SelectedMenuIndex=MenuEntries.IndexOfByPredicate([Previous](const FReditusBattleHUDMenuEntry& Entry) { return Entry.ID==Previous; });
    if (SelectedMenuIndex==INDEX_NONE && MenuEntries.Num()>0) SelectedMenuIndex=FMath::Clamp(OldIndex,0,MenuEntries.Num()-1);
    RefreshMenu();
    RefreshGlyphs();
    if (CountChanged || OldIndex!=SelectedMenuIndex) RevealMenuSelection();
}

void UReditusBattleHUDWidget::CancelListMenu()
{
    AActor* OwnerUnit = GetSelectedUnit();
    CloseListMenu();
    OnMenuCancelled.Broadcast(OwnerUnit);
    FocusCommands();
}

void UReditusBattleHUDWidget::SetHostedMenu(UUserWidget* Menu)
{
    if (HostedMenu) HostedMenu->RemoveFromParent();
    HostedMenu = Menu;
    MenuOwner=Menu ? GetSelectedUnit() : nullptr;
    bListOpen = false;
    if (MenuHost && Menu)
    {
        Menu->RemoveFromParent();
        MenuHost->AddChildToOverlay(Menu);
    }
    Refresh();
}

void UReditusBattleHUDWidget::FocusCommands()
{
    if (ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return;
    if (GetOwningPlayer() && IsInViewport() && !bInputSuspended && !UGameplayStatics::IsGamePaused(this) && !bReactionWindow && !bTargetSelectionActive && (bCommandsEnabled || bListOpen))
    {
        FInputModeGameAndUI Mode;
        Mode.SetWidgetToFocus(TakeWidget());
        Mode.SetHideCursorDuringCapture(false);
        GetOwningPlayer()->SetInputMode(Mode);
        SetUserFocus(GetOwningPlayer());
    }
}

void UReditusBattleHUDWidget::RefreshPartyStatuses(FCard& Card,const FReditusBattleHUDUnit& Data,bool bAlive)
{
    if (!Card.StatusIconRow) return;
    TArray<FReditusEnemyHUDEffect> Effects;
    const auto Add=[&Effects](const FReditusEnemyHUDEffect& Effect)
    {
        if (Effect.Turns==0 || !FindEnemyEffectArtwork(Effect.Kind)) return;
        if (auto* Existing=Effects.FindByPredicate([&Effect](const FReditusEnemyHUDEffect& Other){return Other.Kind==Effect.Kind;}))
            Existing->Turns=FMath::Max(Existing->Turns,Effect.Turns);
        else Effects.Add(Effect);
    };
    if (bAlive)
    {
        for (const auto& Effect:Data.StatusEffects) Add(Effect);
        if (Data.AmpBlockTurns>0)
        {
            FReditusEnemyHUDEffect Amp;
            Amp.Kind=static_cast<uint8>(EReditusEnemyEffect::AmpBlock);
            Amp.Turns=Data.AmpBlockTurns;
            Add(Amp);
        }
    }
    Effects.Sort([](const FReditusEnemyHUDEffect& A,const FReditusEnemyHUDEffect& B){return A.Kind<B.Kind;});
    Card.StatusIconRow->SetVisibility(Effects.Num()>0 ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    if (Card.DisplayedEffects==Effects) return;
    Card.DisplayedEffects=Effects;
    Card.StatusIconRow->ClearChildren();

    FString Summary;
    const int32 Visible=Effects.Num()<=4 ? Effects.Num() : 3;
    for (int32 Index=0; Index<Effects.Num(); ++Index)
    {
        const auto& Effect=Effects[Index];
        const auto& Artwork=*FindEnemyEffectArtwork(Effect.Kind);
        FText Description=Text(Artwork.Label);
        if (Effect.Turns>0)
            Description=FText::Format(Effect.Turns==1 ? NSLOCTEXT("ReditusHUD","PartyEffectCycle","{0} - {1} CYCLE") :
                NSLOCTEXT("ReditusHUD","PartyEffectCycles","{0} - {1} CYCLES"),Description,FText::AsNumber(Effect.Turns));
        if (!Summary.IsEmpty()) Summary+=TEXT("\n");
        Summary+=Description.ToString();
        if (Index>=Visible) continue;

        auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();
        Column->SetVisibility(ESlateVisibility::HitTestInvisible);
        Column->AddChildToVerticalBox(MakeEnemyGlyph(Artwork.GlyphIndex,16.f))->SetHorizontalAlignment(HAlign_Center);
        if (Effect.Turns>0)
        {
            auto* Count=MakeText(Effect.Turns>99 ? Text(TEXT("99+")) : FText::AsNumber(Effect.Turns),11);
            Count->SetJustification(ETextJustify::Center);
            auto* CountSlot=Column->AddChildToVerticalBox(Count);
            CountSlot->SetHorizontalAlignment(HAlign_Center);
            CountSlot->SetPadding(FMargin(0.f,-1.f,0.f,0.f));
        }
        auto* Box=WidgetTree->ConstructWidget<USizeBox>();
        Box->SetVisibility(ESlateVisibility::HitTestInvisible);
        Box->SetWidthOverride(21.f);
        Box->SetHeightOverride(29.f);
        Box->AddChild(Column);
        auto* StatusSlot=Card.StatusIconRow->AddChildToHorizontalBox(Box);
        StatusSlot->SetVerticalAlignment(VAlign_Top);
        StatusSlot->SetPadding(FMargin(0.f,0.f,2.f,0.f));
    }
    if (Effects.Num()>Visible)
    {
        auto* More=MakeText(FText::FromString(FString::Printf(TEXT("+%d"),Effects.Num()-Visible)),12);
        More->SetVisibility(ESlateVisibility::HitTestInvisible);
        Card.StatusIconRow->AddChildToHorizontalBox(More)->SetVerticalAlignment(VAlign_Center);
    }
    if (Card.Select) Card.Select->SetToolTipText(FText::FromString(Summary));
}

void UReditusBattleHUDWidget::Refresh()
{
    if (!DesignCanvas) return;
    RefreshTargetDisplay();
    SetActionAnnouncement(ActionLabel,ActionElementBrush,bActionVisible);
    SetDisplayedBattleSpeed(DisplayedSpeed);
    for (int32 I=0; I<Cards.Num(); ++I)
    {
        if (!Party.IsValidIndex(I)) continue;
        FCard& Card = Cards[I];
        const FReditusBattleHUDUnit& Data = Party[I];
        const bool Occupied=Data.HasCharacter();
        const bool Alive=Occupied && IsValid(Data.Unit) && Data.HP>0.f;
        const FLinearColor Dull(0.64f,0.64f,0.64f,1.f);
        Card.Content->SetVisibility(Occupied ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Hidden);
        Card.Select->SetIsEnabled(Alive && !Data.bStaggered);
        Card.Frame->SetBrush(!Alive ? SilverFrameBrush : I==SelectedIndex && !Data.bStaggered ? SelectedFrameBrush : GoldFrameBrush);
        Card.Frame->SetBrushColor(FLinearColor::White);
        Card.Frame->SetRenderOpacity(!Occupied ? 0.16f : Alive ? 1.f : 0.62f);
        Card.SelectionGlow->SetVisibility(Alive && !Data.bStaggered && I==SelectedIndex ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        RefreshPartyStatuses(Card,Data,Alive);
        if (!Occupied) continue;
        Card.Name->SetText(Data.DisplayName);
        Card.Name->SetColorAndOpacity(FSlateColor(Alive ? Gold : Dull));
        Card.ReadyLabel->SetText(Text(TEXT("KO")));
        Card.ReadyLabel->SetColorAndOpacity(FSlateColor(Alive ? Gold : FLinearColor::White));
        Card.ReadyLabel->SetVisibility(!Alive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        FSlateBrush Portrait;
        Portrait.DrawAs = ESlateBrushDrawType::Image;
        Portrait.ImageSize = FVector2D(128.f,128.f);
        Portrait.SetResourceObject(IsValid(Data.Portrait) ? Data.Portrait : nullptr);
        Card.Portrait->SetBrush(Portrait);
        Card.Portrait->SetColorAndOpacity(Alive ? FLinearColor::White : FLinearColor(0.55f,0.55f,0.55f,1.f));
        Card.Portrait->SetVisibility(IsValid(Data.Portrait) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        const bool FallingHP=Alive && Data.TargetHP>=0.f && Data.TargetHP<Data.HP;
        Card.HPBar->SetFillColorAndOpacity(!Alive ? Dull : FallingHP ?
            FLinearColor(0.95f,0.18f,0.12f,1.f) : FLinearColor(0.f,0.85f,0.28f,1.f));
        Card.HPDestinationBar->SetVisibility(FallingHP ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        Card.HPDestinationBar->SetPercent(FallingHP ? ReditusHUDPolicy::Ratio(Data.TargetHP,Data.MaxHP) : 0.f);
        Card.MPBar->SetFillColorAndOpacity(Alive ? FLinearColor(0.f,0.40f,0.95f,1.f) : Dull);
        Card.ATBBar->SetFillColorAndOpacity(Alive && !Data.bStaggered ? FLinearColor(1.f,0.72f,0.06f,1.f) : Dull);
        Card.ODBar->SetFillColorAndOpacity(Alive ? FLinearColor(0.65f,0.15f,1.f,1.f) : Dull);
        Card.HPBar->SetPercent(Alive ? ReditusHUDPolicy::Ratio(Data.HP,Data.MaxHP) : 0.f);
        Card.MPBar->SetPercent(ReditusHUDPolicy::Ratio(Data.MP,Data.MaxMP));
        Card.ATBBar->SetPercent(Alive ? ReditusHUDPolicy::Ratio(Data.ATBPercent,1.f) : 0.f);
        Card.ODBar->SetPercent(ReditusHUDPolicy::Ratio(Data.Overdrive,Data.MaxOverdrive));
        Card.HP->SetText(Numbers(Alive ? Data.HP : 0.f,Data.MaxHP));
        const float Warning=GetWorld() ? 0.78f+0.22f*FMath::Sin(GetWorld()->GetTimeSeconds()*9.f) : 1.f;
        Card.HP->SetColorAndOpacity(FSlateColor(Alive && Data.bLethalDamagePending ?
            FLinearColor(1.f,0.18f,0.12f,Warning) : FLinearColor::White));
        Card.MP->SetText(Numbers(Data.MP,Data.MaxMP));
        Card.ATB->SetText(!Alive ? Text(TEXT("-")) : Data.bStaggered ? Text(TEXT("STAGGER")) : Data.bQueued ? Text(TEXT("QUEUED")) :
            Data.bReadyForCommands ? ReadyUnitText : FText::AsPercent(ReditusHUDPolicy::Ratio(Data.ATBPercent,1.f)));
        Card.OD->SetText(Alive && Data.bOverdriveEntered ? Text(TEXT("OD READY")) :
            FText::AsPercent(ReditusHUDPolicy::Ratio(Data.Overdrive,Data.MaxOverdrive)));
        Card.OD->SetColorAndOpacity(FSlateColor(Alive && Data.bOverdriveEntered ? FLinearColor(1.f,0.16f,0.16f,1.f) : FLinearColor::White));
        const int32 Stamina=FMath::Max(0,Data.CurrentStamina);
        const FLinearColor StaminaTint=!Alive ? Dull : Stamina==0 ? FLinearColor(1.f,0.28f,0.20f,1.f) :
            Stamina==1 ? FLinearColor(1.f,0.64f,0.28f,1.f) : FLinearColor::White;
        Card.Stamina->SetText(FText::AsNumber(Stamina));
        Card.Stamina->SetColorAndOpacity(FSlateColor(!Alive ? Dull : Stamina<=1 ? StaminaTint : Gold));
        Card.StaminaIcon->SetColorAndOpacity(StaminaTint);
        Card.Amp->SetText(FText::Format(NSLOCTEXT("ReditusHUD","CardAmp","AMP {0}/{1}"),FText::AsNumber(Data.CommittedAmp),FText::AsNumber(Data.TotalAmp)));
        RefreshAmpImages(Card.AmpIcons,Card.AmpImages,Data.TotalAmp,Data.CommittedAmp);
    }
    const FReditusBattleHUDUnit* Data = Selected();
    const bool MenuVisible=IsMenuOpen();
    const bool ShowCommands=!MenuVisible && !bTargetSelectionActive &&
        CanExecuteCommand(bCampHackGuide ? EReditusHUDCommand::Items : EReditusHUDCommand::Attack);
    const int32 Offset=bAlternateCommands ? 4 : 0;
    if (bCommandsEnabled && !IsMenuOpen() && Buttons.IsValidIndex(SelectedCommand) && !CanSelectCommand(Buttons[SelectedCommand].Command))
        for (int32 I=Offset; I<Offset+4; ++I) if (CanSelectCommand(Buttons[I].Command)) { SelectedCommand=I; break; }
    for (int32 I=0; I<Buttons.Num(); ++I)
    {
        FButtonView& View=Buttons[I];
        const bool Visible=(I>=4)==bAlternateCommands && (View.Command!=EReditusHUDCommand::Hack || (Data && Data->bCanHack));
        View.Button->SetVisibility(Visible ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        View.Button->SetIsEnabled(CanSelectCommand(View.Command));
        if (Visible && View.Command==EReditusHUDCommand::Run)
        {
            const FText Label=IsValid(EscapePresenter) && EscapePresenter->IsTrainingBattle()
                ? NSLOCTEXT("ReditusHUD","EndTrainingCommand","END TRAINING") : CommandLabel(View.Command);
            if (!View.Label->GetText().EqualTo(Label)) View.Label->SetText(Label);
        }
        const bool Highlighted = I==SelectedCommand || (bCampHackGuide && View.Command==EReditusHUDCommand::Hack);
        View.Label->SetColorAndOpacity(FSlateColor(Highlighted ? Gold : FLinearColor::White));
        FButtonStyle Style=View.Button->WidgetStyle;
        Style.Normal=Highlighted ? SelectedFrameBrush : SilverFrameBrush;
        View.Button->SetStyle(Style);
    }
    for (FButtonView& View : UtilityButtons)
    {
        if (View.Command!=EReditusHUDCommand::CycleBattleSpeed)
            View.Button->SetVisibility(ShowCommands ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
        View.Button->SetIsEnabled(CanExecuteCommand(View.Command));
        if (View.Command==EReditusHUDCommand::Overdrive)
        {
            const bool Ready=Data && Data->HP>0.f && Data->bCanOverdrive && Data->bOverdriveEntered;
            View.Label->SetColorAndOpacity(FSlateColor(Ready ? FLinearColor(1.f,0.18f,0.18f,1.f) : FLinearColor::White));
            FButtonStyle Style=View.Button->WidgetStyle;
            Style.Normal=Ready ? SelectedFrameBrush : SilverFrameBrush;
            Style.Disabled=Style.Normal;
            View.Button->SetStyle(Style);
        }
        if (View.Command==EReditusHUDCommand::ToggleAlternate)
        {
            View.Label->SetText(Text(InputDevice==EReditusHUDInputDevice::Xbox ? (bAlternateCommands ? TEXT("RELEASE\nMAIN") : TEXT("HOLD\nMORE")) : (bAlternateCommands ? TEXT("MAIN") : TEXT("MORE"))));
            FButtonStyle Style=View.Button->WidgetStyle;
            Style.Normal=bCampHackGuide && !bAlternateCommands && Data && Data->bCanHack ? SelectedFrameBrush : SilverFrameBrush;
            View.Button->SetStyle(Style);
        }
    }
    CommandCanvas->SetVisibility(ShowCommands ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    MenuHost->SetVisibility(MenuVisible ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    ListCanvas->SetVisibility(bListOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    RefreshMenu();
    RefreshGlyphs();
}

void UReditusBattleHUDWidget::RefreshMenu()
{
    if (!MenuHeader || !bListOpen) return;
    if (ListButtons.Num()!=MenuEntries.Num()) BuildListRows();
    MenuHeader->SetText(!MenuStatus.IsEmpty() || MenuEntries.Num()>0 ? MenuTitle : FText::Format(NSLOCTEXT("ReditusHUD","EmptyList","{0} - No available entries"),MenuTitle));
    MenuDescription->SetText(!MenuStatus.IsEmpty() ? MenuStatus : MenuEntries.IsValidIndex(SelectedMenuIndex) ? MenuEntries[SelectedMenuIndex].Description : FText::GetEmpty());
    MenuDescription->SetFont(bMatchLegacyListFonts && bHasLegacyListFonts ? LegacyListDescriptionFont : Font(ListDescriptionSize));
    for (int32 I=0; I<ListButtons.Num(); ++I)
    {
        const int32 Entry=I;
        FButtonView& View=ListButtons[I];
        View.Button->SetVisibility(MenuEntries.IsValidIndex(Entry) ? ESlateVisibility::Visible : ESlateVisibility::Hidden);
        if (!MenuEntries.IsValidIndex(Entry)) continue;
        const FReditusBattleHUDMenuEntry& Data=MenuEntries[Entry];
        View.Label->SetText(Data.Label);
        FSlateFontInfo NameFont=bMatchLegacyListFonts && bHasLegacyListFonts ? LegacyListNameFont : Font(ListTextSize);
        NameFont.Size=FMath::Min(NameFont.Size,18);
        View.Label->SetFont(NameFont);
        if (View.Detail)
        {
            View.Detail->SetText(Data.Detail);
            FSlateFontInfo DetailFont=bMatchLegacyListFonts && bHasLegacyListFonts ? LegacyListDetailFont : Font(ListTextSize);
            DetailFont.Size=FMath::Min(DetailFont.Size,16);
            View.Detail->SetFont(DetailFont);
        }
        if (View.DetailBox) View.DetailBox->SetVisibility(Data.Detail.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
        if (View.Icon)
        {
            View.Icon->SetBrush(Data.Icon);
            View.Icon->SetVisibility(Data.Icon.GetResourceObject() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
        }
        const bool bInspectLockedOverdrive=!Data.bEnabled && MenuTitle.EqualTo(Text(TEXT("OVERDRIVE")));
        View.Label->SetColorAndOpacity(FSlateColor(Entry==SelectedMenuIndex ? Gold :
            bInspectLockedOverdrive ? FLinearColor(0.62f,0.66f,0.72f,1.f) : FLinearColor::White));
        FButtonStyle RowStyle=View.Button->WidgetStyle;
        RowStyle.Normal=Entry==SelectedMenuIndex ? SelectedFrameBrush : SilverFrameBrush;
        View.Button->SetStyle(RowStyle);
        View.Button->SetIsEnabled((Data.bEnabled || bInspectLockedOverdrive) && CanChooseMenuEntry());
    }
}

void UReditusBattleHUDWidget::CopyLegacyListFonts(UTextBlock* NameText,UTextBlock* DetailText,UTextBlock* DescriptionText)
{
    if (!NameText || NameText->Font.Size<=0) return;
    LegacyListNameFont=NameText->Font;
    LegacyListDetailFont=DetailText && DetailText->Font.Size>0 ? DetailText->Font : LegacyListNameFont;
    LegacyListDescriptionFont=DescriptionText && DescriptionText->Font.Size>0 ? DescriptionText->Font : Font(ListDescriptionSize);
    bHasLegacyListFonts=true;
}

void UReditusBattleHUDWidget::BuildListRows()
{
    if (!EntryRows) return;
    EntryRows->ClearChildren();
    ListButtons.Reset();
    UHorizontalBox* ItemRow=nullptr;
    for (int32 I=0; I<MenuEntries.Num(); ++I)
    {
        if (I%2==0)
        {
            ItemRow=WidgetTree->ConstructWidget<UHorizontalBox>();
            USizeBox* RowHeight=WidgetTree->ConstructWidget<USizeBox>();
            RowHeight->SetMinDesiredHeight(48.f);
            RowHeight->AddChild(ItemRow);
            UVerticalBoxSlot* RowPlacement=EntryRows->AddChildToVerticalBox(RowHeight);
            RowPlacement->SetHorizontalAlignment(HAlign_Fill);
            RowPlacement->SetPadding(FMargin(0.f,0.f,0.f,4.f));
        }
        FButtonView EntryView=MakeButton(EReditusHUDCommand::SelectMenuEntry,FText::GetEmpty(),I);
        EntryView.Label->SetFont(Font(ListTextSize));
        EntryView.Key->SetFont(Font(12));
        EntryView.GlyphBox->SetWidthOverride(20.f);
        EntryView.GlyphBox->SetHeightOverride(20.f);
        UHorizontalBoxSlot* EntryPlacement=ItemRow->AddChildToHorizontalBox(EntryView.Button);
        EntryPlacement->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        EntryPlacement->SetHorizontalAlignment(HAlign_Fill);
        EntryPlacement->SetVerticalAlignment(VAlign_Fill);
        EntryPlacement->SetPadding(FMargin(I%2==0 ? 0.f : 3.f,0.f,I%2==0 ? 3.f : 0.f,0.f));
        ListButtons.Add(EntryView);
        if (I%2==0 && I==MenuEntries.Num()-1)
            ItemRow->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    }
}

void UReditusBattleHUDWidget::RevealMenuSelection()
{
    if (bListOpen && EntryScroll && ListButtons.IsValidIndex(SelectedMenuIndex))
        EntryScroll->ScrollWidgetIntoView(ListButtons[SelectedMenuIndex].Button,false,EDescendantScrollDestination::IntoView,0.f);
}

void UReditusBattleHUDWidget::RefreshGlyphs()
{
    const auto Apply=[this](FButtonView& View,bool bShow) {
        const FKey Key=KeyForCommand(View.Command);
        UTexture2D* Texture=GlyphTextures.FindRef(Key.GetFName());
        View.Glyph->SetBrushFromTexture(Texture);
        View.Glyph->SetVisibility(bShow && Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        View.GlyphBox->SetVisibility(bShow && Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        View.Key->SetText(Key==EKeys::Gamepad_RightThumbstick ? Text(TEXT("RS")) : Key.IsValid() ? Key.GetDisplayName() : FText::GetEmpty());
        View.Key->SetVisibility(bShow && !Texture ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    };
    for (FButtonView& View : Buttons) Apply(View,true);
    for (FButtonView& View : UtilityButtons) Apply(View,true);
    if (TargetConfirm.Button) Apply(TargetConfirm,true);
}


bool UReditusBattleHUDWidget::HasGameInputFocus(bool bAllowFocusHandoff) const
{
    if (bInputSuspended || !IsInViewport() || !GetOwningPlayer() || !FSlateApplication::IsInitialized()) return false;
    if (UGameplayStatics::IsGamePaused(this) && !ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return false;
    const ULocalPlayer* Local=GetOwningLocalPlayer();
    if (!Local || !Local->ViewportClient) return false;
    const TSharedPtr<SViewport> ViewportWidget=Local->ViewportClient->GetGameViewportWidget();
    FSlateApplication& Slate=FSlateApplication::Get();
    if (!ViewportWidget.IsValid() || Slate.GetActiveModalWindow().IsValid()) return false;
    const int32 User=FMath::Max(0,Local->GetControllerId());
    const TSharedPtr<SWidget> Focused=Slate.GetUserFocusedWidget(User);
    FWidgetPath Path;
    const TSharedPtr<SWindow> Active=Slate.GetActiveTopLevelWindow();
    if (!Focused.IsValid() || !Slate.GeneratePathToWidgetUnchecked(Focused.ToSharedRef(),Path,EVisibility::All))
    {
        // The ready ally's menu can briefly leave Slate without a focused
        // widget. Allow only the timed input in the active game viewport.
        if (!bAllowFocusHandoff || !Active.IsValid()) return false;
        FWidgetPath ViewportPath;
        return Slate.GeneratePathToWidgetUnchecked(ViewportWidget.ToSharedRef(),ViewportPath,EVisibility::All) &&
            Active==ViewportPath.TopLevelWindow;
    }
    if (Active.IsValid() && Path.TopLevelWindow.IsValid() && Active!=Path.TopLevelWindow) return false;
    const TSharedPtr<SWidget> CachedHUDWidget=GetCachedWidget();
    bool GamePath=Path.ContainsWidget(ViewportWidget.ToSharedRef()) ||
        (CachedHUDWidget.IsValid() && Path.ContainsWidget(CachedHUDWidget.ToSharedRef()));
    for (int32 I=0; I<Path.Widgets.Num(); ++I)
    {
        const FString Type=Path.Widgets[I].Widget->GetTypeAsString();
        if (Type.Contains(TEXT("EditableText"))) return false;
        if (Type==TEXT("SGameLayerManager")) GamePath=true;
    }
    return GamePath;
}

void UReditusBattleHUDWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);
    AdvanceBattleNotices(DeltaTime);
    UpdateEnemyBadgePositions(Geometry);
    if ((PressedKeys.Num()>0 || bAlternateCommands) && !HasGameInputFocus()) { PressedKeys.Reset(); SetAlternateCommands(false); }
    const FReditusBattleHUDUnit* Data=Selected();
    const bool Ready=Data && Data->HP>0.f && Data->bCanOverdrive && Data->bOverdriveEntered;
    const float Pulse=Ready && GetWorld() ? 0.80f+0.20f*FMath::Sin(GetWorld()->GetRealTimeSeconds()*5.f) : 1.f;
    for (FButtonView& View : UtilityButtons)
        if (View.Command==EReditusHUDCommand::Overdrive) View.Button->SetRenderOpacity(Pulse);
}

void UReditusBattleHUDWidget::ShowBattleNotice(FText Message,float Seconds)
{
    if (Message.IsEmpty()) return;
    if (NoticeQueue.Num()>=6) NoticeQueue.RemoveAt(0);
    NoticeQueue.Add({Message,FMath::IsFinite(Seconds) ? FMath::Clamp(Seconds,1.f,15.f) : 4.f});
    AdvanceBattleNotices(0.f);
}

void UReditusBattleHUDWidget::SetCampHackGuide(bool bRequired)
{
    if (bCampHackGuide == bRequired) return;
    bCampHackGuide = bRequired;
    Refresh();
    AdvanceBattleNotices(0.f);
}

void UReditusBattleHUDWidget::AdvanceBattleNotices(float Seconds)
{
    if (!NoticeFrame || !NoticeText) return;
    NoticeRemaining=FMath::Max(0.f,NoticeRemaining-FMath::Max(0.f,Seconds));
    if (NoticeRemaining>0.f) return;
    if (bCampHackGuide && !IsMenuOpen() && NoticeQueue.Num() == 0)
    {
        const auto* Data = Selected();
        const auto* Airloft = Party.FindByPredicate([](const FReditusBattleHUDUnit& Entry) { return Entry.bCanHack; });
        if (bTargetSelectionActive)
            CurrentBattleNotice = NSLOCTEXT("ReditusHackTutorial", "Target", "Select Bucket of Bolts and confirm Hack.");
        else if (!Airloft)
            CurrentBattleNotice = NSLOCTEXT("ReditusHackTutorial", "AirloftReserve", "Use Change to bring Airloft into the active party.");
        else if (Airloft->HP <= 0.f)
            CurrentBattleNotice = NSLOCTEXT("ReditusHackTutorial", "AirloftKO", "Revive Airloft from Items to use Hack.");
        else if (!Data || !Data->bCanHack)
            CurrentBattleNotice = NSLOCTEXT("ReditusHackTutorial", "Airloft", "Select Airloft when ready to use Hack.");
        else if (bAlternateCommands)
            CurrentBattleNotice = NSLOCTEXT("ReditusHackTutorial", "Hack", "Select the highlighted Hack command.");
        else
        {
            const FKey More = InputDevice == EReditusHUDInputDevice::Xbox ? GamepadKeys.More : KeyboardMoreKey;
            CurrentBattleNotice = FText::Format(NSLOCTEXT("ReditusHackTutorial", "More",
                "Hold {0} for More, then select Hack."), ReditusMovementPrompt::BindingCaption(More));
        }
        NoticeText->SetText(CurrentBattleNotice);
        NoticeFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
        return;
    }
    if (NoticeQueue.Num()==0)
    {
        NoticeFrame->SetVisibility(ESlateVisibility::Collapsed);
        CurrentBattleNotice=FText::GetEmpty(); return;
    }
    const FNotice Next=NoticeQueue[0]; NoticeQueue.RemoveAt(0);
    DisplayBattleNotice(Next.Message,Next.Seconds);
}

void UReditusBattleHUDWidget::DisplayBattleNotice(const FText& Message,float Seconds)
{
    CurrentBattleNotice=Message;
    NoticeRemaining=Seconds;
    if (!NoticeFrame || !NoticeText) return;
    NoticeText->SetText(CurrentBattleNotice);
    NoticeFrame->SetVisibility(ESlateVisibility::HitTestInvisible);
}

bool UReditusBattleHUDWidget::HandleTimedAttackKeyDown(FKey Key,bool bRepeat)
{
    if (EscapePresenter && EscapePresenter->IsEscapeInputLocked()) return true;
    if (Key!=(Key.IsGamepadKey() ? GamepadKeys.Block : KeyboardBlockKey)) return false;
    if (bRepeat || PressedKeys.Contains(Key)) return PressedKeys.Contains(Key);
    if (!GameplayInputRouter.IsBound() || !GameplayInputRouter.Execute(InputActions.TimedAttack,Key)) return false;
    PressedKeys.Add(Key);
    return true;
}

bool UReditusBattleHUDWidget::HandleBattleKeyDown(FKey Key,bool bRepeat)
{
    if (bInputSuspended || !IsInViewport() || UGameplayStatics::IsGamePaused(this) ||
        ReditusHackTargeting::IsRecruitmentActive(GetOwningPlayer())) return false;
    ObserveKey(Key);
    if (!bRepeat)
    {
        LastInputStatus=FString::Printf(TEXT("Key %s; commands=%d target=%d list=%d owner=%s"),*Key.GetFName().ToString(),bCommandsEnabled,bTargetSelectionActive,bListOpen,*GetNameSafe(GetSelectedUnit()));
        if (bLogInput) UE_LOG(LogTemp,Log,TEXT("Battle HUD: %s"),*LastInputStatus);
    }
    const bool bIsNavigationKey=Key==EKeys::Up || Key==EKeys::W || Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Gamepad_LeftStick_Up ||
        Key==EKeys::Down || Key==EKeys::S || Key==EKeys::Gamepad_DPad_Down || Key==EKeys::Gamepad_LeftStick_Down ||
        Key==EKeys::Left || Key==EKeys::A || Key==EKeys::Gamepad_DPad_Left || Key==EKeys::Gamepad_LeftStick_Left ||
        Key==EKeys::Right || Key==EKeys::D || Key==EKeys::Gamepad_DPad_Right || Key==EKeys::Gamepad_LeftStick_Right;
    if (!ReditusHUDInputPolicy::ShouldDispatchPress(PressedKeys.Contains(Key),bRepeat,bIsNavigationKey)) return true;
    const auto Owned=[this,Key]() { PressedKeys.Add(Key); return true; };
    const bool Gamepad=Key.IsGamepadKey();
    const bool BlockKey=Gamepad ? Key==GamepadKeys.Block : Key==KeyboardBlockKey;
    if (HandleTimedAttackKeyDown(Key,bRepeat)) return true;
    if (BlockKey)
    {
        // Forward every fresh Block press to the original gameplay timing
        // gates, including the first attack and while another ally owns a menu.
        // The HUD's periodically refreshed reaction flag is presentation only.
        if (!bRepeat) RequestCommand(EReditusHUDCommand::Block);
        return Owned();
    }
    const bool BackKey=Gamepad ? Key==GamepadBackKey : Key==KeyboardBackKey;
    if (BackKey && (IsMenuOpen() || bTargetSelectionActive))
    {
        if (!bRepeat) RequestCommand(EReditusHUDCommand::Cancel);
        return Owned();
    }
    const bool Increase=Gamepad ? Key==GamepadKeys.IncreaseAmp : MatchesAction(InputActions.IncreaseAmp,Key);
    const bool Decrease=Gamepad ? Key==GamepadKeys.DecreaseAmp : MatchesAction(InputActions.DecreaseAmp,Key);
    if ((Increase || Decrease) && (bCommandsEnabled || bListOpen))
    {
        if (!bRepeat) RequestCommand(Increase ? EReditusHUDCommand::IncreaseAmp : EReditusHUDCommand::DecreaseAmp);
        return Owned();
    }
    if (MatchesAction(InputActions.Speed,Key))
    {
        if (!bRepeat) RequestCommand(EReditusHUDCommand::CycleBattleSpeed);
        return Owned();
    }
    if (Key==GamepadKeys.More || Key==KeyboardMoreKey)
    {
        // Keep both edges in the battle HUD even when a target/list/action
        // temporarily hides commands. Shift also has legacy Sprint/Skip binds.
        if (bCommandsEnabled && !bListOpen && !bTargetSelectionActive && !HostedMenu)
            SetAlternateCommands(true);
        return Owned();
    }
    if (bTargetSelectionActive && !IsMenuOpen())
    {
        const int32 Face=Key==GamepadKeys.Bottom ? 0 : Key==GamepadKeys.Right ? 2 : -1;
        const int32 Target=Gamepad ? ReditusHUDInputPolicy::FaceTarget(ReditusHUDInputPolicy::Surface::Target,Face,false) : ReditusHUDInputPolicy::Pass;
        const FKey* AttackShortcut=KeyboardShortcuts.Find(EReditusHUDCommand::Attack);
        const bool ConfirmKey=Gamepad ? Target==ReditusHUDInputPolicy::Confirm :
            IsKeyboardConfirmKey(Key) || (AttackShortcut && Key==*AttackShortcut);
        if (ConfirmKey)
        {
            if (!bRepeat) RequestCommand(EReditusHUDCommand::Attack);
            return Owned();
        }
        FName TargetAction;
        if (Key==EKeys::Up || Key==EKeys::W || Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Gamepad_LeftStick_Up) TargetAction=TEXT("MenuUp");
        else if (Key==EKeys::Down || Key==EKeys::S || Key==EKeys::Gamepad_DPad_Down || Key==EKeys::Gamepad_LeftStick_Down) TargetAction=TEXT("MenuDown");
        else if (Key==EKeys::Left || Key==EKeys::A || Key==EKeys::Gamepad_DPad_Left || Key==EKeys::Gamepad_LeftStick_Left) TargetAction=TEXT("MenuLeft");
        else if (Key==EKeys::Right || Key==EKeys::D || Key==EKeys::Gamepad_DPad_Right || Key==EKeys::Gamepad_LeftStick_Right) TargetAction=TEXT("MenuRight");
        if (!TargetAction.IsNone() && RouteGameplayInput(TargetAction,Key)) return Owned();
        return false;
    }
    if (HostedMenu) return false;
    const bool Root=bCommandsEnabled && !bListOpen && !bTargetSelectionActive;
    if (Gamepad)
    {
        const FKey Faces[] = {GamepadKeys.Bottom,GamepadKeys.Left,GamepadKeys.Right,GamepadKeys.Top};
        int32 Face=INDEX_NONE;
        for (int32 I=0; I<4; ++I) if (Key==Faces[I]) Face=I;
        const auto Surface=bListOpen ? ReditusHUDInputPolicy::Surface::List : Root ? ReditusHUDInputPolicy::Surface::Commands : ReditusHUDInputPolicy::Surface::Inactive;
        const int32 Target=ReditusHUDInputPolicy::FaceTarget(Surface,Face,bAlternateCommands);
        if (Target!=ReditusHUDInputPolicy::Pass && Target!=ReditusHUDInputPolicy::Back)
        {
            if (!bRepeat)
            {
                if (Target==ReditusHUDInputPolicy::Confirm) ChooseSelectedMenuEntry();
                else RequestCommand(CommandOrder[Target]);
            }
            return Owned();
        }
        if (Root && Key==GamepadKeys.Overdrive)
        {
            if (!bRepeat) RequestCommand(EReditusHUDCommand::Overdrive);
            return Owned();
        }
    }
    if (!Root && !bListOpen) return false; // Existing target/dialogue input remains authoritative.
    const int32 V=(Key==EKeys::Up || Key==EKeys::W || Key==EKeys::Gamepad_DPad_Up || Key==EKeys::Gamepad_LeftStick_Up) ? -1 :
        (Key==EKeys::Down || Key==EKeys::S || Key==EKeys::Gamepad_DPad_Down || Key==EKeys::Gamepad_LeftStick_Down) ? 1 : 0;
    const int32 H=(Key==EKeys::Left || Key==EKeys::A || Key==EKeys::Gamepad_DPad_Left || Key==EKeys::Gamepad_LeftStick_Left) ? -1 :
        (Key==EKeys::Right || Key==EKeys::D || Key==EKeys::Gamepad_DPad_Right || Key==EKeys::Gamepad_LeftStick_Right) ? 1 : 0;
    if (H || V)
    {
        if (bListOpen) MoveMenuSelection(H,V); else MoveCommandSelection(H,V);
        return Owned();
    }
    if (bListOpen && (Key==EKeys::PageUp || Key==EKeys::PageDown))
    {
        ChangeMenuPage(Key==EKeys::PageUp ? -1 : 1);
        return Owned();
    }
    if (!Gamepad && IsKeyboardConfirmKey(Key))
    {
        if (!bRepeat)
        {
            if (bListOpen) ChooseSelectedMenuEntry();
            else if (Buttons.IsValidIndex(SelectedCommand)) RequestCommand(Buttons[SelectedCommand].Command);
        }
        return Owned();
    }
    if (Root && !Gamepad)
    {
        if (BackKey) return Owned(); // No legacy cancel while the main commands are open.
        for (int32 I=0; I<4; ++I)
            if (const FKey* Shortcut=KeyboardShortcuts.Find(CommandOrder[I]))
                if (*Shortcut==Key)
                {
                    const int32 Target=ReditusHUDInputPolicy::FaceTarget(ReditusHUDInputPolicy::Surface::Commands,I,bAlternateCommands);
                    if (!bRepeat) RequestCommand(CommandOrder[Target]);
                    return Owned();
                }
        for (const auto& Shortcut : KeyboardShortcuts)
            if (Shortcut.Value==Key) { if (!bRepeat) RequestCommand(Shortcut.Key); return Owned(); }
    }
    return false;
}

bool UReditusBattleHUDWidget::HandleBattleKeyUp(FKey Key)
{
    const bool Owned=PressedKeys.Remove(Key)>0;
    if (Key==GamepadKeys.More || Key==KeyboardMoreKey)
    {
        SetAlternateCommands(PressedKeys.Contains(GamepadKeys.More) || PressedKeys.Contains(KeyboardMoreKey));
        return true;
    }
    return Owned;
}

bool UReditusBattleHUDWidget::HandleBattleAnalog(FKey Key,float Previous,float Current)
{
    if (Key==EKeys::Gamepad_LeftTriggerAxis || Key==EKeys::Gamepad_RightTriggerAxis)
    {
        const FKey Digital=Key==EKeys::Gamepad_LeftTriggerAxis ? EKeys::Gamepad_LeftTrigger : EKeys::Gamepad_RightTrigger;
        const int32 Edge=ReditusHUDInputPolicy::TriggerEdge(Previous,Current);
        if (Edge>0) return HandleBattleKeyDown(Digital,false);
        if (Edge<0) return HandleBattleKeyUp(Digital);
        return PressedKeys.Contains(Digital);
    }
    if (Key==EKeys::Gamepad_LeftX || Key==EKeys::Gamepad_LeftY)
    {
        const bool Horizontal=Key==EKeys::Gamepad_LeftX;
        const FKey Positive=Horizontal ? EKeys::Gamepad_LeftStick_Right : EKeys::Gamepad_LeftStick_Up;
        const FKey Negative=Horizontal ? EKeys::Gamepad_LeftStick_Left : EKeys::Gamepad_LeftStick_Down;
        bool Owned=false;
        const int32 PosEdge=ReditusHUDInputPolicy::TriggerEdge(FMath::Max(0.f,Previous),FMath::Max(0.f,Current));
        const int32 NegEdge=ReditusHUDInputPolicy::TriggerEdge(FMath::Max(0.f,-Previous),FMath::Max(0.f,-Current));
        if (PosEdge<0) Owned=HandleBattleKeyUp(Positive) || Owned;
        if (NegEdge<0) Owned=HandleBattleKeyUp(Negative) || Owned;
        if (PosEdge>0) Owned=HandleBattleKeyDown(Positive,false) || Owned;
        if (NegEdge>0) Owned=HandleBattleKeyDown(Negative,false) || Owned;
        return Owned || PressedKeys.Contains(Positive) || PressedKeys.Contains(Negative);
    }
    return false;
}

FReply UReditusBattleHUDWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    return HandleBattleKeyDown(Event.GetKey(),Event.IsRepeat()) ? FReply::Handled() : Super::NativeOnPreviewKeyDown(Geometry,Event);
}

FReply UReditusBattleHUDWidget::NativeOnKeyUp(const FGeometry& Geometry,const FKeyEvent& Event)
{
    return HandleBattleKeyUp(Event.GetKey()) ? FReply::Handled() : Super::NativeOnKeyUp(Geometry,Event);
}

FReply UReditusBattleHUDWidget::NativeOnMouseWheel(const FGeometry& Geometry,const FPointerEvent& Event)
{
    if (bListOpen && EntryScroll && Event.GetWheelDelta()!=0.f)
    {
        if (bAutomaticGlyphSwitching) SetInputDevice(EReditusHUDInputDevice::KeyboardMouse);
        EntryScroll->SetScrollOffset(FMath::Max(0.f,EntryScroll->GetScrollOffset()-Event.GetWheelDelta()*34.f));
        return FReply::Handled();
    }
    return Super::NativeOnMouseWheel(Geometry,Event);
}
