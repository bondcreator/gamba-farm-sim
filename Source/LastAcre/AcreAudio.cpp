#include "AcreAudio.h"
#include "Land.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int SampleRateHz=24000;
}

UAcreAudio::UAcreAudio()
{
    bAutoActivate=false;
    bAllowSpatialization=false;
    bIsUISound=true;
}

void UAcreAudio::Load(const FString& folder,const FString& filename,FName id)
{
    TArray<uint8> bytes;
    const FString file=FPaths::ProjectContentDir()/folder/(filename+TEXT(".wav"));
    if(!FFileHelper::LoadFileToArray(bytes,*file) || bytes.Num()<=44 ||
       FMemory::Memcmp(bytes.GetData()+36,"data",4) || bytes[22]!=1 || bytes[34]!=16 ||
       (bytes[24]+bytes[25]*256)!=SampleRateHz)
    {
        UE_LOG(LogTemp,Error,TEXT("Missing or invalid PCM %s"),*file);
        return;
    }
    auto& pcm=bank.Add(id);
    pcm.SetNumUninitialized((bytes.Num()-44)/2);
    FMemory::Memcpy(pcm.GetData(),bytes.GetData()+44,pcm.Num()*2);
}

void UAcreAudio::BeginPlay()
{
    Super::BeginPlay();
    FString cues=TEXT("dig harvest eat feed sleep click open close buy sell expand error start marriage baby rare dusk dawn threat charge slap death victory helicopter rain breeze day night stream siren blast shots");
    TArray<FString> names;
    cues.ParseIntoArrayWS(names);
    for(const auto& name:names) Load(TEXT("Audio"),name,FName(*name));
    for(const TCHAR* line:{TEXT("Brokie"),TEXT("Marry"),TEXT("Wait"),TEXT("Baby"),TEXT("Future"),TEXT("Extract"),TEXT("Strike"),TEXT("Army")})
        Load(TEXT("Voice"),line,FName(*(FString(TEXT("voice_"))+line)));
    output=NewObject<USoundWaveProcedural>(this);
    output->SetSampleRate(SampleRateHz);
    output->NumChannels=1;
    output->Duration=INDEFINITELY_LOOPING_DURATION;
    output->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    SetSound(output);
    Pump();
    Play();
    UE_LOG(LogTemp,Display,TEXT("Gamba Farm Sim audio loaded %d clips"),bank.Num());
}

void UAcreAudio::PlayCue(FName cue,float gain,float pitch)
{
    if(!bank.Contains(cue)) return;
    const bool ui=cue=="click" || cue=="open" || cue=="close";
    playing.Add(Track{cue,0,gain*(ui?.42f:1.f),pitch,false,false,ui});
}

double UAcreAudio::Say(FName line)
{
    FName id(*(FString(TEXT("voice_"))+line.ToString()));
    if(!bank.Contains(id)) return 0;
    playing.RemoveAll([](const Track& tr){return tr.dialogue;});
    playing.Add(Track{id,0,1.f,1.f,false,true});
    return double(bank[id].Num())/SampleRateHz;
}

void UAcreAudio::StopScene()
{
    playing.RemoveAll([](const Track& tr){return !tr.loop && !tr.ui;});
}

void UAcreAudio::Ambience(FName name,float gain)
{
    if(!bank.Contains(name)) return;
    for(auto& tr:playing)
        if(tr.id==name && tr.loop){tr.gain=gain;return;}
    playing.Add(Track{name,0,gain,1,true});
}

void UAcreAudio::Pump()
{
    if(!output) return;
    // Only enqueue what the device has consumed, independent of frame rate.
    const int samples=2048-output->GetAvailableAudioByteCount()/2;
    if(samples<128) return;
    float mix[2048]{};
    const bool speaking=playing.ContainsByPredicate([](const Track& t){return t.dialogue;});
    for(int i=playing.Num()-1;i>=0;--i)
    {
        auto& tr=playing[i];
        if(paused && !tr.ui && !tr.loop) continue;
        const auto& pcm=bank[tr.id];
        const float gain=tr.gain*(speaking && !tr.dialogue ? .28f : 1.f);
        for(int j=0;j<samples;++j)
        {
            if(tr.pos>=pcm.Num())
            {
                if(!tr.loop) break;
                tr.pos-=pcm.Num();
            }
            mix[j]+=pcm[int(tr.pos)]*gain;
            tr.pos+=tr.rate;
        }
        if(!tr.loop && tr.pos>=pcm.Num()) playing.RemoveAtSwap(i);
    }
    int16 block[2048];
    for(int j=0;j<samples;++j) block[j]=int16(FMath::Clamp(mix[j],-32767.f,32767.f));
    output->QueueAudio(reinterpret_cast<uint8*>(block),samples*2);
}

void ALand::Sound(FName cue,float gain,float pitch)
{
    audio->PlayCue(cue,gain,pitch);
}

void ALand::Speak(FName cue,const FString& line)
{
    Notify(line);
    nextSpeak=anim+audio->Say(cue)+.25;
    ttl=FMath::Max(ttl,nextSpeak);
}

void ALand::UpdateAudio(float dt)
{
    const auto p=GetActorLocation();
    const bool inside=p.X<-800 && p.X>-1700 && p.Y>-700 && p.Y<900;
    const float level=scene==EScene::Play?(inside?.31f:1.f):.32f;
    const bool night=s.clock>=420;
    audio->Ambience(TEXT("day"),night?0:level);
    audio->Ambience(TEXT("night"),night?level:0);
    audio->Ambience(TEXT("breeze"),level*(s.weather?.93f:.42f));
    audio->Ambience(TEXT("rain"),s.weather==2?level*.46f:0);
    const int channel=FMath::Clamp(1+2*int(FMath::RoundToInt((p.X-160.)/320.)),1,(s.size/2)*2-1);
    const FVector nearest(channel*160,FMath::Clamp(p.Y,0.,160.*(s.size-1)),0);
    audio->Ambience(TEXT("stream"),level*.4f*FMath::Clamp(1.f-float(FVector::Dist(p,nearest))/450.f,0.f,1.f));
    if(scene==EScene::Play && panel!=2 && s.scale>0)
    {
        const int beat=s.damageBeat();
        damageFlash=beat?FMath::Max(0.f,damageFlash-dt/.35f):0.f;
        if(beat>lastDamageBeat)
        {
            damageFlash=1.f;
            Sound(TEXT("slap"));
        }
        lastDamageBeat=beat;
    }
    audio->Pump();
}
