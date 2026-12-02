#pragma once
#include "Assets.h"
#include <QPainter>
#include <deque>

enum class Potion { Canopy, Ward, Elixir, Swiftwind };
struct Arena {
    static constexpr int width=1280, height=720, ground=622;
    static constexpr int tentLeft=26, tentWidth=192, dock=1090;
};
struct Player {
    bool siegeTerrain=false, shieldUp=false,bridgeDown=false;
    int durability=5;
    bool passTerrain=false,fireCover=false,forgeTerrain=false, grounded=true;
    double feetY=Arena::ground, vy=0, airTime=0;
    void jump();
    int worldWidth=Arena::width;
    double x=115, velocity=0, cooldown=0, dashTime=0, canopy=0, swift=0, grace=0, animation=0;
    double hazard=1;
    double recharge=1;
    int maxHp=100,hp=100, carried=0, banked=0, ward=0, facing=1, dashFacing=1;
    struct Ghost { double x, life, y; int facing; };
    std::deque<Ghost> ghosts;
    double ghostClock=0, terrainSpeed=1;
    QRectF hitbox() const { return {x-22,feetY-84,44,84}; }
    bool sheltered() const {if(passTerrain || siegeTerrain) return fireCover; return hitbox().left()>=Arena::tentLeft && hitbox().right()<=Arena::tentLeft+Arena::tentWidth;}
    void tick(double dt,int direction);
    void dash(int direction);
    void drink(Potion kind);
    void draw(QPainter &p,const Assets &a,int season) const;
};
