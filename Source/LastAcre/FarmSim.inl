#pragma once

inline bool FarmSim::load(const std::string& table,const std::string& rules,unsigned seed) {
    std::istringstream rows(table), config(rules);
    std::string line;
    std::getline(rows,line);
    int fruits=0;
    for(auto& c:crops){
        if(!std::getline(rows,line)) return false;
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream row(line);
        if(!(row>>c.name>>c.fruit>>c.cost>>c.price>>c.seconds>>std::hex>>c.color)
            || c.cost<=0 || c.price<=c.cost || c.seconds<=0) return false;
        fruits+=int(c.fruit);
    }
    if(fruits!=20) return false;
    const char* keys[]={"GoldenVegetable","GoldenFruit","GoldenNight","GoldenEgg",
        "Land10","Land15","Land20","Land25","Land30","StarterSeeds",
        "Marriage","Family","Goal","VegetableReward","FruitReward","HungerSeconds",
        "StarvationSeconds","Meal"};
    int values[18]{};
    std::getline(config,line);
    while(std::getline(config,line)){
        if(line.empty() || line=="\r") continue;
        std::istringstream row(line);
        std::string key;
        std::getline(row,key,',');
        int i=0;
        while(i<18 && key!=keys[i]) ++i;
        if(i==18 || values[i] || !(row>>values[i]) || values[i]<=0) return false;
    }
    for(int v:values) if(!v) return false;
    std::copy_n(values,4,defaults);
    std::copy_n(values+4,5,costs);
    starter=values[9];
    marriage=values[10]; family=values[11]; goal=values[12];
    vegBonus=values[13]; fruitBonus=values[14];
    hungerSeconds=values[15]; starvationSeconds=values[16]; meal=values[17];
    random.seed(seed);
    reset();
    return true;
}

inline void FarmSim::reset(){
    cash=peak=0;
    size=5; day=0; scale=1;
    selected=weather=goldVeg=goldFruit=eggs=0;
    married=baby=nuke=starved=false;
    plots.fill(FarmCell{});
    for(auto& c:crops) c.seeds=c.stock=0;
    crops[0].seeds=starter;
    for(int i=0;i<2;++i) hunger[i]=health[i]=100;
    emptySeconds[0]=emptySeconds[1]=0;
    std::copy_n(defaults,4,odds);
    message.clear();
    weatherIn=100;
    morning();
}

inline void FarmSim::resetFamily(){
    married=baby=false;
    peak=cash=(std::min)(cash,static_cast<long long>(marriage-1));
    hunger[1]=health[1]=100;
    emptySeconds[1]=0;
    woman=clock<420;
}

inline void FarmSim::morning(){
    ++day;
    clock=0;
    enemy=golden=woman=false;
    visitorAt=draw(360);
}
inline void FarmSim::spawnEnemy(){
    enemy=true;
    golden=hits(2);
}
inline void FarmSim::night(){
    woman=false;
    clock=420;
    spawnEnemy();
}

// Use the most urgent timer so simultaneous starvation never doubles the slap.
inline int FarmSim::damageBeat() const {
    double elapsed=-1;
    for(int i=0;i<=int(married);++i)
        if(hunger[i]<=0) elapsed=(std::max)(elapsed,emptySeconds[i]);
    if(elapsed<0 || starved) return 0;
    return (std::min)(10,1+int(elapsed*10/starvationSeconds+1e-8));
}

inline void FarmSim::tick(double dt){
    credit(0);
    dt*=scale;
    if(dt<=0 || starved || nuke || won()) return;
    for(int i=0;i<1+int(married);++i){
        const double fed=hunger[i]*hungerSeconds/100;
        if(hunger[i]>0) emptySeconds[i]=0;
        hunger[i]=fed>dt+1e-9 ? (fed-dt)*100/hungerSeconds : 0;
        if(hunger[i]==0){
            // Only drain for the part of this frame after the last food ran out.
            // Give a full ten seconds even at partial health or accelerated farm speed.
            const double left=starvationSeconds-emptySeconds[i];
            const double drain=(std::max)(0.,dt-fed)/scale;
            emptySeconds[i]+=drain;
            health[i]=drain>=left-1e-8 ? 0 : health[i]*(left-drain)/left;
        }
        if(health[i]<=0) starved=true;
    }
    double left=dt;
    while(left>0){
        const bool daylight=clock<420;
        const double until=(daylight?420:540)-clock;
        if(left<until){ clock+=left; break; }
        left-=until;
        if(daylight) night(); else morning();
    }
    if(clock<420 && !married && clock>=visitorAt) woman=true;
    weatherIn-=dt;
    if(weatherIn<=0){
        weather=(weather+draw(2))%3;
        weatherIn=75+draw(100);
    }
    for(int y=0;y<size;++y) for(int x=0;x<size;x+=2){
        auto& p=cell(x,y);
        if(p.stage<3 || p.stage>=6) continue;
        p.elapsed+=dt;
        const double f=p.elapsed/crops[p.crop].seconds;
        p.stage=f>=1?6:f>=.5?5:f>=.15?4:3;
    }
}

inline void FarmSim::resize(int n){
    size=std::clamp(n,5,30);
    for(int y=0;y<30;++y) for(int x=0;x<30;++x)
        if(x>=size || y>=size) cell(x,y)=FarmCell{};
    relief();
}
inline void FarmSim::expand(){
    if(size>=30){ message="Maximum plot"; return; }
    if(cash<landCost()){ message="Insufficient cash"; return; }
    cash-=landCost();
    resize(((size/5)+1)*5);
    message="Fence expanded";
}

inline int FarmSim::nextSeed() const {
    const int count=static_cast<int>(crops.size());
    for(int offset=0;offset<count;++offset){
        const int index=(selected+offset)%count;
        if(crops[index].seeds>0) return index;
    }
    return -1;
}

inline void FarmSim::use(int x,int y){
    message.clear();
    if(x<0 || y<0 || x>=size || y>=size) return;
    if(x%2) return;
    auto& p=cell(x,y);
    if(!p.stage){p.stage=1;return;}
    if(p.stage==1){
        const int seed=nextSeed();
        if(seed<0){message="Buy seeds with P";relief();return;}
        selected=seed;
        auto& c=crops[selected];
        --c.seeds;
        p.crop=selected;
        p.stage=3;
        // Egg supersedes produce. Only non-egg plantings roll for gold.
        p.rare=hits(3)?2:hits(int(c.fruit))?1:0;
        if(!c.seeds){
            const int next=nextSeed();
            if(next>=0) selected=next;
        }
        return;
    }
    if(p.stage!=6){message="Still growing";return;}
    auto& c=crops[p.crop];
    if(p.rare==2){++eggs; message="Golden Egg! Selling it has consequences.";}
    else if(p.rare==1){++(c.fruit?goldFruit:goldVeg);message=c.fruit?"Golden Fruit!":"Golden Vegetable!";}
    else {++c.stock;message="Harvested "+c.name;}
    p=FarmCell{};
}

inline void FarmSim::buy(int i,int count){
    if(i<0 || i>=40 || count<=0) return;
    auto& c=crops[i];
    count=static_cast<int>((std::min<long long>)(count,cash/c.cost));
    count=(std::min)(count,1000000000-c.seeds);
    if(count<=0){message="Cannot buy more seeds";relief();return;}
    selected=i;
    cash-=1LL*count*c.cost;
    c.seeds+=count;
    message="Bought "+std::to_string(count)+" "+c.name;
}
// One recovery seed only when there is no way to earn or plant.
inline void FarmSim::relief(){
    if(cash>=crops[0].cost || goldVeg || goldFruit) return;
    for(const auto& c:crops) if(c.seeds || c.stock) return;
    for(const auto& p:plots) if(p.crop>=0) return;
    selected=0;
    ++crops[0].seeds;
    message="Emergency potato seed received";
}

inline void FarmSim::eat(int i,int person){
    if(i<0 || i>=40 || person<0 || person>int(married)) return;
    if(!crops[i].stock){message="No harvest available";return;}
    if(hunger[person]>=100 && health[person]>=100){message="Already full";return;}
    --crops[i].stock;
    hunger[person]=(std::min)(100.,hunger[person]+meal);
    emptySeconds[person]=0;
    health[person]=(std::min)(100.,health[person]+10);
    message=person?"Fed your wife":"Ate "+crops[i].name;
    relief();
}
inline void FarmSim::sell(int i){
    if(i<0 || i>=40) return;
    auto& c=crops[i];
    const long long value=1LL*c.stock*c.price;
    credit(value);
    c.stock=0;
    message=value?"Sold for $"+std::to_string(value):"No harvest available";
}
inline void FarmSim::sellRare(int i){
    if(i==0 && goldVeg){
        --goldVeg;
        credit(vegBonus);
        if(!married && clock<420) woman=true;
        message="Golden Vegetable sold";
    }else if(i==1 && goldFruit){
        --goldFruit;
        credit(fruitBonus);
        message="Golden Fruit sold";
    }else if(i==2 && eggs){
        --eggs;
        cash=1000000000;
        nuke=true;
        credit(0);
    }else message="No rare item available";
}
inline void FarmSim::sellAll(){
    const long long before=cash;
    for(int i=0;i<40;++i) if(crops[i].stock) sell(i);
    while(goldVeg>0) sellRare(0);
    while(goldFruit>0) sellRare(1);
    if(eggs) sellRare(2);
    message="Sold for $"+std::to_string(cash-before);
}
