#include "../mod/src/particle_fov.h"
#include <cassert>
#include <limits>
#include <cstdio>
int main(){
    assert(particle_fov::restoreAuthored(4,false)); // shared by native pair, AER and AFW
    assert(!particle_fov::restoreAuthored(4,true)); // flat menus never overridden
    assert(!particle_fov::restoreAuthored(0,false));
    assert(!particle_fov::restoreAuthored(2,false)); // legacy mode unchanged
    particle_fov::AuthoredFov f;
    constexpr float native=.935f,wide=2.1991148f;
    assert(f.forSimulation(10,wide)==wide);
    f.remember(10,native,wide);
    assert(f.forSimulation(10,wide)==native);
    assert(f.forSimulation(11,wide)==wide);
    assert(f.forSimulation(10,.8f)==.8f); // native shot/zoom update wins
    f.remember(10,.8f,wide);
    assert(f.forSimulation(10,wide)==.8f);
    f.forget(11);assert(f.forSimulation(10,wide)==.8f);
    f.forget(10);assert(f.forSimulation(10,wide)==wide);
    f.remember(11,native,wide);assert(f.forSimulation(10,wide)==wide);
    f.remember(11,wide,wide);assert(f.forSimulation(11,wide)==wide);
    f.remember(11,std::numeric_limits<float>::quiet_NaN(),wide);
    assert(f.forSimulation(11,wide)==wide);
    // Captured shader's tan(FOV/2) scaling: a visibility margin must not
    // multiply an effect's dimensions and displacement by nearly four.
    assert(std::tan(wide*.5f)/std::tan(native*.5f)>3.8f);
    puts("particle FOV ownership checks passed");
}
