#include "ReditusWebTrap.h"
#include "ReditusTableBuffLibrary.h"
#include "ProceduralMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace SilkSnare
{
    const FName HeldTag(TEXT("SilkWebHeld"));
    // Only update positions on capture and rearm. UV2 keeps the rock stays
    // fixed and the same bend weight on the two edges of each filament.
    void SetTension(UProceduralMeshComponent* Mesh,bool Caught)
    {
        const auto* Section=Mesh->GetProcMeshSection(0);
        if (!Section) return;
        TArray<FVector> Points;
        TArray<FVector2D> Flex;
        Points.Reserve(Section->ProcVertexBuffer.Num());
        Flex.Reserve(Section->ProcVertexBuffer.Num());
        const float Tension=Caught ? 1.f : 0.f;
        for (const auto& V : Section->ProcVertexBuffer)
        {
            Points.Add(V.Position+FVector(0,62,20)*((Tension-V.UV2.Y)*V.UV2.X));
            Flex.Emplace(V.UV2.X,Tension);
        }
        Mesh->UpdateMeshSection(0,Points,{},{},{},Flex,{},{},{});
    }
    bool Flag(const UObject* Obj,FName Name)
    {
        auto* Prop=IsValid(Obj) ? FindFProperty<FBoolProperty>(Obj->GetClass(),Name) : nullptr;
        return Prop && Prop->GetPropertyValue_InContainer(Obj);
    }
    bool Exploring(APlayerController* PC)
    {
        if (PC->IsMoveInputIgnored() || PC->IsPaused()) return false;
        for (FName N : {FName("IsSequence"),FName("isInputBlocked"),FName("InDialogue"),FName("In Dialogue"),FName("CanDeployWaypoint")})
            if (Flag(PC,N)) return false;
        auto* State=FindFProperty<FByteProperty>(PC->GetClass(),TEXT("gameState"));
        return !State || !State->Enum || State->GetPropertyValue_InContainer(PC)==State->Enum->GetValueByNameString(TEXT("NewEnumerator0"));
    }
}

AReditusWebTrap::AReditusWebTrap()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Foot"));
    Filaments=CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Filaments"),true);
    Filaments->SetFlags(RF_Transient);
    Filaments->SetupAttachment(RootComponent);
    Filaments->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Filaments->SetGenerateOverlapEvents(false);
    Filaments->SetCanEverAffectNavigation(false);
    Filaments->SetCastShadow(false);
    // Keep placement visible in the editor. Contact is tested independently of rendering.
    Filaments->SetHiddenInGame(true);
    InputPriority=1200;
    bBlockInput=true;
}

void AReditusWebTrap::PreRegisterAllComponents()
{
    Super::PreRegisterAllComponents();
    // A streamed level does not rerun the construction script. Rehydrate the
    // ribbons from the saved weave and anchors before creating the scene proxy.
    if (SilkMaterial && Filaments->GetNumSections()==0) SpinWeb();
}

void AReditusWebTrap::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    SpinWeb();
}

void AReditusWebTrap::SpinWeb()
{
    Filaments->SetMaterial(0,SilkMaterial);
    // One draw section per trap. UV0 measures distance across and along each
    // strand in cm. UV1 gives its radius and a unique phase for the highlights.
    TArray<FVector> Verts;
    TArray<FVector2D> SilkUV, Profile, Flex;
    TArray<int32> Faces;
    FRandomStream Rng(WeaveSeed);
    const float Stretch=FMath::Max(.1f,FMath::Abs(GetActorScale3D().X));
    const float Height=FMath::Max(.1f,FMath::Abs(GetActorScale3D().Z));
    auto Thread=[&](FVector A,FVector B,FVector Bow,float Radius,int32 Steps)
    {
        const int32 Start=Verts.Num();
        const float Phase=Rng.FRand();
        float Length=0.f;
        FVector Prev=A;
        for (int32 I=0; I<=Steps; ++I)
        {
            const float T=float(I)/Steps;
            const FVector Point=FMath::Lerp(A,B,T)+Bow*(4.f*T*(1.f-T));
            const FVector Derivative=(B-A)+Bow*(4.f-8.f*T);
            FVector Side=FVector(-Derivative.Z*Height,0,Derivative.X*Stretch).GetSafeNormal();
            Side.X/=Stretch;
            Side.Z/=Height;
            Length+=((Point-Prev)*GetActorScale3D()).Size();
            Prev=Point;
            // Fade the pull out to zero at the stone and floor ties.
            const float Free=FMath::Clamp(1.f-FMath::Square(Point.X/108.f)-FMath::Square((Point.Z-78.f)/78.f),0.f,1.f);
            for (float Offset : {-2.4f,2.4f})
            {
                Verts.Add(Point+Side*Offset);
                SilkUV.Emplace(Offset,Length);
                Profile.Emplace(Radius,Phase);
                Flex.Emplace(FMath::Min(Free*1.7f,1.f),0.f);
            }
            if (I>0)
            {
                const int32 K=Start+2*I;
                Faces.Append({K-2,K-1,K,K,K-1,K+1});
            }
        }
    };
    const bool Torn=Weave==ESilkWeave::Torn;
    const bool Veil=Weave==ESilkWeave::Veil;
    const int32 Count=Veil ? 20 : 16;
    const int32 Rings=Veil ? 10 : 8;
    const FVector Hub(Rng.FRandRange(-12,12),9.f,Rng.FRandRange(74,92));
    TArray<FVector> Rim;
    for (int32 I=0; I<Count; ++I)
    {
        const float Angle=(I+Rng.FRandRange(-.19f,.19f))*2.f*PI/Count;
        const float X=FMath::Cos(Angle);
        const float Z=FMath::Sin(Angle);
        const float Radius=Rng.FRandRange(.89f,1.04f);
        Rim.Emplace(98.f*X*Radius,-Z*15.f+Rng.FRandRange(-7,7),83.f+Z*74.f*Radius+X*7.f);
    }
    const int32 Tear=Rng.RandRange(0,Count-1);
    auto Node=[&](int32 I,int32 J)
    {
        const float T=float(J)/Rings;
        return FMath::Lerp(Hub,Rim[I%Count],T)+FVector(0,-6,-2)*(4*T*(1-T));
    };
    for (int32 I=0; I<Count; ++I)
    {
        const int32 Sector=(I-Tear+Count)%Count;
        Thread(Hub,Rim[I],FVector(0,-6,-2),Rng.FRandRange(.36f,.51f),Rings);
        for (int32 J=1; J<=Rings; ++J)
        {
            // Break a few neighboring spans together, keeping the frame intact.
            if (J<Rings && ((Torn && Sector<3 && J>2+Sector) || (J>2 && Rng.FRand()<(Veil?.025f:.065f)))) continue;
            const FVector A=Node(I,J), B=Node(I+1,J);
            const FVector In=(Hub-(A+B)*.5f).GetSafeNormal();
            const FVector Bow=In*(FVector::Dist(A,B)*Rng.FRandRange(.08f,.16f))+FVector(0,0,-.21f*J);
            Thread(A,B,Bow,J==Rings?.43f:Rng.FRandRange(.22f,.34f),4);
        }
    }
    // Load-bearing lines run from the orb to the rocks and the cave floor.
    for (int32 Sign : {-1,1})
    {
        const FVector Anchor=Sign<0 ? LeftTie : RightTie;
        const FVector Tie=FMath::Lerp(FVector(106*Sign,-6,146),Anchor,.075f);
        Thread(Tie,Anchor,FVector(0,0,-FMath::Min(24.f,.06f*FVector::Dist(Tie,Anchor))),.33f,10);
        const int32 Side=Sign<0 ? Count/2 : 0;
        Thread(Rim[Side],Tie,FVector(0,4,-6),.54f,8);
        Thread(Rim[Side+Sign*2],Tie,FVector(0,3,-9),.46f,8);
        Thread(Rim[Side+Sign*(Count/4-1)],Tie,FVector(0,1,-8),.38f,8);
        Thread(Rim[(Side-Sign*2+Count)%Count],FVector(105*Sign,8,0),FVector(0,-3,-4),.45f,6);
        Thread(Rim[3*Count/4+Sign],FVector(53*Sign,-9,0),FVector(0,2,-3),.38f,5);
    }
    Filaments->CreateMeshSection(0,Verts,Faces,{},SilkUV,Profile,Flex,{},{},{},false);
}

bool AReditusWebTrap::Within(ACharacter* Pawn,float Margin) const
{
    const auto* Capsule=Pawn->GetCapsuleComponent();
    const FVector Foot=Pawn->GetActorLocation()-FVector(0,0,Capsule->GetScaledCapsuleHalfHeight());
    const FVector Delta=GetActorTransform().InverseTransformPosition(Foot);
    return FMath::Abs(Delta.X)<=79.f+Margin && FMath::Abs(Delta.Y)<=28.f+Margin &&
        Delta.Z>=-43.f-Margin && Delta.Z<122.f+Margin;
}

void AReditusWebTrap::Snag(APlayerController* PC,ACharacter* Pawn)
{
    Captured=PC;
    Lead=Pawn;
    Pawn->Tags.AddUnique(SilkSnare::HeldTag);
    Pawn->StopJumping();
    Pawn->GetCharacterMovement()->StopMovementImmediately();
    Presses=0;
    Transition=0;
    bInContact=false;
    EnableInput(PC);
    if (InputComponent->KeyBindings.Num()==0)
        for (const FKey& Key : {EKeys::X,EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Left})
            InputComponent->BindKey(Key,IE_Pressed,this,&AReditusWebTrap::Struggle);
    // Pull the strands towards the camera as they tighten over the leader.
    SilkSnare::SetTension(Filaments,true);
    Filaments->SetHiddenInGame(false);
    if (auto* Viewport=GetWorld()->GetGameViewport())
    {
        Prompt=SNew(SOverlay).Visibility(EVisibility::HitTestInvisible)
            +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(0,0,0,84)
            [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                .BorderBackgroundColor(FLinearColor(.48f,.31f,.10f)).Padding(2)
                [SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
                    .BorderBackgroundColor(FLinearColor(.012f,.010f,.026f,.98f)).Padding(FMargin(22,10))
                    [SAssignNew(Counter,STextBlock).Font(FCoreStyle::GetDefaultFontStyle("Bold",16))
                        .Justification(ETextJustify::Center).ColorAndOpacity(FLinearColor(1.f,.84f,.50f))]]];
        Viewport->AddViewportWidgetContent(Prompt.ToSharedRef(),1006);
        ShowProgress();
    }
}

void AReditusWebTrap::ShowProgress()
{
    if (Counter) Counter->SetText(FText::Format(NSLOCTEXT("Reditus","SilkEscape",
        "WEBBED   {0} / {1}\nMash X or Space to break free"),Presses,PressesToEscape));
}

void AReditusWebTrap::Struggle()
{
    if (!Captured.IsValid() || bInContact || !SilkSnare::Exploring(Captured.Get())) return;
    if (++Presses>=PressesToEscape) Release();
    else ShowProgress();
}

void AReditusWebTrap::HidePrompt()
{
    if (Captured.IsValid()) DisableInput(Captured.Get());
    if (Prompt && GetWorld() && GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Prompt.ToSharedRef());
    Prompt.Reset();
    Counter.Reset();
}

void AReditusWebTrap::Release()
{
    HidePrompt();
    if (Lead.IsValid()) Lead->Tags.Remove(SilkSnare::HeldTag);
    Lead.Reset();
    Captured.Reset();
    bInContact=false;
    // Torn silk cannot grab a fleeing party again. Rearm only when they leave the site.
    bSpent=true;
    Filaments->SetHiddenInGame(true);
}

void AReditusWebTrap::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Pawn=PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
    if (Captured.IsValid())
    {
        // EnemyNPC owns the normal encounter transition. Retain the snare until
        // StartATB consumes it, even if the battle camera moves or loses its pawn.
        if (!SilkSnare::Exploring(Captured.Get()))
        {
            if (!bInContact) { bInContact=true; HidePrompt(); }
            Transition+=DeltaSeconds;
            if (Transition>12.f) Release();
            return;
        }
        if (bInContact || !Pawn || Pawn!=Lead.Get() || !Within(Pawn,55.f)) { Release(); return; }
        Pawn->GetCharacterMovement()->StopMovementImmediately();
        return;
    }
    if (Captured.IsStale() || Lead.IsValid()) { Release(); return; }
    if (!Pawn) return;
    if (bSpent)
    {
        if (!Within(Pawn,95.f) && SilkSnare::Exploring(PC))
        {
            bSpent=false;
            SilkSnare::SetTension(Filaments,false);
        }
        return;
    }
    if (Within(Pawn,0) && SilkSnare::Exploring(PC) && Pawn->GetCharacterMovement()->IsMovingOnGround() &&
        !Pawn->ActorHasTag(SilkSnare::HeldTag))
        Snag(PC,Pawn);
}

void AReditusWebTrap::BeginEncounter(AActor* Battle,AActor* Enemy,const TArray<AActor*>& Party)
{
    UWorld* World=Battle ? Battle->GetWorld() : nullptr;
    if (!World || !World->IsGameWorld()) return;
    for (TActorIterator<AReditusWebTrap> It(World);It;++It)
    {
        if (!It->Captured.IsValid() || It->Captured.Get()!=World->GetFirstPlayerController()) continue;
        It->Release();
        const int32 Applied=UReditusTableBuffLibrary::ApplyWebTrapSlow(Enemy,Party,It->StatusTable);
        UE_LOG(LogTemp,Log,TEXT("Silk Hollow: web applied Slow to %d of %d opening party members"),Applied,Party.Num());
        break;
    }
}

void AReditusWebTrap::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Captured.IsValid() || Lead.IsValid() || Prompt) Release();
    Super::EndPlay(Reason);
}
