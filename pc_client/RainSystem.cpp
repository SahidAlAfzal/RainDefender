#include "RainSystem.h"
#include <QRandomGenerator>
#include <cmath>
#include <array>
#include "ForgeTerrain.h"
#include "PassTerrain.h"
#include "SiegeTerrain.h"
#include <algorithm>

namespace {
double randomIn(double a,double b) {return a+(b-a)*QRandomGenerator::global()->generateDouble();}
constexpr double radians=.0174532925199433;
double gust(double t) {return .78*std::sin(t*.64)+.22*std::sin(t*1.43);}
void streak(QPainter &p,const QPoint &tip,double vx,double vy,int length,int width,QColor color) {
    double scale=(length-1)/std::hypot(vx,vy);
    p.setPen(QPen(color,width,Qt::SolidLine,Qt::FlatCap));
    p.drawLine(tip,tip-QPoint(qRound(vx*scale),qRound(vy*scale)));
}
}
void RainSystem::configure(int chapter,int level,double multiplier,int width) {
    if (season!=chapter) {
        *this=RainSystem{};
        season=chapter;
    }
    worldWidth=width; intensity=level; density=multiplier;
    int pattern=chapter==0 ? std::array<int,3>{0,2,3}[level] : chapter==1 ? 1 : (level==0?0:2);
    phase=pattern;
}
QPointF RainSystem::cloudCenter(int k) const {
    const double spacing=double(worldWidth)/cloudCount();
    return {spacing*(k+.5)+104*std::sin(seasonTime*.18+k*1.7), 100.+(k*37)%82};
}
double RainSystem::spawnX(double cameraLeft,double angle) {
    if (nextLane==0)
        std::shuffle(lanes.begin(),lanes.end(),*QRandomGenerator::global());
    // Allow for camera travel during descent and for the wind carrying drops into view.
    constexpr double cameraLead=320;
    double drift=(Arena::ground+12)*std::tan(angle*radians);
    double left=std::max(0.,cameraLeft-cameraLead)-std::max(0.,drift);
    double right=std::min(double(worldWidth),cameraLeft+Arena::width+cameraLead)-std::min(0.,drift);
    double fraction=(lanes[nextLane]+randomIn(.08,.92))/lanes.size();
    nextLane=(nextLane+1)%lanes.size();
    return left+(right-left)*fraction;
}
double RainSystem::windAt(double time) const {
    int cycle=int(time/16.5);
    double t=std::fmod(time,16.5);
    double shift=std::clamp((t-6.)/2.4,0.,1.);
    shift=shift*shift*(3-2*shift);
    return (cycle%2?-1:1)*(1.-2*shift);
}
double RainSystem::stormStrength() const {
    double t=beatTime();
    if(t<4.5)return .08;
    double ramp=std::clamp((t-4.5)/5.5,0.,1.);
    if(t>14.5)ramp=std::clamp((16.5-t)/2,0.,1.);
    return .08+.92*ramp*ramp*(3-2*ramp);
}
void RainSystem::spawn(double cameraLeft) {
    double strength=stormStrength();
    double roll=randomIn(0,1);
    double heavy=(.09+.09*intensity)*strength+(season==0 && phase==2?.12:0);
    double gale=(season==1?.58:.44)*strength+.05;
    RainType type=roll<heavy?RainType::Heavy:roll<heavy+gale?RainType::Gale:RainType::Drizzle;
    double angle=windAt(seasonTime)*(type==RainType::Gale?35+7*strength:type==RainType::Heavy?10:5+4*strength)+randomIn(-2,2);
    double speed=(type==RainType::Heavy?320:type==RainType::Gale?650:490)*(.82+.32*strength)*randomIn(.91,1.09);
    int damage=type==RainType::Heavy?25:type==RainType::Gale?15:10;
    double radius=type==RainType::Heavy?1.5:1;
    if(passWeather){
        speed*=.7;damage=type==RainType::Heavy?12:type==RainType::Gale?10:8;
        radius=type==RainType::Heavy?3:1;
    }
    speed*=speedScale;damage=qRound(damage*damageScale);
    if(density>1 && damageScale==1)angle*=std::min(1.15,density);
    double x=spawnX(cameraLeft,angle);
    if(season==3 && x>=Siege::courtyard)return;
    drops.push_back({x,-12,speed*std::tan(angle*radians),speed,radius,damage,type});
}
void RainSystem::burst(double x,double y) {
    for (int i=0;i<6;++i) sparks.push_back({x,y,randomIn(-145,145),randomIn(-205,-80),.4});
}
void RainSystem::tick(double dt,Player &p,ItemSystem &items,double cameraLeft,bool passenger,bool precipitate) {
    passWeather=p.passTerrain; chillHit=0;shieldImpact=false;
    seasonTime+=dt;
    wind=windAt(seasonTime)<0?-1:1;
    blizzard=!passWeather && season==2 && std::fmod(seasonTime,14.-2*intensity)>=9.-2*intensity;
    if (season==2 && !passWeather) {
        bolt=std::max(0.,bolt-dt);
        if (warning>0) {
            warning-=dt;
            if (warning<=0) {
                bolt=.18;
                if (std::abs(p.x-strikeX)<64 && !p.sheltered() && p.grace<=0) {
                    if (p.ward) --p.ward; else p.hp=std::max(0,p.hp-30);
                    p.grace=.35;
                }
            }
        } else {
            strikeIn-=dt;
            if (strikeIn<=0) {
                strikeX=std::clamp(p.x+randomIn(-65,65),50.,1230.);
                warning=1.2; strikeIn=8.-intensity*1.5;
            }
        }
    }
    spawnTime-=dt;
    if (precipitate && spawnTime<=0) {
        spawn(cameraLeft);
        if (blizzard) {
            double slope=randomIn(.35,.68);
            for (int side : {-1,1}) drops.push_back({randomIn(-460,1740),-12,side*slope*840,840,2,12,RainType::Gale});
        }
        double calm=passWeather?.34:season==3?.36:.24;
        double peak=passWeather?.12:season==3?.13:.066;
        double cadence=calm+(peak-calm)*stormStrength();
        spawnTime+=cadence*randomIn(.83,1.17)/(density*(1+.14*intensity));
    }
    for (auto it=drops.begin();it!=drops.end();) {
        auto &d=*it;
        if (d.type==RainType::Heavy) d.vy+=350*dt*speedScale*speedScale;
        const double oldX=d.x,oldY=d.y;
        d.x+=d.vx*dt; d.y+=d.vy*dt;
        if(p.siegeTerrain){
            QPointF contact;
            if(Siege::cover({oldX,oldY},{d.x,d.y},contact)){
                splashes.push_back({qRound(contact.x()),qRound(contact.y()),.12});it=drops.erase(it);continue;
            }
            if(d.x>=Siege::courtyard){it=drops.erase(it);continue;}
        }
        if (passWeather && std::min(oldX,d.x)<Pass::tentX+Pass::tentSize/2 &&
            std::max(oldX,d.x)>Pass::tentX-Pass::tentSize/2 &&
            d.y>=Pass::groundY(Pass::tentX)-Pass::tentSize && oldY<Pass::groundY(Pass::tentX)-Pass::tentSize/2) {
            auto roofPoint=[](Pass::RoofPoint point) {
                return QPointF(Pass::tentX-Pass::tentSize/2+point.x*Pass::tentSize/64.,
                               Pass::groundY(Pass::tentX)-Pass::tentSize+point.y*Pass::tentSize/64.);
            };
            QLineF travel(oldX,oldY,d.x,d.y);
            QPointF contact;
            bool hit=false;
            for (size_t n=1;n<Pass::roof.size() && !hit;++n) {
                QLineF edge(roofPoint(Pass::roof[n-1]),roofPoint(Pass::roof[n]));
                hit=travel.intersects(edge,&contact)==QLineF::BoundedIntersection;
            }
            if(hit) {
                splashes.push_back({qRound(contact.x()),qRound(contact.y()),.12});
                it=drops.erase(it); continue;
            }
        }
        if (p.forgeTerrain) {
            // Only a segment crossing the roof from above is blocked. Wind can enter below its lip.
            if (oldY<=Forge::roofY && d.y>=Forge::roofY && d.y>oldY) {
                double contact=oldX+(d.x-oldX)*(Forge::roofY-oldY)/(d.y-oldY);
                if (contact>=Forge::roofLeft && contact<=Forge::roofRight) {
                    splashes.push_back({qRound(contact),Forge::roofY,.12});
                    it=drops.erase(it); continue;
                }
            }
            if (d.x>=Forge::rearWall && d.x<=Forge::roofRight && d.y>=Forge::roofY) {
                splashes.push_back({qRound(d.x),qRound(d.y),.12});
                it=drops.erase(it); continue;
            }
        }
        int surface=p.siegeTerrain?(d.x>=Siege::moat && d.x<Siege::hinge?(p.bridgeDown?Siege::deckY:594):qRound(Siege::groundY(d.x))):passWeather?qRound(Pass::groundY(d.x)):p.forgeTerrain?Forge::impactY(d.x):Arena::ground;
        QRectF area(d.x-d.radius,d.y-d.radius,2*d.radius,2*d.radius);
        bool stopped=false;
        if(p.shieldUp && d.type==RainType::Heavy && p.hitbox().adjusted(-7,-8,7,0).intersects(area)){
            shieldImpact=true;burst(d.x,d.y); stopped=true;
        } else if (!passenger && p.canopy>0 && std::abs(d.vx)<d.vy*std::tan(25*radians)
            && std::abs(d.x-p.x)<60 && d.y>p.feetY-132 && d.y<p.feetY-105) {
            burst(d.x,d.y); stopped=true;
        } else if (!passenger && p.hitbox().intersects(area)) {
            stopped=true;
            if (!p.sheltered() && p.grace<=0) {
                if (p.ward>0) {--p.ward; burst(d.x,d.y);}
                else {
                    p.hp=std::max(0,p.hp-d.damage);
                    if (passWeather) chillHit+=d.type==RainType::Heavy?20:d.type==RainType::Gale?17:14;
                    else if (!p.siegeTerrain && d.type==RainType::Heavy) items.spill(p);
                }
                p.grace=.35;
            }
        }
        if (!stopped && d.y>=surface && d.x>=0 && d.x<=worldWidth
            && std::abs(d.x-p.x)<128 && !p.sheltered()) ++dodged;
        if (!stopped && d.y>=surface) splashes.push_back({qRound(d.x),surface,.12});
        if (stopped || d.y>=surface) it=drops.erase(it); else ++it;
    }
    for (auto &s:splashes) s.life-=dt;
    splashes.erase(std::remove_if(splashes.begin(),splashes.end(),[](const Splash &s){return s.life<=0;}),splashes.end());
    for (auto &s:sparks) {s.life-=dt; s.x+=s.vx*dt; s.y+=s.vy*dt; s.vy+=380*dt;}
    sparks.erase(std::remove_if(sparks.begin(),sparks.end(),[](auto &s){return s.life<=0;}),sparks.end());
}
void RainSystem::draw(QPainter &p) const {
    if (warning>0 || bolt>0) {
        QRect zone(qRound(strikeX)-42,0,84,Arena::ground);
        p.fillRect(zone,bolt>0?QColor(255,250,225,200):QColor(250,40,43,45));
        p.fillRect(QRect(zone.left(),Arena::ground-8,84,8),QColor("#ff534a"));
        if (bolt>0) {
            p.setPen(QPen(Qt::white,7));
            p.drawPolyline(QPolygonF{QPointF(strikeX+20,0),QPointF(strikeX-18,290),
                           QPointF(strikeX+14,270),QPointF(strikeX,Arena::ground)});
        }
    }
    for (const auto &d:drops) {
        bool heavy=d.type==RainType::Heavy;
        bool slanted=d.type==RainType::Gale || d.type==RainType::Curtain;
        QPoint tip(qRound(d.x),qRound(d.y));
        if(passWeather) {
            streak(p,tip,d.vx,d.vy,18,2,QColor(23,45,70,155));
            const QColor outline("#101d37"), ice("#bdffff");
            int x=tip.x(), y=tip.y();
            if (heavy) {
                p.fillRect(x-2,y-3,4,7,outline); p.fillRect(x-3,y-2,6,5,outline);
                p.fillRect(x-1,y-2,2,5,ice); p.fillRect(x-2,y-1,4,3,ice);
                p.fillRect(x+1,y,1,2,QColor("#90c8df"));
            } else if (d.type==RainType::Drizzle) {
                p.fillRect(x-1,y-3,3,7,outline); p.fillRect(x-3,y-1,7,3,outline);
                p.fillRect(x,y-2,1,5,ice); p.fillRect(x-2,y,5,1,ice);
            } else {
                QPoint tail=tip-QPoint(qRound(12*d.vx/std::hypot(d.vx,d.vy)),qRound(12*d.vy/std::hypot(d.vx,d.vy)));
                p.setPen(QPen(outline,5,Qt::SolidLine,Qt::SquareCap));p.drawLine(tip,tail);
                p.setPen(ice);p.drawLine(tip,tail);
            }
            continue;
        }
        streak(p,tip,d.vx,d.vy,heavy?13:slanted?15:11,heavy?5:4,QColor("#344454"));
        streak(p,tip,d.vx,d.vy,heavy?12:slanted?14:10,heavy?3:2,
               passWeather?QColor("#def5ff"):heavy?QColor("#8db9cf"):QColor("#d4e6ef"));
        if (heavy) streak(p,tip,d.vx,d.vy,7,1,QColor("#a0bfcb"));
    }
    for (const auto &s:splashes) {
        int dx=s.life>.06?2:4, y=s.y-(s.life>.06?2:4);
        if(passWeather)p.fillRect(s.x-1,y-2,3,2,QColor("#e2f3f7"));
        p.fillRect(s.x-dx,y,2,1,QColor("#a3b5bc"));
        p.fillRect(s.x+dx,y,2,1,QColor("#a3b5bc"));
    }
    for (auto &s:sparks) p.fillRect(QRect(qRound(s.x),qRound(s.y),4,4),QColor("#ffdf86"));
}
