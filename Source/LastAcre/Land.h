#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "FarmSim.h"
#include "Land.generated.h"

enum class EScene { Title, Play, Birth, Flight, Nuke, Hunger, Killed, Luck, Credits };

UCLASS()
class AAcreMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AAcreMode();
};

UCLASS()
class ALand : public APawn
{
    GENERATED_BODY()
public:
    ALand();
    void BeginPlay() override;
    void Tick(float dt) override;
    FarmSim s;
    EScene scene = EScene::Title;
    int panel = 0;
    float elapsed = 0;
    float damageFlash=0;
    FString prompt, notice;
    void StartGame();
    void Show(EScene next);
    void Panel(int id);
    void Notify(FString text);
    void SpawnWoman();
    void SpawnThreat(bool gold);
    void ClearThreat();
    void ResetFamily();
    void Marry();
    void Birth();
    void Win();
    void Nuke();
    void Sound(FName cue,float gain=1.f,float pitch=1.f);
    void Money(int64 amount);

private:
    UPROPERTY() TObjectPtr<class UCameraComponent> eye;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> sun;
    UPROPERTY() TObjectPtr<class UDirectionalLightComponent> moon;
    UPROPERTY() TObjectPtr<class UAcreAudio> audio;
    int lastDamageBeat=0;
    double nextSpeak=0;
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> shapes;
    UPROPERTY() TObjectPtr<class UMaterialInterface> paint;
    TMap<uint64,class UInstancedStaticMeshComponent*> batches;
    TMap<uint64,TArray<FTransform>> pending;
    int layer=0, lastSize=0;
    double anim=0, nextWeather=0, nextLight=0, cooldown=0, ttl=0;
    bool charging=false, visitorVisible=false, threatVisible=false, inReach=false, dirty=true, houseGone=false;
    bool cursor=false, inputReady=false, ignoreClick=false;
    FVector visitor{}, threat{};
    FRotator look{};
    uint32 plantHash=0;
    void DrawWorld();
    void Commit();
    void Shape(int type,FVector p,FVector dim,uint32 tint,FRotator r);
    void Box(FVector p,FVector dim,uint32 tint,FRotator r=FRotator::ZeroRotator);
    void Cone(FVector p,FVector dim,uint32 tint,FRotator r=FRotator::ZeroRotator);
    void Ball(FVector p,FVector dim,uint32 tint,FRotator r=FRotator::ZeroRotator);
    void Landscape();
    void Plot();
    void Plants();
    void House();
    void Flow();
    void Weather();
    void People();
    void Figure(FVector p,double yaw,int role,bool seated=false,bool child=false);
    void Chopper(FVector p);
    void Camera();
    void SyncCursor();
    void Play(float dt);
    void Interact(bool use);
    void Events(float dt);
    void Cut(float dt);
    void UpdateAudio(float dt);
    void Speak(FName cue,const FString& line);
};

