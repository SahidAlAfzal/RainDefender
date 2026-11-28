#pragma once
#include "Player.h"
#include "PassTerrain.h"
#include <array>
#include <vector>

struct FrozenPass {
    FrozenPass();
    std::vector<int> logs;
    struct Pine {int x,height; bool cut=false;};
    std::array<Pine,5> grove{{{1820,176},{1902,222},{1984,188},{2092,208},{2180,166}}};
    double fuel=100,warmth=100,chop=0,coldDamage=0,flare=0,clearAge=0;
    int chopping=-1;
    bool stoking=false;
    struct Particle {double x,y,vx,vy,life; bool ember;};
    std::vector<Particle> particles;
    double radius() const {return fuel>0?50+.85*fuel:0;}
    bool atFire(const Player &p) const;
    bool inGlow(const Player &p) const;
    int nearbyLog(const Player &p) const;
    int nearbyTree(const Player &p) const;
    void drawAxe(QPainter &p,const Assets &a,const Player &player) const;
    void stoke(Player &p);
    void tick(double dt,Player &p,bool use,double storm,int chill);
    void drawWorld(QPainter &p,const Assets &a,const Player &player,double time) const;
    void drawHud(QPainter &p,double storm) const;
private:
    void burst(double x,double y,bool ember);
};
