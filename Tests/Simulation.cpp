#include "../Source/LastAcre/FarmSim.h"
#include <fstream>
#include <cassert>
#include <iostream>

static std::string read(const char* path){
    std::ifstream in(path);
    assert(in.good());
    std::ostringstream stream;
    stream<<in.rdbuf();
    return stream.str();
}

static void validateSeedSwitching(FarmSim& s){
    s.reset();
    s.crops[0].seeds=2;
    s.crops[35].seeds=2;
    s.crops[37].seeds=1;
    const int expected[]={0,0,35,35,37};
    for(int y=0;y<5;++y){
        assert(s.selected==expected[y]);
        s.use(0,y);
        s.use(0,y);
        assert(s.cell(0,y).crop==expected[y] && s.cell(0,y).stage==3);
    }
    assert(s.nextSeed()==-1);
    s.use(2,0);
    s.use(2,0);
    assert(s.cell(2,0).stage==1 && s.cash==0);
    // An empty selection at the end of the list wraps on the same planting action.
    s.selected=39;
    s.crops[1].seeds=1;
    assert(s.nextSeed()==1);
    s.use(2,0);
    assert(s.cell(2,0).crop==1 && s.nextSeed()==-1);
    s.reset();
}

static void validateHunger(FarmSim& s){
    for(double speed : {1.,60.}){
        s.reset();
        s.scale=speed;
        s.health[0]=60;
        s.hunger[0]=100./960.;
        s.tick(1./speed);
        assert(s.hunger[0]==0 && std::abs(s.health[0]-60)<1e-6);
        int pulses=0;
        for(int frame=0;frame<600;++frame){
            const int beat=s.damageBeat();
            assert(!s.starved && beat==1+frame/60);
            if(beat>pulses) ++pulses;
            assert(std::abs(s.health[0]-(60-frame*.1))<1e-6);
            s.tick(1./60.);
        }
        assert(pulses==10 && s.health[0]==0 && s.starved && !s.damageBeat());
    }
    s.reset();
    s.marry();
    s.hunger[0]=s.hunger[1]=0;
    s.tick(5);
    assert(s.damageBeat()==6 && s.health[0]==50 && s.health[1]==50);
    s.crops[0].stock=2;
    s.eat(0,0);
    assert(s.damageBeat()==6);
    s.eat(0,1);
    s.tick(11);
    assert(!s.starved && !s.damageBeat() && s.health[0]==60 && s.health[1]==60);
    s.reset();
}

static void validate(FarmSim& s){
    s.tick(419);
    assert(s.woman && !s.enemy);
    s.odds[2]=1;
    s.tick(1);
    assert(!s.woman && s.enemy && s.golden);
    s.tick(120);
    assert(s.day==2 && !s.enemy && s.clock==0);
    s.tick(490);
    assert(s.starved);
    s.reset();
    s.marry();
    s.hunger[1]=0;
    s.tick(60);
    assert(s.starved && s.health[0]==100);
    s.reset();
    // Every seed can be the first purchase, even with no previous income.
    for(int i=0;i<40;++i){
        s.reset();
        const int initial=s.crops[i].seeds, price=s.crops[i].cost;
        s.cash=price-1;
        s.buy(i,1);
        assert(s.cash==price-1 && s.crops[i].seeds==initial);
        s.cash=price;
        s.buy(i,1);
        assert(s.cash==0 && s.selected==i && s.crops[i].seeds==initial+1);
        s.cash=price*10;
        s.buy(i,10);
        assert(s.cash==0 && s.crops[i].seeds==initial+11);
    }
    s.reset();
    s.resize(40);
    assert(s.size==30);
    s.use(29,29);
    assert(s.cell(29,29).stage==0);
    for(int i=0;i<40;i++){
        s.selected=i;
        ++s.crops[i].seeds;
        s.odds[0]=s.odds[1]=1;
        s.odds[3]=i==39?1:0;
        for(int j : {1,3}){
            s.use(28,29);
            assert(s.cell(28,29).stage==j);
        }
        const double t=s.crops[i].seconds;
        s.tick(t*.25);
        assert(s.cell(28,29).stage==4);
        s.tick(t*.25);
        assert(s.cell(28,29).stage==5);
        s.tick(t*.5);
        assert(s.cell(28,29).stage==6);
        s.use(28,29);
        s.hunger[0]=100;
    }
    assert(s.goldVeg==20 && s.goldFruit==19 && s.eggs==1);
    s.morning();
    s.sellRare(0);
    assert(s.rich() && s.cash==100000 && s.woman);
    s.marry();
    s.sellRare(1);
    assert(s.cash==600000 && s.babyDue());
    s.sellAll();
    assert(s.nuke && !s.won() && s.cash==1000000000);
    s.reset();
    assert(!s.nuke && !s.married && s.cash==0 && s.odds[3]==1000000);
    s.crops[0].seeds=0;
    s.crops[0].stock=1;
    s.hunger[0]=1;
    s.eat(0,0);
    assert(s.crops[0].seeds==1 && s.hunger[0]==36);
    s.scale=2;
    s.tick(210);
    assert(s.enemy && s.clock==420);
    s.morning();
    assert(!s.enemy && s.clock==0);
}

// Repeated batches, each row planted in sequence. No luck payouts.
// 3/4 of interaction time spent digging, planting and moving.
// 1/4 spent retracing rows during harvest. 20s for trading and other travel.
static void benchmark(FarmSim& s,double pace){
    s.reset();
    for(int& odds:s.odds) odds=0;
    double time=0;
    int batches=0, plants=0;
    auto wait=[&](double seconds){
        if(seconds<=0) return;
        time+=seconds;
        s.tick(seconds);
        if(s.clock>=420) s.morning();
        assert(!s.starved);
    };
    while(!s.won()){
        assert(time<50000);
        if(s.cash>s.landCost()*1.5 && s.size<30) s.expand();
        const int count=s.size*3;
        int index=0;
        for(int i=0;i<40;++i){
            const auto& c=s.crops[i];
            if(c.cost*count<=s.cash && c.price>s.crops[index].price) index=i;
        }
        if(batches++) s.buy(index,count);
        plants+=count;
        for(int j=0;j<count;++j){
            wait(.75*pace);
            for(int a=0;a<2;++a) s.use(2*(j/s.size),j%s.size);
        }
        wait(20);
        for(int j=0;j<count;++j){
            const int x=2*(j/s.size),y=j%s.size;
            wait(.25*pace);
            wait(s.crops[index].seconds-s.cell(x,y).elapsed+.01);
            s.use(x,y);
            assert(s.cell(x,y).stage==0);
        }
        for(int p=0;p<=int(s.married);++p){
            while(s.hunger[p]<=65){
                assert(s.crops[index].stock>0);
                s.eat(index,p);
            }
        }
        s.sellAll();
        if(s.rich()) s.marry();
        if(s.babyDue()) s.baby=true;
    }
    if(pace==4) assert(time>=85*60 && time<=105*60);
    std::cout<<pace<<" s per crop, "<<time/60<<" minutes, "<<plants<<" plantings, "<<batches<<" batches\n";
}
int main(){
    FarmSim sim;
    assert(sim.load(read("Content/Data/Crops.csv"),read("Content/Data/Rules.csv"),42));
    validateSeedSwitching(sim);
    validateHunger(sim);
    validate(sim);
    for(double pace:{3.,4.,5.}) benchmark(sim,pace);
}
