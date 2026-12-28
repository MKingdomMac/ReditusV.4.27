#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/PlayerController.h"
#include "PaperFlipbookComponent.h"
#include "EngineUtils.h"
#include "RediitRebuildView.h"

// Per local player, and restricted to the alternate version of Rediit Camp.
// No change to capsule dimensions, movement speed, item triggers or cinematic characters.
struct FRediitRoomView
{
    TWeakObjectPtr<APlayerController> Controller;
    TUniquePtr<FRediitRebuildView> Rebuild;
    TWeakObjectPtr<APawn> Walker;
    TWeakObjectPtr<USpringArmComponent> Boom;
    TWeakObjectPtr<UCameraComponent> Camera;
    TWeakObjectPtr<AActor> Canvas;
    TArray<TWeakObjectPtr<AActor>> Tents;
    struct FFigure
    {
        TWeakObjectPtr<UPaperFlipbookComponent> Image;
        FVector Scale;
        FVector Location;
        float FeetOffset;
    };
    TArray<FFigure> Figures;
    float Blend=0, OutdoorArm=800, Vignette=0;
    bool OverrideVignette=false, ClaimedCanvas=false, Lodge=false;

    explicit FRediitRoomView(APlayerController* PC) : Controller(PC)
    {
        if (PC->GetWorld()->GetMapName().EndsWith(TEXT("NewRediitCampV2")) ||
            PC->GetWorld()->GetMapName().EndsWith(TEXT("RediitCampOverlook")))
            Rebuild=MakeUnique<FRediitRebuildView>(PC);
        for (TActorIterator<AActor> It(PC->GetWorld()); It; ++It)
        {
            if (!Rebuild && It->ActorHasTag(TEXT("RB_Hearth")) && PC->GetWorld()->GetMapName().EndsWith(TEXT("RediitCampV2")))
                Rebuild=MakeUnique<FRediitRebuildView>(PC);
            if (It->ActorHasTag(TEXT("RC_Canvas"))) Tents.Add(*It);
            if (!It->ActorHasTag(TEXT("RC_Leave"))) continue;
            // The step mesh marks the return. Exclude the door art from this view once,
            // keeping the actor, interaction sphere and floating marker in the scene.
            TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
            for (UPrimitiveComponent* Part : Parts)
            {
                const FString Name=Part->GetName();
                if (Name.Contains(TEXT("Billboard")) || Name.Contains(TEXT("Interaction")) ||
                    Name.Contains(TEXT("Widget")) || Name.Contains(TEXT("Icon"))) continue;
                PC->HiddenPrimitiveComponents.AddUnique(Part);
            }
        }
    }
    void Release()
    {
        if (ClaimedCanvas && Controller.IsValid() && Canvas.IsValid())
            Controller->HiddenActors.RemoveSingle(Canvas.Get());
        for (const auto& F : Figures)
            if (F.Image.IsValid())
            {
                F.Image->SetRelativeScale3D(F.Scale);
                F.Image->SetRelativeLocation(F.Location);
            }
        Figures.Reset();
        if (Camera.IsValid())
        {
            auto& Settings=Camera->PostProcessSettings;
            Settings.VignetteIntensity=Vignette;
            Settings.bOverride_VignetteIntensity=OverrideVignette;
        }
        if (Boom.IsValid()) Boom->TargetArmLength=OutdoorArm;
        Camera.Reset(); Boom.Reset(); Canvas.Reset(); Walker.Reset();
        Blend=0; ClaimedCanvas=false; Lodge=false;
    }
    ~FRediitRoomView() { Release(); }
    static void MatchDoorFocus(APawn* P, bool Interior)
    {
        // DoorBase uses an alternating output. Independent doors need the same focus on every visit.
        if (!IsValid(P)) return;
        const TCHAR* Event=Interior ? TEXT("RemoveTilt") : TEXT("AddTilt");
        UFunction* Fn=P->FindFunction(FName(Event));
        if (!Fn) Fn=P->FindFunction(FName(Interior ? TEXT("Remove Tilt") : TEXT("Add Tilt")));
        if (Fn && Fn->ParmsSize==0) P->ProcessEvent(Fn,nullptr);
    }
    void Enter(APawn* P, AActor* Tent, USpringArmComponent* Arm)
    {
        Walker=P; Boom=Arm; Canvas=Tent; Lodge=!Tent;
        if (Lodge) MatchDoorFocus(P,true);
        if (Tent && !Controller->HiddenActors.Contains(Tent))
        {
            Controller->HiddenActors.Add(Tent);
            ClaimedCanvas=true;
        }
        Camera=P->FindComponentByClass<UCameraComponent>();
        if (Camera.IsValid())
        {
            auto& Settings=Camera->PostProcessSettings;
            Vignette=Settings.VignetteIntensity;
            OverrideVignette=Settings.bOverride_VignetteIntensity;
        }
        // Only exploration flipbooks. Never scale the separate stand-ins bound by Sequencer.
        const FVector Centre=Tent ? Tent->GetActorLocation()-FVector(0,315,0) : P->GetActorLocation();
        for (TActorIterator<AActor> It(P->GetWorld()); It; ++It)
        {
            AActor* Actor=*It;
            if (Actor!=P && !Actor->ActorHasTag(TEXT("RC_Resident"))) continue;
            if (Actor!=P && (Lodge ? Actor->GetActorLocation().Z<28500 : FVector::DistSquared(Actor->GetActorLocation(),Centre)>FMath::Square(405.f))) continue;
            if (auto* Sprite=Actor->FindComponentByClass<UPaperFlipbookComponent>())
            {
                if (!Sprite->GetAttachParent()) continue;
                const float Base=Sprite->Bounds.Origin.Z-Sprite->Bounds.BoxExtent.Z;
                const float D=Sprite->GetComponentLocation().Z-Base;
                const float Z=FMath::Max(0.01f, FMath::Abs(Sprite->GetAttachParent()->GetComponentScale().Z));
                Figures.Add({Sprite, Sprite->GetRelativeScale3D(), Sprite->GetRelativeLocation(), FMath::Clamp(D/Z,0.f,170.f)});
            }
        }
    }
    void Tick(APawn* P,bool Cinematic,float Delta)
    {
        if (Rebuild) { Rebuild->Tick(P,Cinematic,Delta); return; }
        if (!Controller.IsValid() || !IsValid(P) || Cinematic || P!=Controller->GetViewTarget() || P->IsHidden())
        {
            if (Boom.IsValid()) Release();
            return;
        }
        if (Walker.IsValid() && Walker.Get()!=P) Release();
        auto* Arm=P->FindComponentByClass<USpringArmComponent>();
        if (!Arm) return;
        const FVector Pos=P->GetActorLocation();
        const bool InHouse=Pos.Z>28500 && Pos.Z<31000 && FMath::Abs(Pos.X-20200)<1200 && FMath::Abs(Pos.Y+9250)<800;
        AActor* Tent=nullptr;
        for (const auto& Candidate : Tents)
        {
            if (!Candidate.IsValid()) continue;
            const auto Local=Pos-Candidate->GetActorLocation();
            const bool Current=Canvas==Candidate;
            if (FMath::Abs(Local.Z)<270 && FMath::Abs(Local.X)<(Current ? 435 : 384) &&
                Local.Y<(Current ? 48 : -22) && Local.Y>-740)
            { Tent=Candidate.Get(); break; }
        }
        if (!Boom.IsValid() && !Tent && !InHouse)
        {
            if (Arm->TargetArmLength>640 && Arm->TargetArmLength<1200) OutdoorArm=Arm->TargetArmLength;
            else if (Arm->TargetArmLength==500.f && Pos.Z<0) Arm->TargetArmLength=OutdoorArm;
            return;
        }
        if ((Tent || InHouse) && (Canvas.Get()!=Tent || Lodge!=InHouse))
        {
            Release();
            Enter(P,Tent,Arm);
        }
        const bool Inside=Tent || InHouse;
        Blend=FMath::FInterpConstantTo(Blend,Inside?1.f:0.f,Delta,4.5f);
        if (!Inside && Blend<=0.f) { if (Lodge) MatchDoorFocus(P,false); Release(); return; }
        const float Alpha=FMath::SmoothStep(0.f,1.f,Blend);
        const float Ratio=FMath::Lerp(1.f,Lodge ? .8f : .675f,Alpha);
        Arm->TargetArmLength=OutdoorArm*Ratio;
        if (Camera.IsValid())
        {
            auto& Settings=Camera->PostProcessSettings;
            Settings.bOverride_VignetteIntensity=true;
            Settings.VignetteIntensity=FMath::Lerp(Vignette,0.88f,Alpha);
        }
        for (const auto& F : Figures)
            if (F.Image.IsValid())
            {
                F.Image->SetRelativeScale3D(F.Scale*Ratio);
                F.Image->SetRelativeLocation(F.Location-FVector(0,0,F.FeetOffset*(1.f-Ratio)));
            }
    }
};
