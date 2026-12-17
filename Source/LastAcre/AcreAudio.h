#pragma once
#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "AcreAudio.generated.h"

// Small fixed-format sound bank. Keep music, world ambience, and speech on
// the same sample clock, with separate gain and pause rules for each cue.
UCLASS()
class UAcreAudio : public UAudioComponent
{
    GENERATED_BODY()
public:
    UAcreAudio();
    void BeginPlay() override;
    void PlayCue(FName cue,float gain=1,float pitch=1);
    double Say(FName line);
    void Ambience(FName name,float gain);
    void StopScene();
    void PauseScene(bool pause){ paused=pause; }
    bool paused=false;
    void Pump();
private:
    struct Track
    {
        FName id;
        double pos=0;
        float gain=1, rate=1;
        bool loop=false, dialogue=false, ui=false;
    };
    TArray<Track> playing;
    TMap<FName,TArray<int16>> bank;
    UPROPERTY() TObjectPtr<class USoundWaveProcedural> output;
    void Load(const FString& folder,const FString& filename,FName id);
};
