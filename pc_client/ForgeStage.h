#pragma once
#include "Player.h"
#include <vector>

struct ForgeStage {
    double mining=0, flare=0, flight=0, leafWind=0;
    bool flying=false;
    int struckVein=0;
    double shudder=0;
    struct Chip {double x,y,vx,vy,life; QColor color;};
    std::vector<Chip> chips;
    void interact(Player &p,int quota);
    void tick(double dt,Player &p,bool use,int quota,int wind);
    void drawWorld(QPainter &p,const Assets &a,const Player &player,double time) const;
    void drawAction(QPainter &p,const Assets &a,const Player &player,int quota) const;
private:
    void scatter(double x,double y,bool embers);
};
