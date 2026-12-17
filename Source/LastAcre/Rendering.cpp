#include "Land.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/DirectionalLightComponent.h"
#include "Scenery.inl"

// Pack layer, mesh and tint so that repeated geometry shares a single draw batch.
void ALand::Shape(int type,FVector p,FVector dim,uint32 tint,FRotator r)
{
    auto* mesh=shapes[type].Get();
    const auto bounds=mesh->GetBounds();
    const FVector scale=dim/(bounds.BoxExtent*2.);
    const uint64 key=(uint64(layer)<<32)|(type<<24)|tint;
    pending.FindOrAdd(key).Emplace(r.Quaternion(),p-r.RotateVector(scale*bounds.Origin),scale);
}

void ALand::Box(FVector p,FVector dim,uint32 tint,FRotator r){Shape(0,p,dim,tint,r);}
void ALand::Ball(FVector p,FVector dim,uint32 tint,FRotator r){Shape(1,p,dim,tint,r);}
void ALand::Cone(FVector p,FVector dim,uint32 tint,FRotator r){Shape(2,p,dim,tint,r);}

void ALand::Commit()
{
    for(auto& item:batches)
        if(int(item.Key>>32)==layer && !pending.Contains(item.Key) && item.Value->GetInstanceCount())
            item.Value->ClearInstances();

    for(auto& item:pending)
    {
        auto*& group=batches.FindOrAdd(item.Key);
        if(!group)
        {
            group=NewObject<UInstancedStaticMeshComponent>(this);
            group->SetMobility(EComponentMobility::Movable);
            group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            group->SetCanEverAffectNavigation(false);
            group->SetStaticMesh(shapes[(item.Key>>24)&255]);
            auto* mat=UMaterialInstanceDynamic::Create(paint,group);
            const uint32 rgb=item.Key&0xffffff;
            mat->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor(rgb>>16,rgb>>8,rgb,255)));
            group->SetMaterial(0,mat);
            group->SetCastShadow(layer!=4 && layer!=5);
            group->RegisterComponent();
        }
        if(group->GetInstanceCount()==item.Value.Num())
            group->BatchUpdateInstancesTransforms(0,item.Value,true,true,true);
        else
        {
            group->ClearInstances();
            group->AddInstances(item.Value,false,true,false);
        }
    }
    pending.Reset();
}

void ALand::DrawWorld()
{
    if(!lastSize){layer=1;Landscape();Commit();}
    const bool ruined=scene==EScene::Luck || (scene==EScene::Nuke && elapsed>=10);
    if(dirty || ruined!=houseGone)
    {
        houseGone=ruined;
        layer=2;
        if(!ruined) House();
        Commit();
    }
    if(lastSize!=s.size)
    {
        layer=3; Plot(); Commit();
        lastSize=s.size;
        dirty=true;
    }
    if(anim>=nextWeather || dirty)
    {
        layer=4; Weather(); Commit();
        layer=5; Flow(); Commit();
        nextWeather=anim+.095;
        uint32 h=1;
        for(auto& tile:s.plots)
            h=h*16777619u+tile.stage+tile.crop*8+tile.rare*512;
        if(h!=plantHash || dirty)
        {
            layer=6; Plants(); Commit(); plantHash=h;
        }
    }
    if(anim>=nextLight || dirty)
    {
        const double u=s.clock;
        const double daylight=FMath::Clamp(FMath::Min(u,420.-u)/30.,0.,1.);
        moon->SetIntensity(float(.42+.43*(1.-daylight)));
        const double altitude=FMath::Max(.0,FMath::Sin(PI*u/420.));
        sun->SetWorldRotation(FRotator(-12-50*altitude,125+125*u/540.,0));
        sun->SetIntensity(float(.63+daylight*(1.6+3*altitude)*(1-.27*s.weather)));
        sun->SetLightColor(FMath::Lerp(FLinearColor(.27f,.43f,1),FMath::Lerp(
            FLinearColor(1,.45f,.21f),FLinearColor(1,.96f,.84f),float(altitude)),float(daylight)));
        nextLight=anim+.25;
    }
    layer=7; People(); Commit();
    dirty=false;
}

