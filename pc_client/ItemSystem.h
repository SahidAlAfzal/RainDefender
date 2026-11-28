#pragma once
#include "Player.h"
#include <vector>
struct ItemSystem {
    struct Item { double x,life,lock; int kind; int ground=Arena::ground; }; // -1 is wheat, otherwise Potion
    std::vector<Item> items{{365,7,0,-1},{612,7,0,-1},{885,7,0,-1}};
    bool supplyOnly=false;
    double wheatTimer=2,potionTimer=4;
    int nextPotion=0, lastPickup=-2;
    void tick(double dt,Player &player,int maxBank);
    void spill(Player &player);
    void draw(QPainter &p,const Assets &assets,int season) const;
};
