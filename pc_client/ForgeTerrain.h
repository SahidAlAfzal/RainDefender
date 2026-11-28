#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace Forge {
constexpr int width=2400, waterLeft=1024, waterRight=1344, waterY=612;
constexpr int bench=395, balloon=532;
constexpr double mineTime=.7, flightTime=2;
struct Ledge {int x,y,width;};
constexpr std::array<Ledge,2> ledges{{{1090,572,68},{1224,558,72}}};
inline bool flooded(double x) {return x>=waterLeft && x<waterRight;}
inline double groundY(double x) {
    struct Knot {int x,y;};
    constexpr Knot profile[]={{560,622},{790,564},{885,570},{waterLeft,waterY},
        {1176,650},{waterRight,waterY},{1540,560},{1700,578},{1980,526}};
    if (x<=profile[0].x) return profile[0].y;
    for (unsigned i=1;i<sizeof(profile)/sizeof(profile[0]);++i) {
        auto start=profile[i-1],end=profile[i];
        if (x<=end.x) {
            double t=(x-start.x)/(end.x-start.x);
            return start.y+(end.y-start.y)*t*t*(3-2*t);
        }
    }
    return 526;
}
inline int floorY(double x) {return int(std::round(groundY(x)));}
constexpr int roofLeft=2008, roofRight=2360, roofY=374, rearWall=2338;
struct Vein {int x,bottom,w,h,art;};
constexpr std::array<Vein,3> veins{{{2098,526,76,68,0},{2208,521,96,84,3},{2299,526,62,56,2}}};
inline int nearestVein(double x) {
    int best=0;
    for (int i=1;i<int(veins.size());++i)
        if (std::abs(x-veins[i].x)<std::abs(x-veins[best].x)) best=i;
    return best;
}
inline int surface(double x) {
    for (auto shelf:ledges) if (x>=shelf.x && x<shelf.x+shelf.width) return shelf.y;
    return floorY(x);
}
inline int impactY(double x) {return flooded(x)?std::min(surface(x),waterY):surface(x);}
inline bool atQuarry(double x) {auto v=veins[nearestVein(x)]; return std::abs(x-v.x)<=v.w*.5+22;}
inline bool near(double x,int object) {return std::abs(x-object)<54;}
}
