#include "ItemSystem.h"
#include <QRandomGenerator>
#include <algorithm>
#include <cmath>
#include "ForgeTerrain.h"
#include "PassTerrain.h"
#include "SiegeTerrain.h"

void ItemSystem::spill(Player &p) {
    if (!p.carried) return;
    --p.carried;
    items.push_back({std::clamp(p.x-60*p.facing,25.,p.worldWidth-25.),7,.65,-1});
}
void ItemSystem::tick(double dt,Player &p,int maxBank) {
    lastPickup=-2;
    auto location=[&](){return double(QRandomGenerator::global()->bounded(250,p.worldWidth-210));};
    const double pace=supplyOnly?1.:1.+std::min(.4,p.banked*.01);
    wheatTimer-=dt*pace;potionTimer-=dt*pace;
    if (!supplyOnly && wheatTimer<=0) { items.push_back({location(),7,0,-1}); wheatTimer+=1.65; }
    if (potionTimer<=0) {
        double x=location();
        if (p.forgeTerrain) {
            constexpr int spots[]={794,980,1258,1680,1800};
            x=spots[QRandomGenerator::global()->bounded(5)];
        }
        items.push_back({x,13,0,nextPotion,p.siegeTerrain?qRound(Siege::groundY(x)):p.passTerrain?qRound(Pass::groundY(x)):p.forgeTerrain?Forge::surface(x):Arena::ground});
        nextPotion=(nextPotion+1)%4; potionTimer+=9;
    }
    for (auto it=items.begin();it!=items.end();) {
        it->life-=dt; it->lock-=dt;
        if (it->life>0 && it->lock<=0 && std::abs(p.x-it->x)<33 && p.hitbox().bottom()>=it->ground-38 && p.hitbox().top()<it->ground && (!p.forgeTerrain || p.feetY<=it->ground+24)) {
            if (it->kind>=0) { lastPickup=it->kind; p.drink(Potion(it->kind)); it->life=0; }
            else if (p.carried<3) { lastPickup=-1; ++p.carried; it->life=0; }
        }
        if (it->life<=0) it=items.erase(it); else ++it;
    }
    if (!supplyOnly && p.x>=Arena::dock-55) { p.banked=std::min(maxBank,p.banked+p.carried); p.carried=0; }
}
void ItemSystem::draw(QPainter &p,const Assets &a,int season) const {
    for (const auto &i:items) {
        if (i.life<1.5 && int(i.life*9)%2) continue;
        if (i.kind<0) p.drawImage(QRect(qRound(i.x)-18,i.ground-36,36,36),a.cargo[season]);
        else {
            QRect rect(qRound(i.x)-12,i.ground-37,24,32);
            p.setPen(QColor("#fff2ae")); p.setBrush(QColor(32,26,37,180));
            p.drawEllipse(rect.adjusted(-5,-3,5,3)); p.drawImage(rect,a.potions[i.kind]);
        }
    }
}
