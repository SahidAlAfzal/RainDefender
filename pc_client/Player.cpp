#include "Player.h"
#include <algorithm>
#include <cmath>
#include "ForgeTerrain.h"
#include "PassTerrain.h"
#include "SiegeTerrain.h"

void Player::jump() {
    if (grounded) {vy=-530; grounded=false; airTime=0;}
}
void Player::dash(int direction) {
    if (cooldown>0) return;
    dashFacing=direction?direction:facing;
    dashTime=.36; cooldown=1.65;
}

void Player::tick(double dt,int direction) {
    for (auto timer : {&cooldown,&swift,&canopy,&grace})
        *timer=std::max(0.,*timer-dt*(timer==&cooldown?recharge:1.));
    constexpr double walkSpeed=270, dashSpeed=420;
    double speed=walkSpeed*(swift>0?1.5:(1-.06*carried)*terrainSpeed);
    if(shieldUp)speed*=.55;
    double target=direction*speed;
    if (dashTime>0 && !shieldUp) {
        velocity=dashFacing*(speed+(dashSpeed-speed)*std::min(1.,dashTime/.18));
        dashTime=std::max(0.,dashTime-dt);
    } else velocity+=std::clamp(target-velocity,-850*dt,850*dt);
    if (std::abs(velocity)>1) facing=velocity>0?1:-1;
    auto terrainY=[&](){if(siegeTerrain)return bridgeDown && x>=Siege::moat && x<=Siege::hinge?double(Siege::deckY):Siege::groundY(x);return passTerrain?Pass::groundY(x):forgeTerrain?Forge::groundY(x):double(Arena::ground);};
    bool followSlope=(forgeTerrain || passTerrain || siegeTerrain) && grounded && std::abs(feetY-terrainY())<.01;
    x=std::clamp(x+velocity*dt,22.,siegeTerrain && !bridgeDown?Siege::moat-8.:worldWidth-22.);
    double floor=terrainY();
    if (followSlope) feetY=floor;
    double support=floor;
    if (forgeTerrain && vy>=0) {
        for (auto ledge:Forge::ledges)
            if (x+8>=ledge.x && x-8<ledge.x+ledge.width && feetY<=ledge.y+.01)
                support=std::min(support,double(ledge.y));
    }
    vy+=1450*dt;
    feetY+=vy*dt;
    grounded=feetY>=support && vy>=0;
    if (grounded) {feetY=support; vy=0; airTime=0;}
    else airTime+=dt;
    animation+=dt*(std::abs(velocity)>8?std::abs(velocity)/23.:5);
    for (auto &g:ghosts) g.life-=dt;
    while (!ghosts.empty() && ghosts.front().life<=0) ghosts.pop_front();
    ghostClock-=dt;
    if ((swift>0 || dashTime>0) && std::abs(velocity)>30 && ghostClock<=0) {
        ghosts.push_back({x,.22,feetY,facing}); ghostClock=.045;
    }
}

void Player::drink(Potion kind) {
    switch(kind) {
    case Potion::Canopy: canopy=8; break;
    case Potion::Ward: ward=3; break;
    case Potion::Elixir: hp=std::min(maxHp,hp+35); break;
    case Potion::Swiftwind: swift=7; break;
    }
}

void Player::draw(QPainter &p,const Assets &a,int season) const {
    int row=!grounded?a.jump:std::abs(velocity)>8?a.run:a.idle;
    const auto &frames=a.sheets.constFind("p1").value()[row];
    int index=int(animation)%frames.size();
    if (!grounded) index=std::min(int(airTime*9),int(frames.size()-1));
    auto sprite=[&](double pos,double y,int side,double opacity) {
        p.save(); p.setOpacity(opacity); p.translate(qRound(pos),qRound(y));
        // The source character faces left.
        p.scale(-side*2,2); p.drawImage(-40,-a.feet[row][index],frames[index]); p.restore();
    };
    for (const auto &g:ghosts) sprite(g.x,g.y,g.facing,g.life*1.6);
    if (carried) {
        p.save(); p.translate(qRound(x)-12*facing,feetY-39);
        p.rotate(-22*facing);
        p.drawImage(QRect(-12,-15,25,27),siegeTerrain?a.wrench:passTerrain?a.firewood:season==0?a.bundle:a.cargo[season]); p.restore();
    }
    sprite(x,feetY,facing,grace>0 && int(grace*18)%2?.55:1.);
    p.setBrush(Qt::NoBrush);
    if (canopy>0) {
        p.setPen(QPen(QColor("#ffe592"),4));
        p.drawArc(QRectF(x-60,feetY-131,120,54),0,180*16);
    }
    if (ward>0) {
        p.setPen(QPen(QColor(112,250,255,180+int(60*std::sin(animation))),3));
        p.drawEllipse(QPointF(x,feetY-45),54,61);
    }
}
