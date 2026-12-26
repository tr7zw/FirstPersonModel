#include "../src/Logic.hpp"
using namespace fpm;
static_assert(isActive({true,false,false,false,false,false}));
static_assert(!isActive({true,true,false,false,false,false}));
static_assert(!isActive({false,false,false,false,false,false}));
static_assert(bodyOffset({false,true,false,0}) == kSneak);
static_assert(bodyOffset({true,true,false,10}) == kSwimUp);
static_assert(bodyOffset({false,false,true,0}) == kVehicle);
int main() {}
