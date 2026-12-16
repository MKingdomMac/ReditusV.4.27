#include "ReditusRefuge.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Blueprint/UserWidget.h"
#include "UObject/UObjectIterator.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PaperFlipbookComponent.h"
#include "PaperFlipbook.h"

namespace Vehere
{
    enum Room {Bar,Shops,Bunks,Lookout,Archive,Infirmary,Street,NightSky,Count};
    constexpr float Step=4096.f, Width=2176.f, Height=1224.f;
    constexpr float CameraZ=Height*.22f/.8660254f;
    constexpr float StairEnd=-832.f, Rise=219.f;
    float StairBase(int32 Id){return Id==Bar?-405.f:-286.f;}
    FVector Centre(int32 Id){return FVector(Id*Step,0,0);}
    float StairX(int32 Id){return Id==Bar?828.f:941.f;}
    FVector Frame(int32 Id){return Centre(Id)+FVector(0,0,CameraZ);}
    const FRotator View(-30,-90,0);
}
using namespace Vehere;

AReditusRefuge::AReditusRefuge()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("RefugeOrigin"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Quad(TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto Box=[&](FName Name,FVector C,FVector Ext,FRotator Rot=FRotator::ZeroRotator){
        auto* B=CreateDefaultSubobject<UBoxComponent>(Name);
        B->SetupAttachment(RootComponent);
        B->SetRelativeLocationAndRotation(C,Rot);
        B->InitBoxExtent(Ext);
        B->SetCollisionProfileName(TEXT("BlockAll"));
        B->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Increase,48.f));
        B->SetCanEverAffectNavigation(false);
        B->SetGenerateOverlapEvents(false);
    };
    const TCHAR* Panels[]={TEXT("Vehere"),TEXT("TradingHall"),TEXT("GuestRooms"),TEXT("Terrace"),TEXT("HiddenStudy"),TEXT("PrivateBedroom"),TEXT("InnEntrance"),TEXT("TerraceAfterDark")};
    for(int32 Id=0;Id<Count;++Id)
    {
        auto* Plane=CreateDefaultSubobject<UStaticMeshComponent>(FName(Panels[Id]));
        Plane->SetupAttachment(RootComponent);
        Plane->SetStaticMesh(Quad.Object);
        Plane->SetRelativeLocationAndRotation(Frame(Id)+View.Vector()*1970.f,FRotator(0,0,60));
        Plane->SetRelativeScale3D(FVector(Width*.0101f,Height*.0101f,1));
        Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Plane->SetCastShadow(false);
        Rooms.Add(Plane);
        auto Solid=[&](const TCHAR* Label,float X1,float X2,float Y1,float Y2){
            const FName Key(*FString::Printf(TEXT("F%d_%s"),Id,Label));
            Box(Key,Centre(Id)+FVector((X1+X2)*.5f,(Y1+Y2)*.5f,190),FVector((X2-X1)*.5f,(Y2-Y1)*.5f,225));
        };
        Box(FName(*FString::Printf(TEXT("Floor%d"),Id)),Centre(Id)+FVector(0,65,-25),{1060,535,25});
        Solid(TEXT("West"),-1060,-998,-900,630);
        Solid(TEXT("East"),1004,1060,-900,630);
        Solid(TEXT("Front"),-1060,1060,527,610);
        if(Id<=Bunks)
        {
            const FVector A(StairX(Id),StairBase(Id),0),B(StairX(Id),StairEnd,Rise);
            const FRotator Pitch=(B-A).Rotation();
            const FRotator Yaw(0,Pitch.Yaw,0);
            const float Half=Id==Bar?145.f:87.f;
            const FVector Mid=Centre(Id)+(A+B)*.5f;
            const FName Key(*FString::Printf(TEXT("StairFlight%d"),Id));
            Box(Key,Mid-Pitch.RotateVector({0,0,12}),{(B-A).Size()*.5f+12,Half+6,12},Pitch);
            for(int Side:{-1,1})
            {
                FVector Offset=Yaw.RotateVector({0,Side*(Half+5),185});
                Box(FName(*FString::Printf(TEXT("Rail%d_%d"),Id,Side)),Mid+Offset,{(B-A).Size2D()*.5f+8,6,232},Yaw);
            }
            Solid(TEXT("Landing"),-1050,1050,-943,-853);
            Solid(TEXT("Wall"),-1050,A.X-Half,-405,Id==Bar?-372.f:-351.f);
            // Access to the flight is from the foot. Close the gap behind the counter.
            Solid(TEXT("Back"),-1050,A.X-Half,-902,-398);
            if(Id==Bar)
            {
                Solid(TEXT("Counter"),-842,-239,-431,-342);
                Solid(TEXT("LeftTable"),-1022,-532,310,563);
                Solid(TEXT("RightTable"),548,1024,332,563);
                Solid(TEXT("Stools"),-498,-175,-376,-327);
            }
            if(Id==Shops)Solid(TEXT("Shops"),-700,813,-380,-333);
            if(Id==Bunks)Solid(TEXT("Beds"),-723,830,-390,-325);
        }
        else if(Id==Street)
        {
            Solid(TEXT("Frontage"),-1050,1050,-470,-28);
            Solid(TEXT("MasonryLeft"),-1020,-578,-70,154);
            Solid(TEXT("MasonryRight"),635,1030,-89,96);
        }
        else if(Id==Lookout||Id==NightSky)
        {
            Solid(TEXT("Parapet"),-1050,1050,-450,-225);
            Solid(TEXT("Flag"),815,1020,-245,-120);
        }
        else if(Id==Infirmary)
        {
            Solid(TEXT("Back"),-1050,1050,-468,-388);
            Solid(TEXT("Bedstead"),-683,-10,-427,-319);
            Solid(TEXT("ChairAndTrunk"),128,804,-433,-367);
        }
        else
        {
            Solid(TEXT("Vault"),-1050,1050,-457,-285);
            Solid(TEXT("Desk"),-211,373,-320,-230);
            Solid(TEXT("Safe"),654,987,-320,-232);
        }
    }
    Interior=Rooms[0];
    // Reproject a patch of the quilt in front of the resting flipbook.
    // Its depth puts it behind anyone standing alongside the bed.
    Quilt=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Quilt"));
    Quilt->SetupAttachment(RootComponent);
    Quilt->SetStaticMesh(Quad.Object);
    Quilt->SetRelativeLocationAndRotation(Centre(Infirmary)+FVector(-385,-447,72),FRotator(0,0,60));
    Quilt->SetRelativeScale3D(FVector(1.83f,1.45f,1));
    Quilt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Quilt->SetCastShadow(false);
    RoomCamera=CreateDefaultSubobject<UCameraComponent>(TEXT("RoomCamera"));
    RoomCamera->SetupAttachment(RootComponent);
    RoomCamera->SetRelativeLocationAndRotation(Frame(Infirmary)-View.Vector()*2910.f,View);
    RoomCamera->ProjectionMode=ECameraProjectionMode::Orthographic;
    RoomCamera->OrthoWidth=Width;
    RoomCamera->bConstrainAspectRatio=true;
    RoomCamera->AspectRatio=16.f/9;
    auto& PP=RoomCamera->PostProcessSettings;
    PP.bOverride_AutoExposureMinBrightness=PP.bOverride_AutoExposureMaxBrightness=true;
    PP.AutoExposureMinBrightness=PP.AutoExposureMaxBrightness=1;
    PP.bOverride_VignetteIntensity=true;
    PP.VignetteIntensity=.42f;
    PP.bOverride_BloomIntensity=true;
    PP.BloomIntensity=.44f;
    auto AddLight=[&](FName Key,FRotator Facing,float Lux,FLinearColor Color){
        auto* Light=CreateDefaultSubobject<UDirectionalLightComponent>(Key);
        Light->SetupAttachment(RootComponent);
        Light->SetMobility(EComponentMobility::Movable);
        Light->SetCastShadows(false);
        Light->SetRelativeRotation(Facing);
        Light->SetLightColor(Color);
        Light->SetIntensity(Lux);
    };
    AddLight("WindowLight",FRotator(-25,-72,0),5.0f,FLinearColor(1.f,.82f,.62f));
    AddLight("RoomFill",FRotator(-22,110,0),2.5f,FLinearColor(.7f,.78f,1.f));
    Hint=CreateDefaultSubobject<UTextRenderComponent>(TEXT("StairHint"));
    Hint->SetupAttachment(RootComponent);
    Hint->SetHorizontalAlignment(EHTA_Center);
    Hint->SetWorldSize(36.f);
    Hint->SetTextRenderColor(FColor(255,222,150));
    Hint->SetRelativeRotation(FRotator(30,90,0));
    Hint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Hint->SetVisibility(false);
    Recovery=CreateDefaultSubobject<UPaperFlipbookComponent>(TEXT("Caesar"));
    Recovery->SetupAttachment(RootComponent);
    Recovery->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Recovery->SetRelativeRotation(FRotator(0,0,-30));
    static ConstructorHelpers::FObjectFinder<UPaperFlipbook> Pose(TEXT("/Game/Flipbooks/OverworldPlayerCharacterFlipbooks/Ceaser/Poses/CaeserSleeping_FB.CaeserSleeping_FB"));
    if(Pose.Succeeded())Recovery->SetFlipbook(Pose.Object);
}

void AReditusRefuge::OnConstruction(const FTransform& T)
{
    Super::OnConstruction(T);
    if(Rooms.Num()!=Count)return;
    for(int I=1;I<Count;++I) Rooms[I]->SetMaterial(0,Interior->GetMaterial(0));
    Quilt->SetMaterial(0,Interior->GetMaterial(0));
    if(const auto* FB=Recovery->GetFlipbook())
    {
        const FBoxSphereBounds Bounds=FB->GetRenderBounds();
        const float Scale=200.f/FMath::Max(1.f,Bounds.BoxExtent.GetMax()*2);
        const FVector S(-Scale,Scale,Scale);
        const FQuat Pose=FRotator(0,0,-30).Quaternion()*FRotator(-40,0,0).Quaternion();
        Recovery->SetRelativeScale3D(S);
        const FVector Pillow=Centre(Infirmary)+FVector(-471,-608,78);
        Recovery->SetRelativeLocationAndRotation(Pillow-Pose.RotateVector(Bounds.Origin*S),Pose);
    }
    Recovery->SetVisibility(bShowPatient);
}

void AReditusRefuge::BeginPlay()
{
    Super::BeginPlay();
    if(Rooms.Num()!=Count)return;
    Backdrop=Interior->CreateDynamicMaterialInstance(0);
    if(Backdrop)
    {
        Quilt->SetMaterial(0,Backdrop);
        for(int I=1;I<Count;++I)Rooms[I]->SetMaterial(0,Backdrop);
    }
}

void AReditusRefuge::Aim(int32 Id)
{
    CurrentRoom=Id;
    RoomCamera->OrthoWidth=FMath::Clamp(ViewWidth,1800.f,Width);
    RoomCamera->SetRelativeLocationAndRotation(Frame(Id)-View.Vector()*2910.f,View);
}

void AReditusRefuge::Arrive(ACharacter* Hero,int32 Id,float X,float Y,float Z)
{
    const FVector Target=Centre(Id)+FVector(X,Y,Z+Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+3);
    Hero->GetCharacterMovement()->StopMovementImmediately();
    Hero->SetActorLocation(GetActorTransform().TransformPosition(Target),false,nullptr,ETeleportType::TeleportPhysics);
    Aim(Id);
    Cooldown=.38f;
    Hint->SetVisibility(false);
}

void AReditusRefuge::SetLookoutNight(bool Night)
{
    bNight=Night;
    if(CurrentRoom!=Lookout&&CurrentRoom!=NightSky)return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    if(auto* Hero=PC?Cast<ACharacter>(PC->GetPawn()):nullptr)
    {
        const FVector P=GetActorTransform().InverseTransformPosition(Hero->GetActorLocation())-Centre(CurrentRoom);
        Arrive(Hero,Night?NightSky:Lookout,P.X,P.Y);
    }
}

void AReditusRefuge::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    auto* Hero=PC?Cast<ACharacter>(PC->GetPawn()):nullptr;
    if(!Hero||!Hero->IsLocallyControlled())return;
    Recovery->SetVisibility(bShowPatient);
    if(!UseRoomCamera)return;
    if(!OutdoorMap.IsValid()&&(MapCheck-=Dt)<=0)
    {
        MapCheck=1.f;
        for(TObjectIterator<UUserWidget> It;It;++It)
        {
            if(It->GetClass()->GetFName()!=TEXT("BorderedMinimap_C")||!IsValid(*It)||It->GetWorld()!=GetWorld())continue;
            OutdoorMap=*It;
            It->SetVisibility(ESlateVisibility::Collapsed);
            break;
        }
    }
    const FVector Local=GetActorTransform().InverseTransformPosition(Hero->GetActorLocation());
    const int32 Id=FMath::Clamp(FMath::RoundToInt(Local.X/Step),0,int32(Count)-1);
    const FVector P=Local-Centre(Id);
    auto Flag=[&](FName K){
        auto* B=FindFProperty<FBoolProperty>(PC->GetClass(),K);
        return B&&B->GetPropertyValue_InContainer(PC);
    };
    Hint->SetVisibility(false);
    if(Flag("IsSequence"))return;
    if(!Entered)
    {
        Entered=true;
        Aim(Id);
        PC->SetViewTarget(this);
    }
    if(PC->GetViewTarget()!=this)return;
    Aim(Id);
    if(Backdrop)
    {
        float Foot=P.Z-Hero->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        Backdrop->SetVectorParameterValue("Footprint",FLinearColor(Local.X,P.Y,Foot,1.f));
    }
    if(PC->IsMoveInputIgnored()||Flag("isInputBlocked")||Flag("InDialogue"))return;
    if(P.Z<-100||P.Y>650||P.Y<-930||FMath::Abs(P.X)>1080)
    {
        Arrive(Hero,Id,0,150);
        bLeavingStairs=false;
        return;
    }
    Cooldown=FMath::Max(0.f,Cooldown-Dt);
    if(bLeavingStairs&&P.Y>-520)bLeavingStairs=false;
    if(bAtLanding&&(P.X>-752.f||Hero->GetLastMovementInputVector().Y>=-.08f))bAtLanding=false;
    if(Cooldown>0||!Hero->GetCharacterMovement()->IsMovingOnGround())return;
    const bool Press=PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
    const bool Back=Hero->GetLastMovementInputVector().Y<-.12f||Hero->GetVelocity().Y<-30.f;
    const auto Near=[&](float X,float Y,float Dist){return FMath::Abs(P.X-X)<Dist&&P.Y<Y;};
    auto Ask=[&](const TCHAR* Text,float X){
        Hint->SetRelativeLocation(Centre(Id)+FVector(X,50,425));
        Hint->SetText(FText::FromString(Text));
        Hint->SetVisibility(true);
        return Press;
    };
    if(Id<=Bunks&&P.Y<-769&&P.Z>162&&Back&&!bLeavingStairs)
    {
        int32 Next=Id==Bunks&&bNight?NightSky:Id+1;
        Arrive(Hero,Next,-892,-112);
        bAtLanding=true;
        return;
    }
    if(!bAtLanding&&(Id==Shops||Id==Bunks||Id==Lookout||Id==NightSky)&&Near(-901,Id==Lookout||Id==NightSky?-165.f:-270.f,112)&&Back)
    {
        const int32 Prev=Id==NightSky?Bunks:Id-1;
        const float EntryY=-679.f;
        Arrive(Hero,Prev,StairX(Prev),EntryY,Rise*(StairBase(Prev)-EntryY)/(StairBase(Prev)-StairEnd));
        bLeavingStairs=true;
        return;
    }
    if(Id==Bar&&!bAtLanding&&Near(-920,-284,87)&&Back)Arrive(Hero,Street,0,193);
    else if(Id==Street&&Near(-19,60,134)&&Back)
    {
        Arrive(Hero,Bar,-877,-64);
        bAtLanding=true;
    }
    else if(Id==Bunks)
    {
        if(Near(-595,-78,159)&&Ask(TEXT("[E / A]   Caesar's room"),-578))Arrive(Hero,Infirmary,-725,85);
        else if(Near(-148,-198,84)&&Ask(TEXT("[E / A]   Loose shelf"),-138))Arrive(Hero,Archive,-687,27);
    }
    else if(Id==Infirmary&&Near(-928,-263,117)&&Back)Arrive(Hero,Bunks,-583,-32);
    else if(Id==Archive&&Near(-768,-194,134)&&Back)Arrive(Hero,Bunks,-126,-43);
    else if((Id==Lookout||Id==NightSky)&&Near(0,-96,232)&&Ask(Id==NightSky?TEXT("[E / A]   Sunset"):TEXT("[E / A]   Nightfall"),0))
        SetLookoutNight(Id!=NightSky);
}

