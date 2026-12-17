#include "Land.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"

namespace Homestead
{
bool Blocked(FVector p,int size)
{
    const double x=p.X,y=p.Y,far=160*(size-1)+450;
    if(FMath::Abs(x)>11000 || FMath::Abs(y)>11000) return true;
    if(y>-930 && y<far+30 && (y<-253 || y>-87) &&
        (FMath::Abs(x+1900)<36 || FMath::Abs(x-far)<36)) return true;
    if(x>-1930 && x<far+30 && (x<-513 || x>-347) &&
        (FMath::Abs(y+900)<36 || FMath::Abs(y-far)<36)) return true;
    if(x<-760 && x>-1740)
    {
        if(y>-740 && y<940 && x<-1660) return true;
        if(FMath::Abs(y+700)<40 || FMath::Abs(y-200)<40 || FMath::Abs(y-900)<40) return true;
        if(y>-700 && y<200 && x>-840 && (y<-295 || y>-205)) return true;
        if(x<-1200 && y>-615 && y<-395) return true;
        if(FMath::Abs(x+1420)<78 && FMath::Abs(y-25)<78) return true;
        if(x<-1480 && y>260 && y<700) return true;
    }
    return false;
}
}

void ALand::Play(float dt)
{
    auto* pc=CastChecked<APlayerController>(Controller);
    const float dx=pc->PlayerInput->GetRawKeyValue(EKeys::MouseX);
    const float dy=pc->PlayerInput->GetRawKeyValue(EKeys::MouseY);
    look.Yaw+=dx*.16;
    look.Pitch=FMath::Clamp(look.Pitch+dy*.16,-85.,85.);
    auto down=[pc](FKey k){return int(pc->IsInputKeyDown(k));};
    FVector dir(down(EKeys::W)-down(EKeys::S),down(EKeys::D)-down(EKeys::A),0);
    FVector step=FRotator(0,look.Yaw,0).RotateVector(dir.GetSafeNormal())*(down(EKeys::LeftShift)?680.:360.)*dt;
    int count=1+int(step.Size()/22);
    step/=count;
    FVector p=GetActorLocation();
    for(int i=0;i<count;++i)
    {
        FVector test=p+FVector(step.X,0,0);
        if(!Homestead::Blocked(test,s.size)) p=test;
        test=p+FVector(0,step.Y,0);
        if(!Homestead::Blocked(test,s.size)) p=test;
    }

    SetActorLocation(p);
    if(!down(EKeys::LeftMouseButton)) ignoreClick=false;
    bool held=down(EKeys::E) || (!ignoreClick && down(EKeys::LeftMouseButton));
    Interact(held && anim>=cooldown);
    if(!held) cooldown=0;
    if(pc->WasInputKeyJustPressed(EKeys::Q) || pc->WasInputKeyJustPressed(EKeys::F))
    {
        const bool feed=pc->WasInputKeyJustPressed(EKeys::F);
        const int stock=s.crops[s.selected].stock;
        s.eat(s.selected,feed);
        Sound(stock==s.crops[s.selected].stock ? TEXT("error") : feed ? TEXT("feed") : TEXT("eat"));
        Notify(UTF8_TO_TCHAR(s.message.c_str()));
    }
}

void ALand::Interact(bool use)
{
    const FVector p=GetActorLocation();
    prompt.Empty();
    if(use) cooldown=anim+.31;
    bool close=s.woman && FVector::Dist2D(p,visitor)<210;
    if(close && (!inReach || use))
    {
        if(s.rich()) Marry();
        else if(anim>=nextSpeak) Speak(TEXT("Brokie"),TEXT("Brokie, get your money up and talk to me."));
    }
    inReach=close;
    if(p.X<-800 && p.Y>-700 && p.Y<200)
    {
        if(s.married && FVector::Dist2D(p,FVector(-1420,25,0))<220)
        {
            prompt=TEXT("E   Talk to your wife");
            if(use && anim>=nextSpeak) Speak(s.baby?TEXT("Future"):TEXT("Wait"),s.baby?TEXT("I don't know where we go from here."):
                TEXT("Brokie, don't stop thinking crazy."));
        }
        else if(FVector::Dist2D(p,FVector(-1420,-505,0))<310)
        {
            prompt=TEXT("E   Sleep until morning");
            if(use && cooldown>0)
            {
                Sound(TEXT("sleep"));
                s.morning();
                ClearThreat();
                visitorVisible=false;
                Notify(TEXT("A new morning"));
                cooldown=anim+2;
            }
        }
        return;
    }
    if(p.X<-750 && p.Y>200 && p.Y<900)
    {
        if(FVector::Dist2D(p,FVector(-1590,480,0))<310)
        {
            prompt=TEXT("E   Farm market");
            if(use) Panel(1);
        }
        return;
    }
    const FVector ray=look.Vector();
    if(ray.Z>-.30) return;
    const FVector target=p+FVector(0,0,165)-ray*(157/ray.Z);
    const int x=FMath::RoundToInt(target.X/160), y=FMath::RoundToInt(target.Y/160);
    if(x<0 || x>=s.size || y<0 || y>=s.size) return;
    const auto& tile=s.cell(x,y);
    if(x%2) return;
    else if(!tile.stage) prompt=TEXT("E   Dig soil");
    else if(tile.stage==1)
    {
        const int seed=s.nextSeed();
        if(seed<0) prompt=TEXT("Out of seeds   /   P   Market");
        else prompt=FString(TEXT("E   Plant "))+UTF8_TO_TCHAR(s.crops[seed].name.c_str());
    }
    else
    {
        const auto& crop=s.crops[tile.crop];
        const FString name=tile.rare==2?FString(TEXT("Golden Egg")):
            FString(tile.rare?TEXT("Golden "):TEXT(""))+UTF8_TO_TCHAR(crop.name.c_str());
        prompt=tile.stage==6?TEXT("E   Harvest ")+name:
          FString::Printf(TEXT("%s    /    %d s remaining"),*name,int32(FMath::CeilToInt(crop.seconds-tile.elapsed)));
        if(tile.stage<6) return;
    }
    if(use)
    {
        const int before=tile.stage;
        const bool rare=tile.rare!=0;
        s.use(x,y);
        if(before==tile.stage) { Sound(TEXT("error")); cooldown=anim+1; }
        else if(before==0) Sound(TEXT("dig"),1.f,FMath::FRandRange(.95f,1.06f));
        else if(before==6) Sound(rare?TEXT("rare"):TEXT("harvest"),1.f,FMath::FRandRange(.95f,1.06f));
        if(!s.message.empty()) Notify(UTF8_TO_TCHAR(s.message.c_str()));
    }
}

