#pragma once
#include <cmath>

namespace Harvest {
constexpr int width=2304, supply=164, boat=2120, boarding=2240;
constexpr double loadSeconds=.6;
inline bool atSupply(double x) {return std::abs(x-supply)<=68;}
inline bool atBoat(double x) {return x>=boat-50 && x<boarding;}
}
