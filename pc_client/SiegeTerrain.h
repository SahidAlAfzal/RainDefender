#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <QLineF>
#include <QRectF>

namespace Siege {
constexpr int width=2820, moat=2120, hinge=2320, courtyard=2540, exit=2740;
constexpr int camp=165, repair=314, crank=2040, deckY=579;
constexpr std::array<int,2> sheds{980,1620};
constexpr std::array<int,3> crates{756,1280,1798};
constexpr std::array<int,3> toolSpots{78,repair,461};
inline double groundY(double x) {
    if(x<=520) return 617;
    if(x<720) return 617-(x-520)*61/200;
    if(x<=1380) return 556;
    if(x<1580) return 556+(x-1380)*23/200;
    if(x>=moat && x<hinge) return 665;
    return deckY;
}
inline bool tent(double x) {return x>=94 && x<=243;}
inline bool near(double x,int station) {return std::abs(x-station)<49;}
inline bool cover(QPointF from,QPointF to,QPointF &hit) {
    QLineF path(from,to);
    auto crosses=[&](QPointF a,QPointF b){return path.intersects(QLineF(a,b),&hit)==QLineF::BoundedIntersection;};
    if(crosses({72,502},{157,420}) || crosses({157,420},{260,502})) return true;
    for(int x:sheds) {
        double y=groundY(x)-132;
        if(crosses({x-67.,y-9},{x+67.,y+9})) return true;
    }
    return false;
}
}
