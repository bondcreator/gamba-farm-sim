#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AcreHUD.generated.h"

namespace AcreUI { struct Painter; }
class ALand;

UCLASS()
class LASTACRE_API AAcreHUD : public AHUD
{
    GENERATED_BODY()
public:
    AAcreHUD();
    UPROPERTY() TObjectPtr<class UFont> Typeface;
    virtual void DrawHUD() override;

private:
    void DrawDeveloper(AcreUI::Painter& U, ALand* Game);
    void DrawMarket(AcreUI::Painter& U, ALand* Game);

    int32 MarketTab = 0;
    int32 DevTab = 0;
    int32 Amount = 100000;
    bool bReplaceAmount = true;
    bool bWasShopping = false;
};

