#include "../src/Settings.hpp"
#include <cassert>
using namespace fpm;
int main() {
    assert(listHas("torch, ns:glock", "minecraft:torch"));
    assert(listHas("torch, ns:glock", "ns:glock"));
    assert(!listHas("ns:glock", "other:glock"));
    assert(!listHas("torch", "soul_torch"));
    assert(!listHas("", "torch"));
    Settings a; assert(a.y == 1.62f);
    a.set("camY", "1.80"); a.set("camY", "1.80"); a.set("camZ", "9"); a.set("handItems", "a, b");
    assert(a.y == 1.80f && a.z == 1.0f);
    assert(a.save("/tmp/fpm.cfg"));
    Settings b; b.load("/tmp/fpm.cfg");
    assert(b.y == a.y && b.z == a.z && b.handItems == "a, b" && b.enabled);
}
