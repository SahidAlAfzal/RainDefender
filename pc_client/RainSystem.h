#pragma once
#include "ItemSystem.h"
#include <array>
#include <cmath>
enum class RainType { Drizzle, Gale, Heavy, Curtain };
struct RainSystem {
    struct Drop { double x,y,vx,vy,radius; int damage; RainType type; };
    struct Spark { double x,y,vx,vy,life; };
    std::vector<Drop> drops;
    std::vector<Spark> sparks;
    struct Splash {int x,y; double life;};
    std::vector<Splash> splashes;
    int worldWidth=Arena::width;
    double speedScale=1,damageScale=1;
    double spawnTime=0;
    int cloudCount() const {return (worldWidth+439)/440;}
    int cloudWidth(int k) const {return 140+(k*37)%80;}
    QPointF cloudCenter(int k) const;
    int phase=0,wind=1,season=-1,intensity=0,dodged=0;
    double seasonTime=0,density=1,strikeIn=5,warning=0,bolt=0,strikeX=0;
    bool blizzard=false, passWeather=false;
    int chillHit=0;
    bool shieldImpact=false;
    double beatTime() const {return std::fmod(seasonTime,16.5);}
    const char *beatName() const {return beatTime()<4.5?"Calm Break":beatTime()<10?"Wind Shift & Build-Up":"Peak Squall";}
    double windAt(double time) const;
    double stormStrength() const;
    void configure(int chapter,int level,double multiplier,int width);
    void tick(double dt,Player &p,ItemSystem &items,double cameraLeft,bool passenger=false,bool precipitate=true);
    void draw(QPainter &p) const;
private:
    std::array<int,8> lanes{0,1,2,3,4,5,6,7};
    size_t nextLane=0;
    double spawnX(double cameraLeft,double angle);
    void spawn(double cameraLeft);
    void burst(double x,double y);
};
