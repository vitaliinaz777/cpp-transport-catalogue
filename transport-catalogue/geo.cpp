#define _USE_MATH_DEFINES
#include "geo.h"

#include <cmath>

namespace tc {
namespace geo {

double ComputeDistance(Coordinates from, Coordinates to) {
    using namespace std;
    if (from == to) {
        return 0;
    }
    static const double dr = M_PI / 180.;
    static const int kEarthRadius = 6371000;
    return acos(sin(from.lat * dr) * sin(to.lat * dr)
                + cos(from.lat * dr) * cos(to.lat * dr) * cos(std::abs(from.lng - to.lng) * dr))
        * kEarthRadius;
}

} // namespace geo
} // namespace tc