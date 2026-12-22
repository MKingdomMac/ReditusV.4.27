#pragma once

// Included by the battle presenter, which owns the legacy object readers.
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Engine/Font.h"
#include "Styling/CoreStyle.h"
#include "../Data/ReditusEnemyDefinition.h"

namespace ReditusAnalyze
{
    using E = EReditusElementAffinity;
    using R = EReditusElementResponse;
    const FLinearColor Ivory(.99f,.93f,.80f), Gold(.97f,.65f,.25f), Muted(.55f,.69f,.81f);
    const FLinearColor Aqua(.30f,.89f,.76f), Blue(.38f,.70f,1.f), Rose(1.f,.46f,.34f);

    // BP_Analyze arms this non-looping delegate *after* UseSkill. A highlighted
    // Tech, a cancelled target and a stale currentSkill must never reveal stats.
    float SecondsLeft(UObject* Skill, UWorld* World)
    {
        if (!IsValid(Skill) || !World || Skill->GetClass()->GetFName()!=TEXT("BP_Analyze_C")) return 0.f;
        const FName Finish(TEXT("Key pressed ")); // The space is part of the Blueprint event name.
        if (!Skill->FindFunction(Finish)) return 0.f;
        FTimerDynamicDelegate Callback;
        Callback.BindUFunction(Skill,Finish);
        FTimerManager& Timers=World->GetTimerManager();
        return FMath::Max(0.f,Timers.GetTimerRemaining(Timers.K2_FindDynamicTimerHandle(Callback)));
    }

    FString Elements(const TMap<E,R>& Responses, R Kind)
    {
        static const TCHAR* const Names[]={TEXT("Physical"),TEXT("Water"),TEXT("Earth"),TEXT("Fire"),
            TEXT("Wind"),TEXT("Dark"),TEXT("Holy"),TEXT("Spirit"),TEXT("Lightning"),TEXT("Quickening")};
        TArray<FString> Matches;
        for (int32 Index=0;Index<UE_ARRAY_COUNT(Names);++Index)
            if (Responses.FindRef(static_cast<E>(Index))==Kind) Matches.Add(Names[Index]);
        return Matches.Num() ? FString::Join(Matches,TEXT("  /  ")) : TEXT("None");
    }

    FString Range(int32 Low,int32 High)
    {
        if (Low<=0 || Low==High) return FString::FromInt(High);
        return FString::Printf(TEXT("%d - %d"),Low,High);
    }

    UCanvasPanelSlot* Place(UCanvasPanel* Parent,UWidget* Child,float X,float Y,float Width,float Height)
    {
        auto* Slot=Parent->AddChildToCanvas(Child);
        Slot->SetPosition({X,Y});
        Slot->SetSize({Width,Height});
        return Slot;
    }

    // Scale down the complete card on smaller screens. Each value can also
    // shrink independently for translated names, high HP and long affinity lists.
    UCanvasPanel* Card(UReditusBattleHUDWidget& HUD,FName Name,float Width,float Height,
        FVector2D From,FVector2D To,bool bLeft)
    {
        auto* Tree=HUD.WidgetTree;
        auto* Root=Cast<UCanvasPanel>(Tree->RootWidget);
        if (!Root) return nullptr;
        auto* Scale=Tree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(),Name);
        Scale->SetStretch(EStretch::ScaleToFit);
        Scale->SetStretchDirection(EStretchDirection::DownOnly);
        auto* Slot=Root->AddChildToCanvas(Scale);
        Slot->SetAnchors(FAnchors(From.X,From.Y,To.X,To.Y));
        Slot->SetOffsets(FMargin(0));
        Slot->SetZOrder(120);

        auto* Frame=Tree->ConstructWidget<USizeBox>();
        Frame->SetWidthOverride(Width);
        Frame->SetHeightOverride(Height);
        auto* Canvas=Tree->ConstructWidget<UCanvasPanel>();
        Frame->SetContent(Canvas);
        Scale->SetContent(Frame);
        CastChecked<UScaleBoxSlot>(Frame->Slot)->SetHorizontalAlignment(bLeft ? HAlign_Left : HAlign_Center);
        CastChecked<UScaleBoxSlot>(Frame->Slot)->SetVerticalAlignment(VAlign_Center);
        Scale->SetVisibility(ESlateVisibility::HitTestInvisible);
        return Canvas;
    }

    struct FLayout
    {
        UReditusBattleHUDWidget& HUD;
        UCanvasPanel* Canvas;
        void Rect(float X,float Y,float W,float H,FLinearColor Color,FName Name=NAME_None)
        {
            auto* Box=HUD.WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(),Name);
            Box->SetBrushColor(Color);
            Place(Canvas,Box,X,Y,W,H);
        }
        void Text(float X,float Y,float W,float H,int32 Size,FLinearColor Color,const TCHAR* Caption,FName Name=NAME_None,bool Right=false)
        {
            auto* Fit=HUD.WidgetTree->ConstructWidget<UScaleBox>();
            Fit->SetStretch(EStretch::ScaleToFit);
            Fit->SetStretchDirection(EStretchDirection::DownOnly);
            auto* Label=HUD.WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
            Label->SetFont(HUD.PixelFont ? FSlateFontInfo(HUD.PixelFont,Size) : FCoreStyle::GetDefaultFontStyle("Bold",Size));
            Label->SetColorAndOpacity(FSlateColor(Color));
            Label->SetText(FText::FromString(Caption));
            Fit->SetContent(Label);
            auto* FitSlot=CastChecked<UScaleBoxSlot>(Label->Slot);
            FitSlot->SetHorizontalAlignment(Right ? HAlign_Right : HAlign_Left);
            FitSlot->SetVerticalAlignment(VAlign_Center);
            Place(Canvas,Fit,X,Y,W,H);
        }
    };

    void Value(UWidgetTree* Tree,FName Name,const FString& String)
    {
        if (auto* Label=Cast<UTextBlock>(Tree->FindWidget(Name)))
            if (Label->GetText().ToString()!=String) Label->SetText(FText::FromString(String));
    }

    void Bar(UWidgetTree* Tree,FName Name,float Width,float Fraction)
    {
        if (auto* Box=Tree->FindWidget(Name))
            if (auto* Slot=Cast<UCanvasPanelSlot>(Box->Slot))
                Slot->SetSize({Width*FMath::Clamp(Fraction,0.f,1.f),Slot->GetSize().Y});
    }

    constexpr const TCHAR* Gauges[]={TEXT("ScanHP"),TEXT("ScanMP"),TEXT("ScanST")};
    constexpr const TCHAR* Fills[]={TEXT("ScanHPBar"),TEXT("ScanMPBar"),TEXT("ScanSTBar")};
    constexpr const TCHAR* Stats[]={TEXT("ScanATK"),TEXT("ScanDEF"),TEXT("ScanMAT"),TEXT("ScanMDF"),TEXT("ScanHIT"),TEXT("ScanSPD")};
    constexpr const TCHAR* Groups[]={TEXT("ScanWeak"),TEXT("ScanResist"),TEXT("ScanNull"),TEXT("ScanAbsorb")};

    void Build(UReditusBattleHUDWidget& HUD)
    {
        auto* Canvas=Card(HUD,TEXT("AnalyzePanel"),560,461,{.035f,.085f},{.492f,.785f},true);
        if (!Canvas) return;
        FLayout L{HUD,Canvas};
        L.Rect(0,0,560,461,{.009f,.012f,.024f,.965f});
        L.Rect(0,0,560,3,Gold);
        L.Rect(0,3,5,75,Gold);
        L.Text(22,9,360,23,14,Gold,TEXT("ANALYZE    /    ENEMY DATA"));
        L.Text(22,31,410,42,28,Ivory,TEXT(""),TEXT("ScanName"));
        L.Text(440,31,98,42,22,Gold,TEXT(""),TEXT("ScanLevel"),true);
        const TCHAR* Resources[]={TEXT("HP"),TEXT("MP"),TEXT("STAMINA")};
        const FLinearColor Colors[]={Aqua,Blue,Gold};
        for (int i=0;i<3;++i)
        {
            const int Y=81+28*i;
            L.Text(22,Y,94,24,16,Colors[i],Resources[i]);
            L.Rect(117,Y+8,234,8,{.065f,.08f,.115f});
            L.Rect(117,Y+8,234,8,Colors[i],Fills[i]);
            L.Text(359,Y,179,24,17,Ivory,TEXT(""),Gauges[i],true);
        }
        const TCHAR* Labels[]={TEXT("P. ATK"),TEXT("P. DEF"),TEXT("M. ATK"),TEXT("M. DEF"),TEXT("HIT"),TEXT("SPD")};
        for (int i=0;i<6;++i)
        {
            const int X=14+269*(i%2),Y=174+34*(i/2);
            L.Rect(X,Y,263,31,{.032f,.044f,.069f});
            L.Text(X+10,Y,92,31,16,Muted,Labels[i]);
            L.Text(X+104,Y,149,31,18,Ivory,TEXT(""),Stats[i],true);
        }
        const TCHAR* Types[]={TEXT("WEAK"),TEXT("RESISTS"),TEXT("IMMUNE"),TEXT("ABSORBS")};
        const FLinearColor TypeColors[]={Rose,Blue,Muted,Aqua};
        for (int i=0;i<4;++i)
        {
            const int Y=286+i*32;
            L.Rect(22,Y+5,4,18,TypeColors[i]);
            L.Text(37,Y,101,28,15,TypeColors[i],Types[i]);
            L.Text(140,Y,398,28,17,Ivory,TEXT(""),Groups[i]);
        }
        L.Rect(22,418,516,1,{.17f,.18f,.21f});
        L.Text(22,423,376,31,14,Muted,TEXT("Other affinities take normal damage."));
        L.Text(407,423,131,31,14,Gold,TEXT(""),TEXT("ScanTime"),true);
        L.Rect(0,458,560,3,Gold,TEXT("ScanDuration"));
    }

    void Refresh(UReditusBattleHUDWidget& HUD,AActor* Controller,UObject* Battle)
    {
        UWidgetTree* Tree=HUD.WidgetTree;
        if (!Tree || !Tree->RootWidget) return;
        auto* Panel=FindObjectFast<UScaleBox>(Tree,TEXT("AnalyzePanel"));
        UObject* Skill=ObjectValue(Controller,TEXT("currentSkill"));
        const float Left=IsValid(Battle) ? SecondsLeft(Skill,HUD.GetWorld()) : 0.f;
        auto* Unit=Left>0 ? Cast<AActor>(ObjectValue(Controller,TEXT("currentTargetUnit"))) : nullptr;
        if (!IsValid(Unit) || !Actors(Battle,TEXT("enemyUnits")).Contains(Unit))
        {
            if (Panel) Panel->SetVisibility(ESlateVisibility::Collapsed);
            return;
        }
        if (!Panel)
        {
            Build(HUD);
            Panel=FindObjectFast<UScaleBox>(Tree,TEXT("AnalyzePanel"));
            if (!Panel) return;
        }
        Panel->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto Int=[Unit](FName Name){return static_cast<int32>(Number(Unit,Name));};
        const FText EnemyName=Title(Unit);
        Value(Tree,TEXT("ScanName"),EnemyName.IsEmpty() ? NameValue(Unit,TEXT("EnemyID")).ToString() : EnemyName.ToString());
        Value(Tree,TEXT("ScanLevel"),FString::Printf(TEXT("Lv. %d"),Int(TEXT("level"))));
        const int Now[]={Int(TEXT("currentHP")),Int(TEXT("currentMP")),Int(TEXT("CurrentStamina"))};
        const int Max[]={Int(TEXT("maxHP")),Int(TEXT("maxMP")),Int(TEXT("MaxStamina"))};
        for (int i=0;i<3;++i)
        {
            Value(Tree,Gauges[i],FString::Printf(TEXT("%d / %d"),Now[i],Max[i]));
            Bar(Tree,Fills[i],234,Max[i]>0 ? float(Now[i])/Max[i] : 0.f);
        }
        Value(Tree,Stats[0],Range(Int(TEXT("minAttack")),Int(TEXT("maxAttack"))));
        Value(Tree,Stats[1],FString::FromInt(Int(TEXT("defense"))));
        Value(Tree,Stats[2],Range(Int(TEXT("minMagicalAttack")),Int(TEXT("maxMagicalAttack"))));
        Value(Tree,Stats[3],FString::FromInt(Int(TEXT("magicalDefense"))));
        Value(Tree,Stats[4],FString::FromInt(Int(TEXT("hit"))));
        Value(Tree,Stats[5],FString::FromInt(Int(TEXT("speed"))));
        auto* Map=CastField<FMapProperty>(Property(Unit,TEXT("Element Affinity")));
        auto Enum=[](FProperty* P)->UEnum* {
            if (auto* En=CastField<FEnumProperty>(P)) return En->GetEnum();
            if (auto* Byte=CastField<FByteProperty>(P)) return Byte->Enum;
            return nullptr;
        };
        const auto* Data=Map && Enum(Map->KeyProp)==StaticEnum<E>() && Enum(Map->ValueProp)==StaticEnum<R>()
            ? Map->ContainerPtrToValuePtr<TMap<E,R>>(Unit) : nullptr;
        constexpr R Responses[]={R::Weak,R::Resist,R::Null,R::Absorb};
        for (int i=0;i<4;++i) Value(Tree,Groups[i],Data ? Elements(*Data,Responses[i]) : TEXT("Unknown"));
        Value(Tree,TEXT("ScanTime"),FString::Printf(TEXT("%d s"),FMath::CeilToInt(Left)));
        Bar(Tree,TEXT("ScanDuration"),560,Left/10.f);
    }
}
