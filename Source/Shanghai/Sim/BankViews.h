#pragma once
namespace shsim::views {
struct Location {double x,y,z;};
// Metres above the course datum. The top of the planted berm is
// appreciably higher here than the neighbouring infield mesh.
inline constexpr Location bank{372.,-39.,2.24};
inline constexpr Location park{74.,452.,3.29};
}
