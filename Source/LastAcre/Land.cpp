#include "Land.h"
#include "UnrealClient.h"
#include "InputKeyEventArgs.h"
#include "AcreHUD.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "AcreAudio.h"
#include "AudioMixerBlueprintLibrary.h"
#include "UObject/ConstructorHelpers.h"

AAcreMode::AAcreMode()
{
    DefaultPawnClass=ALand::StaticClass();
    HUDClass=AAcreHUD::StaticClass();
}

ALand::ALand()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Feet")));
    eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    eye->SetupAttachment(RootComponent);
    eye->SetFieldOfView(89);
    audio=CreateDefaultSubobject<UAcreAudio>(TEXT("FarmAudio"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> color(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    shapes={cube.Object,sphere.Object,cone.Object};
    paint=color.Object;
}

void ALand::BeginPlay()
{
    Super::BeginPlay();
    auto read=[](const FString& file){
        FString data;
        if(!FFileHelper::LoadFileToString(data,*(FPaths::ProjectContentDir()/TEXT("Data")/file)))
            UE_LOG(LogTemp,Fatal,TEXT("Cannot read %s"),*file);
        return std::string(TCHAR_TO_UTF8(*data));
    };
    if(!s.load(read(TEXT("Crops.csv")),read(TEXT("Rules.csv")),FPlatformTime::Cycles()))
        UE_LOG(LogTemp,Fatal,TEXT("Invalid Gamba Farm Sim farm data"));
    sun=NewObject<UDirectionalLightComponent>(this);
    sun->SetMobility(EComponentMobility::Movable);
    sun->SetAtmosphereSunLight(true);
    sun->SetForwardShadingPriority(1);
    sun->SetDynamicShadowDistanceMovableLight(8400);
    sun->RegisterComponent();
    moon=NewObject<UDirectionalLightComponent>(this);
    moon->SetMobility(EComponentMobility::Movable);
    moon->SetCastShadows(false);
    moon->SetWorldRotation(FRotator(-54,15,0));
    moon->SetLightColor(FLinearColor(.44f,.61f,1.f));
    moon->RegisterComponent();
    for(const FVector& pos : {FVector(-1240,-225,265),FVector(-1170,525,265),FVector(-645,-90,230)})
    {
        auto* lamp=NewObject<UPointLightComponent>(this);
        lamp->SetMobility(EComponentMobility::Movable);
        lamp->SetWorldLocation(pos);
        lamp->SetLightColor(FLinearColor(1.f,.72f,.43f));
        lamp->SetIntensity(pos.X<-800 ? 12500.f : 3500.f);
        lamp->SetAttenuationRadius(630);
        lamp->SetCastShadows(false);
        lamp->RegisterComponent();
    }
    auto* sky=NewObject<USkyAtmosphereComponent>(this);
    sky->RegisterComponent();
    auto* ambient=NewObject<USkyLightComponent>(this);
    ambient->SetMobility(EComponentMobility::Movable);
    ambient->SetRealTimeCaptureEnabled(true);
    ambient->SetIntensity(1.2f);
    ambient->RegisterComponent();
    auto* fog=NewObject<UExponentialHeightFogComponent>(this);
    fog->SetFogDensity(.008f);
    fog->SetStartDistance(5000);
    fog->RegisterComponent();
    Show(EScene::Title);
    Camera();
    DrawWorld();
}

void ALand::SyncCursor()
{
    auto* pc=Cast<APlayerController>(Controller);
    if(!pc || !pc->PlayerInput) return;
    const bool want=panel || (scene!=EScene::Play && scene!=EScene::Nuke && scene!=EScene::Flight && scene!=EScene::Birth);
    if(inputReady && want==cursor) return;
    inputReady=true;
    cursor=want;
    pc->SetShowMouseCursor(want);
    if(want) pc->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else
    {
        pc->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        ignoreClick=true;
    }
}

void ALand::Panel(int id)
{
    if(panel==id) return;
    panel=id;
    if(panel==2 || audio->paused) audio->PauseScene(panel==2);
    Sound(id ? TEXT("open") : TEXT("close"));
    s.message.clear();
    SyncCursor();
}

void ALand::Show(EScene next)
{
    if(scene==EScene::Nuke || scene==EScene::Flight || next==EScene::Title) audio->StopScene();
    if(next==EScene::Hunger || next==EScene::Killed || next==EScene::Luck) Sound(TEXT("death"));
    if(next==EScene::Credits) Sound(TEXT("victory"));
    scene=next;
    elapsed=0;
    prompt.Empty();
    notice.Empty();
    dirty=true;
    if(next==EScene::Title)
    {
        s.reset();
        s.clock=110;
        SetActorLocation(FVector(-380,-150,0));
    }
    Panel(0);
}

void ALand::StartGame()
{
    s.reset();
    cooldown=nextSpeak=0;
    lastDamageBeat=0;
    damageFlash=0;
    audio->StopScene();
    Sound(TEXT("start"));
    threatVisible=visitorVisible=inReach=charging=false;
    SetActorLocation(FVector(-380,-150,0));
    look=FRotator(-13,35,0);
    Show(EScene::Play);
    Notify(TEXT("Look down at the soil and hold E to dig and plant. Crops grow automatically."));
}

void ALand::Notify(FString text)
{
    notice=MoveTemp(text);
    ttl=anim+4.5;
}

void ALand::Tick(float dt)
{
    Super::Tick(dt);
    auto* pc=Cast<APlayerController>(Controller);
    if(!pc || !pc->PlayerInput) return;
    SyncCursor();
    if(pc->WasInputKeyJustPressed(EKeys::F1)) Panel(panel==2?0:2);
    else if(pc->WasInputKeyJustPressed(EKeys::Escape)) Panel(0);
    else if(scene==EScene::Play && pc->WasInputKeyJustPressed(EKeys::P)) Panel(panel==1?0:1);
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("AcreHungerCheck")))
    {
        static double timer=0;
        static int flashes=0;
        static bool stopped=false;
        if(timer==0)
        {
            StartGame();
            s.hunger[0]=100./960.;
            UAudioMixerBlueprintLibrary::StartRecordingOutput(this,13.f);
        }
        if(damageFlash==1.f && scene==EScene::Play)
        {
            ++flashes;
            UE_LOG(LogTemp,Display,TEXT("Hunger pulse %d at %.3f health %.2f"),flashes,timer,s.health[0]);
            if(flashes==6) FScreenshotRequest::RequestScreenshot(TEXT("HungerFlash.png"),true,false);
        }
        if(timer>11.5 && !stopped)
        {
            stopped=true;
            UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("HungerMix"),TEXT(""));
            if(flashes!=10 || scene!=EScene::Hunger || s.health[0]!=0)
            {
                UE_LOG(LogTemp,Error,TEXT("Hunger check failed"));
            }
            else
            {
                UE_LOG(LogTemp,Display,TEXT("Hunger check passed"));
            }
        }
        if(timer>13) FPlatformMisc::RequestExit(false);
        timer+=dt;
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("AcreAudioCheck")))
    {
        // Only the game's master mix is recorded. Run with -NonRealtimeAudio.
        static int frame=0;
        switch(++frame)
        {
            case 1: UAudioMixerBlueprintLibrary::StartRecordingOutput(this,16.f); StartGame(); break;
            case 60: Sound(TEXT("dig")); break;
            case 120: Sound(TEXT("harvest")); break;
            case 150: Speak(TEXT("Wait"),TEXT("Wife")); break;
            case 390: Speak(TEXT("Extract"),TEXT("Soldier")); break;
            case 600: UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("FarmMix"),TEXT("")); break;
            case 720: FPlatformMisc::RequestExit(false); break;
        }
    }
    // Accelerated visual regression tour for unattended builds.
    if(FParse::Param(FCommandLine::Get(),TEXT("AcreSmoke")))
    {
        static int frame=0;
        ++frame;
        if(frame%45==40)
            FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("Acre%d.png"),frame/45),true,false);
        auto key=[pc](FKey k,EInputEvent event){
            pc->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),k,event,FPlatformTime::Cycles64()));
        };
        auto checkTour=[](bool ok,const TCHAR* what){
            if(!ok) UE_LOG(LogTemp,Error,TEXT("Gamba Farm Sim tour failed: %s"),what);
        };
        switch(frame)
        {
            case 45: StartGame(); s.clock=210; break;
            case 90:
                for(int i=0;i<40;++i)
                {
                    const int initial=s.crops[i].seeds;
                    s.cash=s.crops[i].cost;
                    s.buy(i,1);
                    checkTour(s.cash==0 && s.crops[i].seeds==initial+1,TEXT("first seed purchase"));
                    s.crops[i].seeds=initial;
                }
                s.selected=0;
                key(EKeys::P,IE_Pressed);
                break;
            case 93: key(EKeys::P,IE_Released); checkTour(panel==1,TEXT("P market")); break;
            case 135: key(EKeys::F1,IE_Pressed); break;
            case 138: key(EKeys::F1,IE_Released); checkTour(panel==2,TEXT("F1 developer")); break;
            case 180:
                Panel(0);
                s.crops[0].seeds=2;
                s.crops[35].seeds=2;
                s.crops[37].seeds=11;
                for(int x=0;x<5;x+=2)for(int y=0;y<5;++y){
                    s.use(x,y); s.use(x,y);
                }
                checkTour(s.cell(0,1).crop==0 && s.cell(0,2).crop==35 && s.cell(0,4).crop==37 && s.nextSeed()==-1,TEXT("automatic seed switching"));
                s.tick(100); dirty=true; look=FRotator(-20,31,0); break;
            case 225: Marry(); s.baby=true; Money(1000000); Events(.01f);
                checkTour(scene==EScene::Flight,TEXT("cash extraction")); elapsed=4; break;
            case 270: Money(1000000000); checkTour(scene==EScene::Nuke,TEXT("billion strike")); elapsed=9.9f; break;
            case 315: Show(EScene::Credits); break;
            case 360: StartGame(); s.marry(); s.baby=true; SetActorLocation(FVector(-1220,-260,0)); look=FRotator(-13,128,0); break;
            case 405: SetActorLocation(FVector(-380,-150,0)); look=FRotator(-8,30,0); SpawnThreat(false); threat=FVector(1260,175,0); dirty=true; break;
            case 450: look=(threat-GetActorLocation()).Rotation(); Events(1); break;
            case 495: checkTour(scene==EScene::Killed,TEXT("charge")); StartGame(); s.hunger[0]=0; Events(61); break;
            case 540: checkTour(scene==EScene::Hunger,TEXT("starvation")); StartGame(); s.eggs=1; s.sellAll(); Events(.01f); elapsed=12; break;
            case 585:
                checkTour(scene==EScene::Luck,TEXT("egg priority"));
                StartGame(); SpawnThreat(true); threat=FVector(1260,50,0);
                look=(threat-GetActorLocation()).Rotation(); Events(.01f);
                checkTour(scene==EScene::Flight && s.cash==1000000,TEXT("golden gaze"));
                UE_LOG(LogTemp,Display,TEXT("Gamba Farm Sim tour complete")); FPlatformMisc::RequestExit(false); break;
        }
    }
#endif
    anim+=dt;
    if(anim>=ttl) notice.Empty();
    if(panel!=2)
    {
        elapsed+=dt;
        if(scene==EScene::Play)
        {
            if(!panel) Play(dt);
            if(scene==EScene::Play) Events(dt);
        }
        else Cut(dt);
    }
    UpdateAudio(dt);
    Camera();
    DrawWorld();
}
