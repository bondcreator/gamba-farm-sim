#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <sstream>
#include <cstdlib>
#include <cstdint>

// Portable simulation. Every renderable position is derived from cell coordinates.
struct FarmCrop {
    std::string name;
    int cost=0,price=0,seconds=0,seeds=0,stock=0;
    bool fruit=false;
    unsigned color=0;
};
struct FarmCell {
    int stage=0,crop=-1,rare=0;
    double elapsed=0;
};
struct FarmSim {
    long long cash=0,peak=0;
    int size=5,selected=0,day=1,weather=0,goldVeg=0,goldFruit=0,eggs=0;
    bool married=false,baby=false,woman=false,enemy=false,golden=false;
    bool starved=false,nuke=false;
    double hunger[2]={100,100}, health[2]={100,100}, clock=0,scale=1;
    double emptySeconds[2]={0,0};
    int damageBeat() const;
    int odds[4]={10000,50000,100000,1000000};
    std::array<FarmCrop,40> crops{};
    std::array<FarmCell,900> plots{};
    std::string message;
    FarmCell& cell(int x,int y) { return plots[y*30+x]; }
    const FarmCell& cell(int x,int y) const { return plots[y*30+x]; }
    bool load(const std::string& table,const std::string& rules,unsigned seed);
    void reset();
    void tick(double dt);
    void morning();
    void night();
    void spawnEnemy();
    void resize(int n);
    void expand();
    int landCost() const {return size<30 ? costs[(size-1)/5] : 0;}
    int nextSeed() const;
    void use(int x,int y);
    void buy(int i,int count);
    void eat(int i,int person);
    void sell(int i);
    void sellAll();
    void sellRare(int i);
    void marry() { married=true; woman=false; }
    void resetFamily();
    bool rich() const {return peak>=marriage || cash>=marriage;}
    bool babyDue() const {return married && !baby && (peak>=family || cash>=family);}
    bool won() const {return !nuke && cash>=goal;}
private:
    std::mt19937 random;
    int defaults[4]{},costs[5]{},starter=15;
    int marriage=100000,family=500000,goal=1000000,vegBonus=100000,fruitBonus=500000;
    double visitorAt=0,weatherIn=0,hungerSeconds=720,starvationSeconds=10,meal=35;
    int draw(int n){return std::uniform_int_distribution<int>(1,n)(random);}
    bool hits(int index){return odds[index]>0 && draw(odds[index])==1;}
    void credit(long long amount){cash+=amount; peak=(std::max)(cash,peak);}
    void relief();
};

#include "FarmSim.inl"
