#pragma once
#include <cmath>
#include <array>
namespace Pass {
constexpr int width=2400, fire=300, exit=2280;
constexpr double duration=95;
constexpr int tentX=222, tentSize=144;
struct RoofPoint {int x,y;};
// Trace the two slopes of the 64px tent sprite in its source coordinates.
constexpr std::array<RoofPoint,7> roof{{{2,27},{12,21},{20,13},{31,0},{43,14},{55,25},{61,28}}};
inline double groundY(double x) {
    struct Knot {int x,y;};
    constexpr Knot points[]={{0,613},{125,606},{400,606},{740,548},{965,562},
                             {1230,634},{1500,574},{1740,537},{1880,555},{2250,474}};
    for (unsigned i=1;i<sizeof(points)/sizeof(points[0]);++i) {
        if (x<=points[i].x) {
            auto a=points[i-1],b=points[i];
            double t=std::fmax(0.,(x-a.x)/(b.x-a.x));
            return a.y+(b.y-a.y)*t*t*(3-2*t);
        }
    }
    return 474;
}
}
