#include "Land.h"
#include "AcreAudio.h"
#include "Camera/CameraComponent.h"

namespace
{
FVector Perimeter(int size)
{
    float end=(size-1)*160+450;
    float x=FMath::FRandRange(-1800.f,end-100);
    float y=FMath::FRandRange(-800.f,end-100);
    switch(FMath::RandRange(0,3))
    {
        case 0:return FVector(-2040,y,0);
        case 1:return FVector(end+140,y,0);
        case 2:return FVector(x,-1040,0);
        default:return FVector(x,end+140,0);
    }
}
}

void ALand::Money(int64 amount)
{
    s.cash=FMath::Max<int64>(0,amount);
    s.tick(0);
    if(s.cash>=1000000000) Nuke();
}
void ALand::SpawnWoman()
{
    if(s.married) s.resetFamily();
    if(s.clock>=420) s.morning();
    visitor=Perimeter(s.size);
    visitorVisible=s.woman=true;
    inReach=false;
}
void ALand::SpawnThreat(bool gold)
{
    s.night();
    s.golden=gold;
    threat=Perimeter(s.size);
    threatVisible=true;
    Sound(gold?TEXT("rare"):TEXT("threat"));
    charging=false;
}
void ALand::ClearThreat()
{
    s.enemy=s.golden=threatVisible=charging=false;
}
void ALand::ResetFamily()
{
    s.resetFamily();
    visitorVisible=inReach=false;
}
void ALand::Marry()
{
    s.marry();
    s.baby=false;
    Sound(TEXT("marriage"));
    Speak(TEXT("Marry"),TEXT("Wow, you are a richy boy... Now we geeking"));
}
void ALand::Birth()
{
    s.marry();
    s.baby=false;
    Show(EScene::Birth);
    Speak(TEXT("Baby"),TEXT("Let's go, shall we?"));
}
void ALand::Win()
{
    ClearThreat();
    s.woman=false;
    audio->StopScene();
    Show(EScene::Flight);
    Sound(TEXT("helicopter"),.66f);
}
void ALand::Nuke()
{
    s.cash=1000000000;
    s.nuke=true;
    Show(EScene::Nuke);
    audio->StopScene();
    Sound(TEXT("siren"),.7f);
    Speak(TEXT("Strike"),TEXT("Golden Egg detected. Nuclear strike in ten seconds."));
}

void ALand::Events(float dt)
{
    const bool wasDay=s.clock<420;
    s.tick(dt);
    if(wasDay!=(s.clock<420)) Sound(wasDay?TEXT("dusk"):TEXT("dawn"));
    if(s.nuke) return Nuke();
    if(s.won()) return Win();
    if(s.starved) return Show(EScene::Hunger);
    if(s.babyDue() && anim>=nextSpeak) return Birth();

    if(s.woman && (!visitorVisible || lastSize!=s.size))
    {
        visitor=Perimeter(s.size);
    }
    visitorVisible=s.woman;
    if(!s.enemy){ClearThreat();return;}
    if(!threatVisible || (!charging && lastSize!=s.size))
    {
        threat=Perimeter(s.size);
        threatVisible=true;
        Sound(s.golden?TEXT("rare"):TEXT("threat"));
        Notify(TEXT("The Bellwether is outside. Avoid its gaze."));
    }
    const FVector p=GetActorLocation();
    const FVector offset=threat-p;
    const bool indoors=p.X<-800 && p.X>-1700 && p.Y>-700 && p.Y<900;
    bool seen=!indoors && FVector::DotProduct(look.Vector(),(offset+FVector(0,0,5)).GetSafeNormal())>.993;
    // Walls occlude the line of sight across the homestead.
    if(seen)
    {
        const int steps=FMath::CeilToInt(offset.Size()/45);
        for(int i=1;i<steps;++i)
        {
            FVector q=p+offset*double(i)/steps;
            if(q.X<-800 && q.X>-1700 && q.Y>-700 && q.Y<900){seen=false;break;}
        }
    }
    if(seen && s.golden){ Money(s.cash+1000000); return Win(); }
    if(seen && !charging){charging=true; Sound(TEXT("charge"));}
    if(charging)
    {
        const double stride=dt*2150;
        if(offset.Size()<stride+70) return Show(EScene::Killed);
        threat-=offset.GetSafeNormal()*stride;
    }
}

void ALand::Cut(float dt)
{
    if(scene==EScene::Birth)
    {
        if(elapsed>=2 && !s.baby){ s.baby=true; Sound(TEXT("baby")); }
        if(elapsed>=4) Show(EScene::Play);
    }
    else if(scene==EScene::Flight)
    {
        if(elapsed>=5 && elapsed-dt<5) Speak(TEXT("Extract"),TEXT("We need you in the White House."));
        if(elapsed>=14) Show(EScene::Credits);
    }
    else if(scene==EScene::Nuke)
    {
        if(elapsed<8) Notify(TEXT("$1,000,000,000    /    Golden Egg detected"));
        if(elapsed>=8 && elapsed-dt<8) Speak(TEXT("Army"),TEXT("US Army. No witnesses."));
        if(elapsed>=10 && elapsed-dt<10) Sound(TEXT("blast"));
        if(elapsed>=11 && elapsed-dt<11) Sound(TEXT("shots"));
        if(elapsed>=12) Show(EScene::Luck);
    }
}

void ALand::Camera()
{
    FVector pos=GetActorLocation()+FVector(0,0,165);
    FRotator angle=look;
    if(scene==EScene::Title || scene==EScene::Credits)
    {
        pos=FVector(1430,1530+115*FMath::Sin(anim*.1),710);
        angle=(FVector(-290,405,125)-pos).Rotation();
    }
    if(scene==EScene::Flight)
    {
        double rise=FMath::Square(FMath::Max(0.,(elapsed-10.)/4.));
        double approach=FMath::Square(FMath::Max(0.,1.-elapsed/4.));
        pos=FVector(320,-390,300);
        angle=(FVector(-450,240+2400*rise,150+1500*approach+1800*rise)-pos).Rotation();
    }
    if(scene==EScene::Nuke || scene==EScene::Luck)
    {
        pos=FVector(450,-1100,320);
        angle=(FVector(-900,-150,175)-pos).Rotation();
    }
    eye->SetWorldLocationAndRotation(pos,angle);
}

