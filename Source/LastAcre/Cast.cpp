#include "Land.h"

namespace
{
    enum ECastRole { VisitorRole, ArmyRole, FarmerRole };
    constexpr uint32 Iron=0x242b30, Olive=0x536039, Khaki=0x96905c, Brass=0xb77a35;
    constexpr uint32 Skin=0xcf895e, Chocolate=0x532f23, Denim=0x345878, Coral=0xe26e4f;
}

// Local X is forward. Both seated and standing poses share the upper body.
void ALand::Figure(FVector p,double yaw,int role,bool seated,bool child)
{
    const FRotator facing(0,yaw,0);
    const bool lady=role==VisitorRole;
    const bool army=role==ArmyRole;
    const uint32 shirt=lady?Coral:(army?Olive:Denim);
    const uint32 pants=army?Olive:Denim;
    const double lift=seated?-26.:0.;
    auto pos=[&](double x,double y,double z){return p+facing.RotateVector(FVector(x,y,z+lift));};
    for(int side : {-1,1})
    {
        if(seated)
        {
            Box(pos(22,side*12,87),FVector(58,19,21),pants,facing);
            Box(pos(41,side*12,57),FVector(18,19,49),pants,facing);
        }
        else Box(pos(0,side*12,51),FVector(18,19,81),pants,facing);
        Box(pos(seated?47:6,side*12,8-lift),FVector(31,20,15),Iron,facing);
    }
    Box(pos(0,0,111),FVector(31,46,53),shirt,facing);
    Box(pos(0,0,91),FVector(34,47,8),Chocolate,facing);
    Box(pos(18,0,91),FVector(3,12,7),Brass,facing);
    Ball(pos(0,0,151),FVector(39,37,44),Skin,facing);
    Ball(pos(-5,0,163),FVector(41,43,28),Chocolate,facing);
    for(int side : {-1,1})
    {
        Ball(pos(18,side*7,152),FVector(5,5,7),Iron);
        if(lady) Ball(pos(-9,side*15,145),FVector(29,14,55),Chocolate,facing);
        const bool bent=child||army;
        Box(pos(1,side*29,119),FVector(16,15,35),shirt,facing);
        Box(pos(bent?19:3,side*29,bent?108:93),FVector(bent?39:14,13,bent?14:30),shirt,facing);
        Ball(pos(bent?37:5,side*28,bent?108:77),FVector(15,14,15),Skin);
    }
    Box(pos(18,0,143),FVector(3,10,2),Chocolate,facing);
    if(army)
    {
        Ball(pos(0,0,166),FVector(50,46,30),Olive,facing);
        Box(pos(18,0,118),FVector(12,44,40),Khaki,facing);
        for(int i=-1;i<=1;++i) Box(pos(26,14*i,113),FVector(8,11,19),Olive,facing);
        Box(pos(33,0,111),FVector(17,62,11),Iron,facing);
        Box(pos(73,-11,112),FVector(87,8,8),Iron,facing);
        Box(pos(47,-11,103),FVector(12,8,20),Iron,facing);
        // Shoulder patch.
        Box(pos(0,37,122),FVector(14,2,10),0xece6cc,facing);
        for(int dz : {-3,0,3}) Box(pos(0,39,122+dz),FVector(14,1,1),Coral,facing);
        Box(pos(-4,40,124),FVector(6,1,5),Denim,facing);
    }
    else
    {
        Ball(pos(0,0,168),FVector(74,72,7),Khaki,facing);
        Ball(pos(0,0,174),FVector(47,47,22),Khaki,facing);
        Box(pos(0,0,172),FVector(39,39,5),Chocolate,facing);
    }
    if(child)
    {
        Ball(pos(37,0,119),FVector(26,63,24),0xfce5b7,facing);
        Ball(pos(38,-21,127),FVector(22,23,22),Skin);
        Ball(pos(37,-24,135),FVector(22,23,12),Denim);
        for(int side : {-1,1}) Ball(pos(48,-21+side*4,128),FVector(2,3,3),Iron);
    }
}

void ALand::Chopper(FVector p)
{
    Ball(p+FVector(0,0,137),FVector(249,532,219),Olive);
    Ball(p+FVector(0,155,156),FVector(225,268,139),0x28434e);
    Box(p+FVector(0,235,168),FVector(9,103,140),Iron);
    Box(p+FVector(0,-346,174),FVector(55,482,54),Olive,FRotator(0,0,-9));
    Box(p+FVector(0,-557,246),FVector(27,76,176),Olive,FRotator(0,0,20));
    Box(p+FVector(0,-534,210),FVector(231,59,14),Khaki);
    for(int side : {-1,1})
    {
        Box(p+FVector(side*112,-13,125),FVector(15,151,152),Iron);
        Box(p+FVector(side*113,108,167),FVector(11,74,64),0x28434e);
        Box(p+FVector(side*100,0,13),FVector(19,400,19),Iron);
        for(int y : {-111,111}) Box(p+FVector(side*88,y,49),FVector(16,16,95),Iron,FRotator(side*18,0,0));
        Ball(p+FVector(side*117,-90,179),FVector(17,17,17),side>0?Coral:0x9cff8a);
    }
    Box(p+FVector(0,0,255),FVector(33,33,91),Iron);
    for(int blade : {0,90})
    {
        Box(p+FVector(0,0,304),FVector(612,29,9),Iron,FRotator(0,blade+anim*787,0));
        Box(p+FVector(27,-566,260),FVector(8,168,15),Iron,FRotator(0,0,blade+anim*1340));
    }
}

void ALand::People()
{
    const FVector player=GetActorLocation();
    auto toward=[](FVector from,FVector to){return (to-from).Rotation().Yaw;};
    if(scene==EScene::Flight)
    {
        const double down=FMath::Clamp(1.-elapsed/4.,0.,1.);
        const double up=FMath::Clamp((elapsed-10.)/4.,0.,1.);
        Chopper(FVector(-450,350+2400*up*up,1500*down*down+1800*up*up));
        const FVector door(-323,320,47), exitPoint(-330,150,0);
        const FVector hero(-365,-225,0), partner(-515,-265,0);
        const double board=FMath::Clamp((elapsed-7.)/3.,0.,1.);
        if(board<1)
        {
            Figure(FMath::Lerp(hero,door,board),86,FarmerRole);
            if(s.married) Figure(FMath::Lerp(partner,door,board),66,VisitorRole,false,s.baby);
        }
        if(elapsed>=4 && elapsed<9)
        {
            const double out=FMath::Clamp(FMath::Min(elapsed-4.,9.-elapsed),0.,1.);
            Figure(FMath::Lerp(door,exitPoint,out),elapsed<8?-94:90,ArmyRole);
        }
        return;
    }
    if(scene==EScene::Nuke)
    {
        const FVector hero(-400,-250,0);
        const double blast=FMath::Clamp(elapsed-10.,0.,2.);
        if(elapsed<11.45) Figure(hero,-30,FarmerRole);
        if(elapsed>7.)
        {
            for(int y : {-490,-385})
            {
                const FVector soldier(-100+FMath::Max(0.,10.-elapsed)*160,y,0);
                Figure(soldier,toward(soldier,hero),ArmyRole);
                if(elapsed>=11 && elapsed<11.45)
                {
                    const FVector muzzle=soldier+FVector(0,0,112)+(hero-soldier).GetSafeNormal()*120;
                    Ball(muzzle,FVector(51,51,51),0xffdf55);
                    Box((muzzle+hero+FVector(0,0,112))*.5,FVector((hero-soldier).Size()-120,4,4),0xffdf55,
                        (hero-soldier).Rotation());
                }
            }
        }
        const FVector target(-1270,0,0);
        if(elapsed<10)
        {
            const FVector bomb=target+FVector(0,0,(10.-elapsed)*920+120);
            Ball(bomb,FVector(82,82,232),Iron);
            Box(bomb+FVector(0,0,97),FVector(157,23,68),Khaki);
        }
        else
        {
            const double k=FMath::Min(1.,blast*2+.02);
            Ball(target,FVector(2900,2900,87)*k,0xffdf55);
            Ball(target+FVector(0,0,260*k),FVector(1180,1180,1170)*k,0xff8321);
            for(int i=0;i<18;++i)
            {
                const FVector plume(FMath::Cos(i*2.4)*430,FMath::Sin(i*2.4)*430,198+49*i+blast*142);
                Ball(target+plume*k,FVector(534,534,577)*k,i<8?0xffdf55:(i<13?0xff8321:Iron));
            }
        }
        return;
    }
    if(s.married) Figure(FVector(-1420,25,0),-90,VisitorRole,true,s.baby);
    else if(s.woman) Figure(visitor,toward(visitor,player),VisitorRole);
    if(s.enemy)
    {
        const FRotator stalk(0,toward(threat,player),0);
        const uint32 cloak=s.golden?0xfbc329:0x241d25;
        const uint32 metal=s.golden?0xffed87:Brass;
        auto at=[&](double x,double y,double z){return threat+stalk.RotateVector(FVector(x,y,z));};
        for(int side : {-1,1})
        {
            Box(at(0,side*19,59),FVector(14,14,120),Iron,stalk);
            Box(at(0,side*68,166),FVector(12,93,14),metal,stalk);
            Box(at(0,side*108,124),FVector(12,10,98),Iron,stalk);
            for(int n=0;n<3;++n)
                Box(at(n*6-6,side*108,67-n*3),FVector(3,4,26),metal,stalk);
        }
        Cone(at(0,0,138),FVector(111,124,167),cloak,stalk);
        for(int n=0;n<11;++n)
            Box(at(0,n*10-50,120),FVector(29,12,114+24*FMath::Sin(anim*3+n)),cloak,stalk);
        Ball(at(0,0,221),FVector(57,57,64),metal);
        Cone(at(0,0,226),FVector(89,89,95),metal);
        Ball(at(0,0,182),FVector(97,97,14),metal);
        Ball(at(20,0,175),FVector(21,21,26),Iron);
        Box(at(27,0,212),FVector(9,40,12),Iron,stalk);
        Box(at(32,0,212),FVector(4,29,4),s.golden?0xffed87:0xff4627,stalk);
    }

    if(scene!=EScene::Play) return;
    const FVector hand=player+FVector(0,0,165)+look.RotateVector(FVector(63,37,-29));
    {
        const FRotator shaft(look.Pitch+42,look.Yaw,0);
        Box(hand,FVector(57,4,4),Brass,shaft);
        Box(hand+shaft.Vector()*28,FVector(19,15,3),Iron,shaft);
        Ball(hand+shaft.Vector()*36,FVector(11,15,3),Iron,shaft);
    }
}
