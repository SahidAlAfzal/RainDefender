#pragma once
#include "Player.h"
#include "SiegeTerrain.h"
#include <vector>

struct SiegeStage {
    struct Arrow {QPointF pos,vel;int damage;};
    struct Tower {int x,y;double next,draw=0,release=0;};
    struct Spark {QPointF pos,vel;double life;bool wood;};
    std::array<Tower,2> towers{{{2345,364,3},{2465,291,5}}};
    std::vector<Arrow> arrows;
    std::vector<Spark> sparks;
    double progress=0,clock=0,warning=-1,nextStrike=9,bolt=0,target=0,gate=0,shake=0;
    std::array<bool,3> available{true,true,true};
    int broken=0,delivered=0;
    double breakBanner=0,leafDrift=0;
    bool cranking=false,interrupted=false;
    bool shieldRaised(const Player &p) const {return p.durability>0 && (p.shieldUp || cranking);}
    void tick(double dt,Player &p,bool use,bool pressed);
    void drawWorld(QPainter &p,const Assets &a,double camera) const;
    void drawAction(QPainter &p,const Player &player,const Assets &assets) const;
private:
    void effect(QPointF point,bool wood=false);
    void damageShield(Player &p,int cost);
    void tickArchers(double dt,Player &p);
    void tickLightning(double dt,Player &p);
};
