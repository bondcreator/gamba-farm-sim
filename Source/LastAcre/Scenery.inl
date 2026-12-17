// Included by the farm pawn. Each method populates a separate instance batch.
// All lengths are centimetres. Scenery randomness never consumes a gameplay roll.
void ALand::Landscape()
{
    FRandomStream prairie(831);
    Box(FVector(0,0,-54),FVector(240000,240000,100),0x7caa50);
    for (int i=0;i<44;++i)
    {
        const double angle = i*2.399963;
        const double distance = prairie.FRandRange(31000,41000);
        const bool glacier = FMath::Cos(angle)<-0.24;
        const double h = prairie.FRandRange(5500,12200)*(glacier?1.3:1.);
        const double width = prairie.FRandRange(13000,23500);
        FVector base(FMath::Cos(angle)*distance,FMath::Sin(angle)*distance,0);
        Cone(base+FVector(0,0,h*.5),FVector(width,width,h),glacier?0x68859a:0x827e74);
        if(glacier)
            Cone(base+FVector(0,0,h*.805),FVector(width*.41,width*.41,h*.4),0xe7f6ff);
        base*=.83;
        Cone(base+FVector(0,0,h*.19),FVector(width,width,h*.4),0x52765e);
    }

    // A stepped cliff, with four overlapping curtains of water and a plunge pool.
    Cone(FVector(23500,0,6250),FVector(14600,16800,12500),0x716a5c);
    for(int flank : {-1,1})
    {
        Cone(FVector(20700,3000*flank,5340),FVector(13300,11400,10700),0x686760);
        Cone(FVector(17700,5500*flank,2260),FVector(12500,9900,4600),0x4a7758);
    }
    for(int i=0;i<4;++i)
    {
        const int front=14500+1600*i;
        const int h=3200*(i+1);
        Box(FVector(front+1800,0,h/2-15),FVector(3600,4100,h),0x736d61);
        Box(FVector(front-60,0,h-1600),FVector(230,1850-240*i,3280),0x61bbcc);
        Box(FVector(front+770,0,h),FVector(1660,1850-240*i,70),0x8de2eb);
        Ball(FVector(front-240,0,h-3180),FVector(650,2380-240*i,530),0xd3f7fc);
    }
    Ball(FVector(13930,0,-40),FVector(5100,7400,114),0x50a7b0);

    for(int i=0;i<330;++i)
    {
        const double angle=i*2.399963;
        const double distance = i<135?prairie.FRandRange(4350,11500):prairie.FRandRange(11500,27500);
        const double tx=1450+FMath::Cos(angle)*distance;
        const double ty=2050+FMath::Sin(angle)*distance;
        // Maximum enclosure is [-1900,5090] x [-900,5090].
        // Leave twice the largest crown radius beyond even this future fence.
        if((tx>-2900 && tx<6090 && ty>-1900 && ty<6090) ||
           (tx>10400 && FMath::Abs(ty)<4200)) continue;
        const FVector root(tx,ty,0);
        const double k=prairie.FRandRange(.62,1.45);
        Box(root+FVector(0,0,160)*k,FVector(54,54,340)*k,0x604633);
        if(tx<0 || i%3==0)
        {
            Cone(root+FVector(0,0,395)*k,FVector(453,453,518)*k,0x215944);
            Cone(root+FVector(0,0,552)*k,FVector(321,321,456)*k,0x397956);
        }
        else
        {
            Ball(root+FVector(0,0,394)*k,FVector(605,530,356)*k,0x427c39);
            Ball(root+FVector(93,-15,518)*k,FVector(387,360,274)*k,0x679438);
        }
    }
    for (int i=0;i<200;++i)
    {
        const FVector tuft(prairie.FRandRange(-5400,8100),prairie.FRandRange(-4400,8200),7);
        if(tuft.X>-1770 && tuft.X<4820 && tuft.Y>-760 && tuft.Y<4820) continue;
        Cone(tuft,FVector(27,34,33),0x5d902f);
        Cone(tuft+FVector(14,9,0),FVector(18,23,27),0x9ebe45,FRotator(24,0,0));
        if(i%3==0) Ball(tuft+FVector(0,0,15),FVector(10,10,7),0xffcd53);
    }
}

void ALand::Weather()
{
    const uint32 tint=s.weather==2?0x667587:(s.weather==1?0xb6c3cb:0xfaf5e3);
    FRandomStream wind(71);
    for(int i=0;i<(s.weather?48:20);++i)
    {
        const double travel=wind.FRandRange(0,49000)+anim*(s.weather?322:107);
        const FVector cloud(FMath::Fmod(travel,49000.)-24500,wind.FRandRange(-23500,23500),
                            wind.FRandRange(6000,8500));
        const double k=s.weather?1.6:1.;
        Ball(cloud,FVector(5150,3350,860)*k,tint);
        Ball(cloud+FVector(500,100,350)*k,FVector(2370,1930,1550)*k,tint);
    }
    if(s.weather==2)
    {
        FRandomStream drops(static_cast<int>(anim*10));
        const FVector viewpoint=GetActorLocation();
        for(int i=0;i<165;++i)
        {
            const FVector drop(viewpoint.X+drops.FRandRange(-870,870),viewpoint.Y+drops.FRandRange(-870,870),
                               drops.FRandRange(20,625));
            if(drop.X>-1720 && drop.X<-780 && drop.Y>-720 && drop.Y<920) continue;
            Box(drop,FVector(1,1,47),0xb9d9ed,FRotator(-13,0,0));
        }
    }
    for(int i=0;i<4;++i)
    {
        for(int stripe=0;stripe<10;++stripe)
        {
            const double fall=FMath::Fmod(5000*anim+stripe*683,3180.);
            const double breadth=1600-240*i;
            Box(FVector(14302+1600*i,breadth*(stripe/9.-.5),3200*(i+1)-fall),
                FVector(74,74,445),stripe%2?0xd3f7fc:0x8de2eb);
        }
    }
}

void ALand::Plot()
{
    const double farEdge=160*(s.size-1)+450;
    auto rails=[this](FVector begin, FVector end)
    {
        const bool alongX=begin.X!=end.X;
        const int spans=FMath::CeilToInt((end-begin).Size()/285.);
        const FVector step=(end-begin)/spans;
        for(int n=0;n<=spans;++n)
        {
            const FVector post=begin+step*n;
            Box(post+FVector(0,0,62),FVector(19,19,138),0x69452e);
            Box(post+FVector(0,0,131),FVector(22,22,8),0xd29c60);
        }
        for(int h : {41,98})
            Box((begin+end)*.5+FVector(0,0,h),alongX?FVector(end.X-begin.X,10,21):FVector(10,end.Y-begin.Y,21),0xac7648);
    };
    for(double edge : {-1900.,farEdge})
    {
        rails(FVector(edge,-900,0),FVector(edge,-290,0));
        rails(FVector(edge,-50,0),FVector(edge,farEdge,0));
    }
    for(double edge : {-900.,farEdge})
    {
        rails(FVector(-1900,edge,0),FVector(-550,edge,0));
        rails(FVector(-310,edge,0),FVector(farEdge,edge,0));
    }

    const double length=160*s.size;
    for(int col=0;col<s.size;++col)
    {
        if(col%2)
        {
            Box(FVector(col*160,length*.5-80,-2),FVector(160,length,8),0x329ead);
            for(int bank : {-1,1})
                Box(FVector(col*160+bank*76,length*.5-80,3),FVector(9,length,12),0x734735);
        }
        else
        {
            for(int row=0;row<s.size;++row)
                Box(FVector(col*160,row*160,1),FVector(158,158,13),row%2?0xb0794c:0xa66d43);
        }
    }
}

void ALand::Flow()
{
    const double length=s.size*160;
    for(int col=1;col<s.size;col+=2)
    {
        for(int ripple=0;ripple<s.size;ripple+=2)
        {
            const double offset=FMath::Fmod(125*anim+227*col+320*ripple/2,length-45);
            const double drift=40*FMath::Sin(2.7*ripple+col+anim);
            Box(FVector(160*col+drift,offset-57,3),FVector(11,43,1),0x91e6ea);
            Box(FVector(160*col-drift,offset-53,3),FVector(7,22,1),0x67cbd2);
        }
    }
}

void ALand::Plants()
{
    for(int col=0;col<s.size;col+=2)
        for(int row=0;row<s.size;++row)
        {
            const auto& bedCell=s.cell(col,row);
            const int stage=bedCell.stage;
            if(stage<1) continue;
            const FVector base(col*160,row*160,8);
            Ball(base,FVector(126,125,21),stage>=3?0x492d22:0x805334);
            if(stage==1) continue;
            if(stage<=3)
            {
                Ball(base+FVector(0,0,11),FVector(17,11,9),0xf0cf94);
                continue;
            }
            const int id=bedCell.crop;
            const bool ripe=stage==6;
            const double k=ripe?1:(stage==5?.62:.28);
            const bool orchard=id>=25 && id<=35;
            const bool tall=orchard || id==9 || id==18;
            const double h=(tall?107:54)*k;
            Box(base+FVector(0,0,11+h*.5),FVector(8*k,8*k,h),orchard?0x815337:0x397435);
            const FVector tip=base+FVector(0,0,11+h);
            for(int b : {-1,1})
                Ball(tip+FVector(16*b,0,0)*k,FVector(47,22,12)*k,b>0?0x70b13b:0x488731,FRotator(b*34,0,0));
            if(stage==4) continue;
            if(orchard)
                Ball(tip,FVector(79,79,65)*k,0x488731);
            if(bedCell.rare==2)
            {
                Ball(tip+FVector(0,-28,15)*k,FVector(40,40,57)*k,0xffc313);
                Ball(tip+FVector(-9,-44,26)*k,FVector(7,6,15)*k,0xfff6bd);
                continue;
            }
            const uint32 skin=bedCell.rare?0xffc313:s.crops[id].color;
            const bool slender=id==2 || id==9 || id==10 || id==13 || id==18 || id==35;
            const bool heavy=id==14 || id==15 || id==36 || id==37;
            const bool berry=id>=20 && id<25;
            const FVector size=slender?FVector(17,17,48):(heavy?FVector(58,55,49):
                              (berry?FVector(18,18,21):FVector(31,31,32)));
            const int count=heavy?1:(berry?5:(orchard?3:2));
            for(int n=0;n<count;++n)
            {
                const double phi=6.283185*n/count+id;
                const double radius=heavy?0:(orchard?40:21);
                const FVector at=tip+FVector(FMath::Cos(phi)*radius,FMath::Sin(phi)*radius,
                                             heavy?-18:(tall?-11:-13+n*3))*k;
                Ball(at,size*k,skin,FRotator(slender?20:0,n*76,0));
                if(ripe || heavy)
                    Ball(at+FVector(0,0,size.Z*.48)*k,FVector(12,9,7)*k,0x81bc36);
            }
            if(ripe)
            {
                const FVector glint=tip+FVector(0,0,orchard?51:30);
                Box(glint,FVector(3,3,15),0xffed89);
                Box(glint,FVector(12,12,3),0xffed89);
            }
        }
}

void ALand::House()
{
    constexpr uint32 red=0xa53f30, cream=0xffe6b9, oak=0x82502f, pine=0xc18650;
    // Board and batten ranch house with a corrugated metal gable.
    Box(FVector(-1250,100,-6),FVector(915,1620,14),oak);
    for(int i=0;i<32;++i)
        Box(FVector(-1250,-675+i*50,1),FVector(900,48,3),i%3?0xbb814d:0xae703f);
    Box(FVector(-1700,100,168),FVector(20,1620,345),red);
    for(int end : {-700,200,900})
    {
        Box(FVector(-1250,end,168),FVector(915,20,345),red);
        for(int i=0;i<14;++i)
            Box(FVector(-1250,end,347+13*i),FVector(875-64*i,20,14),red);
        for(int post : {-1700,-800})
            Box(FVector(post,end,166),FVector(29,29,350),cream);
    }
    Box(FVector(-800,-518,168),FVector(20,365,345),red);
    Box(FVector(-800,18,168),FVector(20,365,345),red);
    for(int i=0;i<18;++i)
    {
        const int batten=-675+50*i;
        if(batten<-335 || batten>-165)
            Box(FVector(-788,batten,166),FVector(6,8,332),0x833324);
    }
    Box(FVector(-800,-250,296),FVector(20,190,86),red);
    for(int jamb : {-345,-155})
        Box(FVector(-800,jamb,127),FVector(32,20,255),cream);
    Box(FVector(-800,-250,256),FVector(33,220,18),cream);
    Box(FVector(-800,550,301),FVector(30,720,76),oak);
    Box(FVector(-800,550,263),FVector(36,720,16),cream);
    for(int facing : {-1,1})
    {
        const FRotator slope(-22*facing,0,0);
        Box(FVector(-1250+240*facing,100,435),FVector(522,1740,18),0x45565a,slope);
        for(int seam=0;seam<30;++seam)
            Box(FVector(-1250+240*facing,-765+seam*59,446),FVector(522,6,6),0x70858a,slope);
        for(int eave : {-770,970})
            Box(FVector(-1250+240*facing,eave,426),FVector(526,15,26),cream,slope);
        Box(FVector(-1250+480*facing,100,330),FVector(18,1750,30),cream);
        for(int pane : {-518,18})
        {
            Box(FVector(-800+16*facing,pane,166),FVector(8,162,155),cream);
            for(int u : {-1,1}) for(int v : {-1,1})
                Box(FVector(-800+21*facing,pane+37*u,166+35*v),FVector(4,65,60),0x74a4ad);
            Box(FVector(-800+20*facing,pane,87),FVector(31,185,10),cream);
        }
    }
    Box(FVector(-1250,100,535),FVector(34,1750,21),0x2f434a);
    Box(FVector(-1540,-525,494),FVector(73,73,236),0x70362d);
    Box(FVector(-1540,-525,613),FVector(95,95,24),0x50352b);
    for(int lantern : {-385,-116,257,850})
    {
        Box(FVector(-769,lantern,219),FVector(25,24,43),0xffcf6b);
        Cone(FVector(-769,lantern,248),FVector(46,46,24),0x252f34);
    }

    // A woven rug, quilted bed and spindle chair. Seat faces -Y.
    Box(FVector(-1340,-240,4),FVector(495,254,3),0x165a61);
    for(int fringe : {-1,1})
        for(int band : {184,209})
            Box(FVector(-1340+band*fringe,-240,6),FVector(13,251,2),cream);
    Box(FVector(-1420,-505,30),FVector(380,160,55),oak);
    Box(FVector(-1606,-505,70),FVector(15,170,135),pine);
    Box(FVector(-1420,-505,70),FVector(374,157,27),cream);
    Ball(FVector(-1550,-505,89),FVector(75,137,31),0xfff8e8);
    Box(FVector(-1364,-505,77),FVector(270,162,23),0x236875);
    for(int seam=0;seam<6;++seam)
        Box(FVector(-1465+seam*41,-505,89),FVector(8,162,3),0x86bec2);
    for(int offset : {-32,32})
    {
        Box(FVector(-1420+offset,-5,25),FVector(9,9,50),oak);
        Box(FVector(-1420+offset,57,67),FVector(9,9,135),oak);
    }
    for(int level : {90,112,130})
        Box(FVector(-1420,57,level),FVector(68,7,12),pine);
    Box(FVector(-1420,25,46),FVector(76,75,10),pine);

    // Open garage with trading terminal, produce crates and tool rack.
    Box(FVector(-1590,480,49),FVector(135,355,97),oak);
    Box(FVector(-1590,480,98),FVector(151,370,10),pine);
    Box(FVector(-1590,480,149),FVector(16,116,94),0x252f34);
    Box(FVector(-1580,480,150),FVector(6,103,75),0x165a61);
    for(int bar=0;bar<6;++bar)
        Box(FVector(-1576,443+bar*14,124+bar*4),FVector(4,8,12+bar*8),0xbfe069);
    Box(FVector(-1537,480,108),FVector(36,96,9),0x344449);
    for(int bin : {361,600})
    {
        Box(FVector(-1590,bin,121),FVector(93,73,36),0xe0a160);
        for(int j=0;j<6;++j)
            Ball(FVector(-1620+30*(j%3),bin+16*(j/3*2-1),141),FVector(28,27,26),bin==361?0xd43b26:0xe9ad37);
    }
    Box(FVector(-1310,879,180),FVector(415,27,19),oak);
    for(int handle : {-1460,-1380,-1300,-1220})
    {
        Box(FVector(handle,858,153),FVector(9,9,142),pine);
        Box(FVector(handle,858,87),FVector(43,13,35),0x45565a);
    }
}

