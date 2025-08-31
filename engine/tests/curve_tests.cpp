#include "curve.hpp"
#include <cassert>
#include <vector>

using namespace dronity;

int main() {
    Curve c;
    c.setKeys({0.0, 1.0, 2.0}, {0.0, 10.0, 20.0});

    assert(c.evaluate(-1.0) == 0.0);
    assert(c.evaluate(0.0) == 0.0);
    assert(c.evaluate(0.5) > 4.9 && c.evaluate(0.5) < 5.1);
    assert(c.evaluate(1.0) == 10.0);
    assert(c.evaluate(1.5) > 14.9 && c.evaluate(1.5) < 15.1);
    assert(c.evaluate(2.0) == 20.0);
    assert(c.evaluate(3.0) == 20.0);

    return 0;
}
