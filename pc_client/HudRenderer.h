#pragma once
#include "RainSystem.h"
#include "Campaign.h"
struct HudRenderer {
    void drawLowHealth(QPainter &p,double time) const;
    void draw(QPainter &p,const Assets &assets,const Player &player,const RainSystem &rain,const Campaign &run) const;
};
