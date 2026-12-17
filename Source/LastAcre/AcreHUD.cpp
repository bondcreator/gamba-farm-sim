#include "AcreHUD.h"
#include "Engine/Canvas.h"
#include "CanvasItem.h"
#include "UObject/ConstructorHelpers.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Land.h"
#include "Kismet/KismetSystemLibrary.h"


AAcreHUD::AAcreHUD()
{
    static ConstructorHelpers::FObjectFinder<UFont> Face(TEXT("/Engine/EngineFonts/Roboto.Roboto"));
    Typeface=Face.Object;
}

namespace AcreUI
{
FLinearColor Ink(uint32 Hex, float Alpha = 1.f)
{
    FLinearColor C = FLinearColor::FromSRGBColor(FColor(uint8(Hex >> 16), uint8(Hex >> 8), uint8(Hex), 255));
    C.A = Alpha;
    return C;
}

const FLinearColor Paper = Ink(0xfff3d8);
const FLinearColor Gold = Ink(0xf5bd64);
const FLinearColor Sage = Ink(0xaed8b6);
const FLinearColor Muted = Ink(0xb9c9bf);
const FLinearColor Coal = Ink(0x102522);
const FLinearColor Slate = Ink(0x28423e);
const FLinearColor Coral = Ink(0xf38870);

FString Dollars(int64 Cash)
{
    return TEXT("$") + FText::AsNumber(Cash).ToString();
}

// A centered design surface with independent anchors for the viewport edges.
struct Painter
{
    ALand& Game;
    AAcreHUD& Hud;
    UCanvas& Surface;
    float Scale, W, H, X, Y;
    bool Click;

    void Box(float Left, float Top, float Width, float Height, FLinearColor C)
    {
        Hud.DrawRect(C, Left * Scale, Top * Scale, Width * Scale, Height * Scale);
    }

    void Label(float Left, float Top, float Width, const FString& Caption, float Size = 19,
               FLinearColor C = Paper, float Align = 0)
    {
        if (Caption.IsEmpty()) return;
        FSlateFontInfo Font(Hud.Typeface.Get(),FMath::Max(8,FMath::RoundToInt(Size*Scale*.65f)),
                            Size>=24 ? TEXT("Bold") : TEXT("Regular"));
        auto Metrics = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        auto Bounds = Metrics->Measure(Caption,Font);
        if (Bounds.X > Width*Scale)
        {
            Font.Size *= Width*Scale/Bounds.X;
            Bounds = Metrics->Measure(Caption,Font);
        }
        FVector2D At(FMath::RoundToFloat(Left*Scale+(Width*Scale-Bounds.X)*Align),
                     FMath::RoundToFloat(Top*Scale+(Size*Scale-Bounds.Y)*.5f));
        FCanvasTextItem Item(At,FText::FromString(Caption),Font,C);
        Surface.DrawItem(Item);
    }

    void Card(float Left, float Top, float Width, float Height)
    {
        Box(Left + 4, Top + 6, Width, Height, Ink(0, .25f));
        Box(Left, Top, Width, Height, Ink(0x102522, .965f));
        Box(Left, Top, Width, 3, Gold);
    }

    bool Button(float Left, float Top, float Width, const FString& Caption,
                bool Primary = false, float Height = 38)
    {
        bool Hover = X >= Left && Y >= Top && X < Left + Width && Y < Top + Height;
        Box(Left, Top, Width, Height, Hover ? Paper : (Primary ? Gold : Slate));
        const float Size = Height > 46 ? 24 : 19;
        Label(Left + 7, Top + (Height - Size) / 2, Width - 14, Caption, Size,
              Hover || Primary ? Coal : Paper, .5f);
        if (!Hover || !Click) return false;
        Game.Sound(TEXT("click"));
        Click = false;
        return true;
    }

    void Meter(float Left, float Top, double Value, FLinearColor Color)
    {
        Box(Left, Top, 184, 9, Slate);
        Box(Left, Top, float(184 * FMath::Clamp(Value / 100., 0., 1.)), 9, Color);
    }
};
}


void AAcreHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !PlayerOwner || !GEngine || Canvas->SizeX <= 0 || Canvas->SizeY <= 0) return;
    ALand* Game = Cast<ALand>(PlayerOwner->GetPawn());
    if (!Game) return;
    using namespace AcreUI;
    FarmSim& S = Game->s;
    const float Scale = FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f);
    float MX = -1, MY = -1;
    PlayerOwner->GetMousePosition(MX, MY);
    Painter U{*Game, *this, *Canvas, Scale, Canvas->SizeX / Scale, Canvas->SizeY / Scale,
              MX / Scale, MY / Scale, PlayerOwner->WasInputKeyJustPressed(EKeys::LeftMouseButton)};
    const float CX = U.W / 2, CY = U.H / 2;
    const EScene Scene = Game->scene;
    if (Game->panel != 1) bWasShopping = false;

    if (Game->panel == 2) return DrawDeveloper(U,Game);

    if (Scene == EScene::Title)
    {
        float L = CX-695, T = CY-182;
        U.Card(L-40,T-40,574,444);
        U.Label(L,T,480,TEXT("T E X A S     /     H O M E S T E A D"),21,Gold);
        U.Label(L,T+57,490,TEXT("GAMBA FARM SIM"),65);
        U.Label(L,T+181,490,TEXT("Grow a million dollars. Be home by dark."),24,Muted);
        U.Box(L,T+159,86,3,Gold);
        if (U.Button(L,T+265,300,TEXT("Start playing"),true,62)) Game->StartGame();
        return;
    }
    if (Scene == EScene::Credits || Scene == EScene::Luck || Scene == EScene::Hunger || Scene == EScene::Killed)
    {
        bool End = Scene == EScene::Credits;
        U.Box(0,0,U.W,U.H,Ink(0,.6f));
        U.Card(CX-376,CY-210,752,420);
        U.Label(CX-340,CY-164,680,End?TEXT("GAMBA FARM SIM   /   CREDITS"):TEXT("GAMBA FARM SIM   /   GAME OVER"),21,End?Gold:Coral,.5f);
        U.Label(CX-340,CY-111,680,End?TEXT("Extraction complete"):Scene==EScene::Luck?TEXT("Death by Luck"):Scene==EScene::Hunger?TEXT("Died of Hunger"):TEXT("Died to the Bellwether"),54,Paper,.5f);
        if (End)
        {
            U.Label(CX-340,CY-18,680,TEXT("Mind :- Satya Karthik Bhadrachalam"),24,Muted,.5f);
            U.Label(CX-340,CY+17,680,TEXT("Developer, Lighting, Assets, QA: Clankers"),24,Muted,.5f);
        }
        else U.Label(CX-340,CY,680,FString::Printf(TEXT("Day %d     /     %s"),S.day,*Dollars(S.cash)),26,Muted,.5f);
        if (U.Button(CX-300,CY+100,290,End?TEXT("Main Menu"):TEXT("Retry"),true,56))
        {
            if (End) Game->Show(EScene::Title);
            else Game->StartGame();
        }
        if (U.Button(CX+10,CY+100,290,End?TEXT("Quit"):TEXT("Main Menu"),false,56))
        {
            if (End) UKismetSystemLibrary::QuitGame(this,PlayerOwner,EQuitPreference::Quit,false);
            else Game->Show(EScene::Title);
        }
        return;
    }
    if (Scene!=EScene::Play)
    {
        U.Box(0,0,U.W,74,Ink(0));
        U.Box(0,U.H-74,U.W,74,Ink(0));
        if (Scene==EScene::Birth)
        {
            U.Box(0,0,U.W,U.H,Ink(0,FMath::Clamp(FMath::Min(Game->elapsed,4.f-Game->elapsed),0.f,1.f)));
            U.Label(CX-360,CY,720,TEXT("Let's go, shall we?"),36,Paper,.5f);
        }
        else
        {
            if (Scene==EScene::Nuke)
                U.Label(CX-420,18,840,FString::Printf(TEXT("US ARMY    /    NUCLEAR STRIKE    %02d"),FMath::Max(0,10-FMath::FloorToInt(Game->elapsed))),34,Coral,.5f);
            else U.Label(CX-420,20,840,TEXT("WHITE HOUSE    /    EXTRACTION"),27,Gold,.5f);
            U.Label(CX-650,U.H-53,1300,Game->notice,29,Paper,.5f);
        }
        return;
    }

    // Tint the world beneath the survival bars and market.
    if (Game->damageFlash > 0.f)
    {
        const float Pulse = Game->damageFlash;
        U.Box(0,0,U.W,U.H,Ink(0xdd0012,.13f*Pulse));
        constexpr int Bands = 40;
        const float Step = FMath::Min(U.W,U.H)*.22f/Bands;
        for (int I=0; I<Bands; ++I)
        {
            const float D = Step*I;
            const FLinearColor Tint = Ink(0xe00012,.54f*Pulse*FMath::Square(1.f-float(I)/Bands));
            U.Box(D,0,Step,U.H,Tint);
            U.Box(U.W-D-Step,0,Step,U.H,Tint);
            U.Box(0,D,U.W,Step,Tint);
            U.Box(0,U.H-D-Step,U.W,Step,Tint);
        }
    }
    const TCHAR* Weather[] = {TEXT("Clear"),TEXT("Cloudy"),TEXT("Rain")};
    int Seconds = FMath::CeilToInt((S.clock<420?420.:540.)-S.clock);
    U.Card(24,24,392,S.married?198:142);
    U.Label(44,39,350,Dollars(S.cash),35,Gold);
    U.Label(44,83,350,FString::Printf(TEXT("Day %d    /    %s    /    %d:%02d to %s"),S.day,Weather[S.weather],Seconds/60,Seconds%60,S.clock<420?TEXT("dusk"):TEXT("dawn")),20);
    for (int I=0; I<(S.married?2:1); ++I)
    {
        float T=118+I*54;
        U.Label(44,T,145,I==0?TEXT("You"):TEXT("Wife"),19);
        U.Label(133,T-6,65,TEXT("Health"),14,Muted);
        U.Label(133,T+12,65,TEXT("Hunger"),14,Muted);
        U.Meter(202,T,S.health[I],Coral);
        U.Meter(202,T+18,S.hunger[I],Gold);
    }
    auto CropName = [&](int I) {return FString(UTF8_TO_TCHAR(S.crops[I].name.c_str()));};
    const auto& Selected = S.crops[S.selected];
    U.Card(24,U.H-118,462,94);
    U.Label(42,U.H-103,428,FString::Printf(TEXT("%s    /    %d seeds    /    %d food"),*CropName(S.selected),Selected.seeds,Selected.stock),23,Gold);
    U.Label(42,U.H-63,428,TEXT("Shovel    /    Hold E to dig and plant"),19);
    if (Game->panel==0)
    {
        if (S.clock >= 390 && !S.enemy && S.clock < 420)
        {
            U.Card(CX-234,24,468,56);
            U.Label(CX-222,40,444,TEXT("Dusk is near. Sleep in the house."),22,Gold,.5f);
        }
        U.Card(U.W-430,24,406,100);
        U.Label(U.W-410,42,366,TEXT("P   Market     Q   Eat     F   Feed     F1   Dev"),19,Gold);
        U.Label(U.W-410,77,366,TEXT("WASD   Move     Shift   Run     Hold E   Use"),18);
        U.Box(CX-4,CY-4,8,8,Coal);
        U.Box(CX-2,CY-2,4,4,Paper);
        if (!Game->prompt.IsEmpty())
        {
            U.Box(CX-290,CY+33,580,44,Ink(0x102522,.88f));
            U.Label(CX-278,CY+43,556,Game->prompt,22,Paper,.5f);
        }
        if (!Game->notice.IsEmpty())
        {
            U.Card(CX-490,U.H-205,980,58);
            U.Label(CX-464,U.H-188,928,Game->notice,24,Gold,.5f);
        }
        return;
    }

    DrawMarket(U,Game);
}


void AAcreHUD::DrawDeveloper(AcreUI::Painter& U, ALand* Game)
{
    using namespace AcreUI;
    FarmSim& S = Game->s;
    const float CX = U.W / 2, CY = U.H / 2;
    U.Box(0, 0, U.W, U.H, Ink(0x05100f,.5f));
    float L = CX - 550, T = CY - 320;
    U.Card(L - 30, T - 28, 1160, 696);
    U.Label(L, T, 450, TEXT("DEVELOPER   /   GAMBA FARM SIM"), 26, Gold);
    U.Label(L + 490, T, 450, Dollars(S.cash), 26, Sage, 1);
    if (U.Button(L+960,T,140,TEXT("F1   Close"))) Game->Panel(0);
    const TCHAR* Tabs[] = {TEXT("Money & story"), TEXT("Rare events"), TEXT("World & survival")};
    for (int I = 0; I < 3; ++I)
        if (U.Button(L+252*I,T+60,244,Tabs[I],I==DevTab)) DevTab = I;

    float K = L + 795;
    U.Label(K,T+68,300,TEXT("VALUE   /   click digits"),18,Muted);
    U.Box(K,T+112,300,58,Slate);
    U.Label(K+10,T+123,280,FString::FromInt(Amount),34,Gold,1);
    for (int I = 0; I < 12; ++I)
    {
        int Digit = I == 10 ? 0 : I + 1;
        FString Key = I == 9 ? FString(TEXT("Clear")) : (I == 11 ? FString(TEXT("Back")) : FString::FromInt(Digit));
        if (!U.Button(K+(I%3)*102,T+184+(I/3)*68,96,Key,false,62)) continue;
        if (I == 9) Amount = 0;
        else if (I == 11) Amount /= 10;
        else Amount = int32(FMath::Min<int64>(1000000000LL, (bReplaceAmount ? 0LL : int64(Amount)*10) + Digit));
        bReplaceAmount = false;
    }
    U.Label(K,T+478,300,TEXT("Apply with a button on the left."),18,Muted);
    U.Label(K,T+510,300,TEXT("Range   0 to 1,000,000,000"),18,Muted);
    auto Apply = [&](float X, float Y, float Width, FString Title)
    {
        if (!U.Button(L+X,T+Y,Width,Title)) return false;
        bReplaceAmount = true;
        return true;
    };

    if (DevTab == 0)
    {
        U.Label(L,T+125,700,TEXT("CASH   /   use value or jump to a balance"),19,Gold);
        if (Apply(0,160,244,TEXT("Set money"))) Game->Money(Amount);
        if (Apply(252,160,244,TEXT("Add"))) Game->Money(S.cash+Amount);
        if (Apply(504,160,244,TEXT("Remove"))) Game->Money(FMath::Max<int64>(0,S.cash-Amount));
        int Values[] = {100000,500000,1000000,1000000000};
        for (int I=0; I<4; I++)
            if (Apply(188*I,208,182,I==3 ? FString(TEXT("$1B   Strike")) : Dollars(Values[I]))) Game->Money(Values[I]);
        U.Label(L,T+275,700,TEXT("FAMILY"),19,Gold);
        if (Apply(0,307,182,TEXT("Reset family"))) Game->ResetFamily();
        if (Apply(188,307,182,TEXT("Spawn visitor"))) Game->SpawnWoman();
        if (Apply(376,307,182,TEXT("Marriage"))) Game->Marry();
        if (Apply(564,307,182,TEXT("Baby"))) Game->Birth();
        U.Label(L,T+380,700,TEXT("ENDINGS"),19,Gold);
        if (Apply(0,415,364,TEXT("White House extraction"))) Game->Win();
        if (Apply(378,415,366,TEXT("Credits"))) Game->Show(EScene::Credits);
        if (Apply(0,464,364,TEXT("Siren and nuclear strike"))) Game->Nuke();
        if (Apply(378,464,366,TEXT("Death by Luck"))) Game->Show(EScene::Luck);
    }
    if (DevTab == 1)
    {
        U.Label(L,T+128,744,TEXT("Use 0 to disable. Force adds produce to your inventory."),19,Gold);
        const TCHAR* Names[] = {TEXT("Golden vegetable"),TEXT("Golden fruit"),TEXT("Golden Bellwether"),TEXT("Golden egg")};
        for (int I=0; I<4; I++)
        {
            const float Y=182+I*65;
            U.Label(L,T+Y+8,203,Names[I],20);
            U.Label(L+214,T+Y+8,184,S.odds[I] == 0 ? FString(TEXT("Off")) : FString::Printf(TEXT("1 in %d"),S.odds[I]),20,Sage);
            if (Apply(402,Y,176,TEXT("Set odds"))) S.odds[I] = Amount;
            if (!Apply(586,Y,162,TEXT("Force"))) continue;
            if (I==0) ++S.goldVeg;
            if (I==1) ++S.goldFruit;
            if (I==2) Game->SpawnThreat(true);
            if (I==3) ++S.eggs;
        }
        U.Label(L,T+456,744,FString::Printf(TEXT("Inventory     %d golden vegetables    /    %d golden fruits    /    %d eggs"),S.goldVeg,S.goldFruit,S.eggs),19,Muted);
        if (Apply(0,510,364,TEXT("Spawn Bellwether"))) Game->SpawnThreat(false);
        if (Apply(378,510,366,TEXT("Clear threat"))) Game->ClearThreat();
    }
    if (DevTab == 2)
    {
        U.Label(L,T+120,744,TEXT("NEEDS   /   values from 0 to 100"),19,Gold);
        for (int I=0; I<2; ++I)
        {
            float Y = 154 + I*48;
            U.Label(L,T+Y+8,120,I==0?TEXT("Farmer"):TEXT("Wife"),19);
            if (Apply(120,Y,210,FString::Printf(TEXT("Set health  %.0f"),S.health[I]))) S.health[I]=FMath::Min(Amount,100);
            if (Apply(338,Y,210,FString::Printf(TEXT("Set hunger  %.0f"),S.hunger[I]))) S.hunger[I]=FMath::Min(Amount,100);
            if (Apply(556,Y,192,TEXT("Refill both"))) S.health[I]=S.hunger[I]=100;
        }
        U.Label(L,T+267,744,FString::Printf(TEXT("PLOT   /   %d x %d     Shrinking removes outer crops"),S.size,S.size),19,Gold);
        if (Apply(0,300,364,TEXT("Set side length  (5 to 30)"))) S.resize(FMath::Clamp(Amount,5,30));
        if (Apply(378,300,370,TEXT("Maximize"))) S.resize(30);
        U.Label(L,T+363,744,FString::Printf(TEXT("WORLD    /    Day %d     %.0f s     %.2fx speed"),S.day,S.clock,S.scale),19,Gold);
        const TCHAR* Skies[] = {TEXT("Clear"),TEXT("Cloudy"),TEXT("Rain")};
        for (int I=0; I<3; ++I)
            if (U.Button(L+252*I,T+396,244,Skies[I],S.weather==I)) S.weather = I;
        if (Apply(0,444,244,TEXT("Day"))) { Game->ClearThreat(); S.clock = 180; }
        if (Apply(252,444,244,TEXT("Night"))) S.night();
        if (Apply(504,444,244,TEXT("Next morning"))) { Game->ClearThreat(); S.morning(); }
        if (Apply(0,492,244,TEXT("Set speed (0 to 60x)"))) S.scale = FMath::Min(60,Amount);
        if (Apply(252,492,244,TEXT("Normal speed"))) S.scale = 1;
        if (Apply(504,492,244,TEXT("Quarter speed"))) S.scale = .25;
    }
    U.Label(L,T+598,1090,Game->notice,21,Sage);
}


namespace AcreUI
{
// Hand-drawn pixel glyphs on a 32 x 32 grid. Batch solid scanlines via Canvas.
void Produce(Painter& U, float Left, float Top, int Id, uint32 Skin)
{
    auto oval=[&](int x,int y,int w,int h,uint32 tint)
    {
        for(int j=-h;j<=h;++j)
        {
            const int span=int(w*FMath::Sqrt(1.f-float(j*j)/((h+.4f)*(h+.4f))));
            U.Box(Left+2*(x-span),Top+2*(y+j),4*span+2,2.2f,Ink(tint));
        }
    };
    constexpr uint32 leaf=0x6abc47, green=0x36773d, light=0xffedb0;
    auto crown=[&](){
        oval(11,6,4,2,green); oval(16,5,2,4,leaf); oval(21,6,4,2,leaf);
    };
    auto shine=[&](int x,int y){oval(x,y,2,1,light);};
    auto stem=[&](){oval(16,6,1,4,0xaf7948); oval(21,5,4,2,leaf);};
    oval(16,28,11,1,0x142820);
    switch(Id)
    {
    case 0: // Potato
        oval(12,19,9,8,0xb07a44); oval(19,14,9,9,Skin); oval(12,17,8,8,Skin);
        oval(18,21,6,3,Skin); shine(12,12);
        oval(8,18,1,1,0x925f34); oval(17,16,1,1,0x925f34); oval(22,10,1,1,0x925f34); break;
    case 1: case 3: case 7:
        crown(); oval(15,25,1,4,Id==3?Skin:light);
        oval(16,18,9,8,Id==3?Skin:0xffefd5); oval(16,14,10,Id==7?5:7,Id==7?0xa460b9:Skin);
        shine(11,12); break;
    case 2:
        oval(22,6,2,5,leaf); oval(26,8,4,2,green);
        for(int n=0;n<16;++n) oval(20-n,11+n,6-n/3,5-n/3,Skin);
        shine(17,10); oval(17,17,2,1,0xd66118); oval(9,20,1,1,0xd66118); break;
    case 4: case 16:
        oval(16,9,2,6,Skin); oval(16,13,6,4,Skin);
        for(int k=-1;k<=1;++k) oval(16+6*k,19,5,8,k==0?Skin:(Id==4?0xc8864a:0xd5c9ce));
        shine(15,14); break;
    case 5: case 6: case 17: case 19:
        oval(16,18,11,10,green);
        for(int k=-2;k<=2;++k)
        {
            int d=FMath::Abs(k);
            oval(16+5*k,10+d*3,Id==19?3:5,Id==17?7:5,d%2?leaf:Skin);
            oval(16+4*k,21-d,4,5,k%2?green:leaf);
        }
        if(Id==6) {oval(16,16,8,9,Skin);oval(19,19,6,6,leaf);}
        if(Id==17) oval(16,21,1,8,0xbce885);
        if(Id==19) oval(16,18,3,7,0xaece75);
        break;
    case 8:
        oval(16,21,4,7,0x9fd66c); oval(10,14,7,6,green); oval(22,14,7,6,Skin);
        oval(16,10,7,7,0x50a455); oval(14,8,3,2,leaf); break;
    case 9:
        oval(16,15,7,12,Skin);
        for(int j=7;j<=22;j+=4) for(int i=12;i<=20;i+=4) oval(i,j,1,1,light);
        for(int j=0;j<10;++j) for(int d:{-1,1}) oval(16+d*(10-j),16+j,2,3,leaf);
        break;
    case 10: case 13: case 15: case 34: case 35:
        for(int j=0;j<16;++j)
        {
            const int r=Id==35?3:(Id==13?4:(Id==34?8:(j<8?4:7)));
            oval(23-j+(Id==35?j*(15-j)/10:0),7+j,r,r,Skin);
        }
        if(Id!=35) oval(24,5,3,2,green);
        shine(15,12); break;
    case 11: case 12: case 14: case 25: case 27: case 32:
        stem();
        for(int k=-1;k<=1;++k)
            oval(16+k*(Id==14?7:5),17,6,Id==11?10:8,k?Skin:(Id==14?0xffa519:Skin));
        if(Id==12) crown();
        if(Id==27 || Id==32) oval(17,15,1,6,0xe26c42);
        shine(10,13); break;
    case 18:
        for(int k=0;k<17;++k) oval(8+k,25-k,3,3,k<8?light:Skin);
        oval(17,9,2,7,leaf); oval(24,15,6,2,green); break;
    case 20:
        for(int j=0;j<14;++j) oval(16,11+j,10-j/2,3,Skin);
        crown(); for(int j=0;j<3;++j) for(int k=0;k<3-j;++k) oval(11+2*j+5*k,13+j*5,1,1,light);
        break;
    case 21: case 22: case 23: case 24:
        stem();
        for(int j=0;j<3;++j) for(int k=0;k<3-j;++k)
        {
            int x=9+j*3+k*7,y=11+j*6;
            oval(x,y,5,5,Id==23?0x473054:Skin);
            oval(x-1,y-2,1,1,Id==21?0x95beff:0xe2aad9);
        }
        if(Id==24) oval(15,26,4,4,Skin);
        break;
    case 26: stem(); oval(16,13,6,6,Skin); oval(16,20,10,8,Skin); shine(12,16); break;
    case 33:
        for(int n=0;n<14;++n){oval(18-n/2,5+n,1,1,green); oval(18+n/3,5+n,1,1,leaf);}
        oval(11,21,7,7,Skin); oval(23,19,6,6,0xdd3045); shine(9,18); shine(21,16); break;
    case 36:
        crown(); oval(16,18,9,11,Skin);
        for(int j=11;j<=23;j+=4) for(int i=11;i<21;i+=5) oval(i+j%3,j,1,1,0xb97926);
        break;
    case 37:
        oval(16,18,14,10,Skin);
        for(int i=7;i<=25;i+=6) oval(i,18,1,8,0x8ed852);
        break;
    case 38: case 39:
        if(Id==39) crown();
        oval(16,17,11,12,Skin); oval(16,17,9,10,Id==38?0x9cd449:0xffede4);
        for(int j=0;j<8;++j) oval(16+int(5*FMath::Cos(j*.785f)),17+int(6*FMath::Sin(j*.785f)),1,1,0x34332c);
        if(Id==38) oval(16,17,2,3,light);
        break;
    default:
        stem(); oval(16,18,Id==29?13:10,Id==31?11:9,Skin); shine(12,13);
        if(Id==30){oval(16,18,8,7,0xccf287); oval(16,18,1,7,light);}
        break;
    }
}
}

void AAcreHUD::DrawMarket(AcreUI::Painter& U, ALand* Game)
{
    using namespace AcreUI;
    FarmSim& S=Game->s;
    if(!bWasShopping) { MarketTab=S.selected/20; bWasShopping=true; }
    const float L=U.W-840,T=U.H*.5f-416;
    U.Card(L-20,T-18,820,868);
    U.Label(L,T,205,TEXT("Farm market"),31,Gold);
    U.Label(L+210,T+4,155,FString::Printf(TEXT("%d x %d land"),S.size,S.size),20,Muted);
    if(S.size<30 && U.Button(L+364,T,276,TEXT("Expand   ")+Dollars(S.landCost())))
    {
        int before=S.size;
        S.expand();
        Game->Sound(before==S.size?TEXT("error"):TEXT("expand"));
    }
    if(U.Button(L+650,T,130,TEXT("P   Close"))) Game->Panel(0);
    for(int tab=0;tab<2;++tab)
        if(U.Button(L+394*tab,T+53,386,tab?TEXT("Fruits"):TEXT("Vegetables"),MarketTab==tab,44))
        {
            MarketTab=tab;
            S.message.clear();
        }
    for(int j=0;j<20;++j)
    {
        const int i=20*MarketTab+j;
        const auto& crop=S.crops[i];
        const float x=L+(j%4)*197, y=T+107+(j/4)*92;
        if(U.Button(x,y,189,TEXT(""),i==S.selected,85))
        {
            S.selected=i;
            S.message.clear();
        }
        bool hot=i==S.selected || (U.X>=x && U.X<x+189 && U.Y>=y && U.Y<y+85);
        U.Box(x+5,y+9,66,66,Ink(0x1a312c));
        Produce(U,x+6,y+10,i,crop.color);
        U.Label(x+77,y+9,107,UTF8_TO_TCHAR(crop.name.c_str()),20,hot?Coal:Paper);
        U.Label(x+77,y+34,107,FString::Printf(TEXT("%s  /  %d seeds"),*Dollars(crop.cost),crop.seeds),17,hot?Coal:Sage);
        U.Label(x+77,y+56,107,FString::Printf(TEXT("%d in stock"),crop.stock),16,hot?Coal:Muted);
    }
    auto& selected=S.crops[S.selected];
    U.Label(L,T+570,180,UTF8_TO_TCHAR(selected.name.c_str()),26,Gold);
    U.Label(L+190,T+573,590,FString::Printf(TEXT("Seed %s    /    %d s grow time    /    Sells for %s each"),
        *Dollars(selected.cost),selected.seconds,*Dollars(selected.price)),21,Paper,1);
    for(int j=0;j<2;++j)
        if(U.Button(L+j*136,T+611,129,j?TEXT("Buy 10"):TEXT("Buy 1"),false,43))
        {
            const auto cash=S.cash;
            S.buy(S.selected,j?10:1);
            Game->Sound(cash==S.cash?TEXT("error"):TEXT("buy"));
        }
    if(U.Button(L+272,T+611,185,FString::Printf(TEXT("Sell stock (%d)"),selected.stock),false,43))
    {
        Game->Sound(selected.stock?TEXT("sell"):TEXT("error"));
        S.sell(S.selected);
    }
    for(int j=0;j<=int(S.married);++j)
        if(U.Button(L+465+j*160,T+611,155,j?TEXT("Feed wife"):TEXT("Eat"),false,43))
        {
            const int before=selected.stock;
            S.eat(S.selected,j);
            Game->Sound(before==selected.stock?TEXT("error"):(j?TEXT("feed"):TEXT("eat")));
        }
    int counts[]={S.goldVeg,S.goldFruit,S.eggs};
    const TCHAR* types[]={TEXT("gold veg"),TEXT("gold fruit"),TEXT("egg")};
    for(int i=0;i<3;++i)
        if(U.Button(L+263*i,T+666,254,FString::Printf(TEXT("Sell %s (%d)"),types[i],counts[i])))
        {
            Game->Sound(counts[i]?TEXT("sell"):TEXT("error"));
            S.sellRare(i);
        }
    if(U.Button(L,T+716,780,S.eggs?TEXT("Sell all including egg  /  NUCLEAR STRIKE"):TEXT("Sell all produce"),true,53))
    {
        const auto cash=S.cash;
        S.sellAll();
        Game->Sound(cash==S.cash?TEXT("error"):TEXT("sell"));
    }
    U.Label(L,T+788,780,S.message.empty()?FString(TEXT("Select a crop to buy seeds or sell your harvest.")):FString(UTF8_TO_TCHAR(S.message.c_str())),21,Sage,.5f);
}
