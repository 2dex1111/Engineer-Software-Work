#include "Load/LoadMath.h"
#include <iostream>
#include <string>
#include <limits>
#include <cstdlib>
#include <cmath>

using namespace TAS::LoadMath;

namespace
{
    int failures = 0, count = 0;
    void check(bool ok, const char* label)
    {
        ++count;
        if (!ok) ++failures;
        std::cout << (ok ? "PASS " : "FAIL ") << label << '\n';
    }
    bool near(double x, double y) { return std::abs(x-y) < 1e-9; }
}

int main()
{
    const double inf = std::numeric_limits<double>::infinity(), nan = std::numeric_limits<double>::quiet_NaN();
    double x = 7, y = 8;
    for (const auto angle : {0.0,90.0,180.0,270.0,-90.0,360.0,450.0,45.0,135.0,225.0,315.0})
    {
        const double rad = angle * std::acos(-1.0)/180.0;
        check(fromPolar(1000, angle, x, y) && near(x, 1000*std::cos(rad)) &&
              near(y, 1000*std::sin(rad)) && near(std::hypot(x,y),1000),
              ("polar " + std::to_string(angle)).c_str());
    }
    check(fromPolar(1000, -90, x, y) && x == 0 && y == -1000, "downward is negative Fy");
    check(validComponents(-1000, 2000), "signed components accepted");
    check(!validComponents(0, 0), "zero load rejected");
    check(!validComponents(nan, 1), "NaN rejected");
    check(!validComponents(1, inf), "infinity rejected");
    check(!validComponents(std::numeric_limits<double>::max(), std::numeric_limits<double>::max()), "overflowing resultant rejected");
    x=7; y=8;
    check(!fromPolar(-1, 0, x, y) && x == 7 && y == 8, "negative magnitude rejected atomically");
    check(!fromPolar(0, 0, x, y), "zero magnitude rejected");
    check(!fromPolar(1, inf, x, y), "nonfinite angle rejected");
    check(!fromPolar(nan, 30, x, y), "nonfinite magnitude rejected");
    check(!restrainsRigidBody({}), "empty supports");
    check(!restrainsRigidBody({{0,0,false,false},{4,0,false,false},{2,3,false,false}}), "no supports");
    check(!restrainsRigidBody({{0,0,true,true},{4,0,false,false},{2,3,false,false}}), "single pin leaves rotation");
    check(!restrainsRigidBody({{0,0,true,true},{4,0,true,false},{2,3,false,false}}), "same height X restraints cannot stop rotation");
    check(restrainsRigidBody({{0,0,true,true},{4,0,false,true},{2,3,false,false}}), "pin and Y roller");
    check(restrainsRigidBody({{0,0,true,true},{0,4,true,false}}), "pin and X roller");
    check(!restrainsRigidBody({{0,0,false,true},{4,0,false,true}}), "X translation unconstrained");
    check(restrainsRigidBody({{0,0,true,true}}), "one fully restrained node");
    check(!restrainsRigidBody({{0,0,true,false}}), "one partially restrained node");
    check(!restrainsRigidBody({{0,0,true,true},{0,0,true,true}}), "coincident support lever arms");
    check(!restrainsRigidBody({{0,0,true,true},{nan,0,false,true}}), "bad coordinates");
    std::cout << count << " checks, " << failures << " failures\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
