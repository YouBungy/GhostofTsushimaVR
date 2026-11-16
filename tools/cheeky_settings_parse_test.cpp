#include "settings_io.hpp"
#include <cstdio>
#include <cmath>
using namespace cheeky::foveated_dlss;
int main() {
    Settings s; int errors=0;
    for(const char *v : {"1", "0.75", "1e-1", "-0.5", "1.25e+1"})
        if(!set_named_setting(s,"PeripheralDlaaScale",v)) {printf("Rejected valid %s\n",v);++errors;}
    for(const char *v : {"", "+1", " 1", "1 ", "1junk", "nan", "inf", "1e999", "0x1p0"}) {
        const auto before=s.peripheral_dlaa_scale;
        if(set_named_setting(s,"PeripheralDlaaScale",v) || s.peripheral_dlaa_scale!=before) {printf("Accepted invalid %s\n",v);++errors;}
    }
    printf("Cheeky numeric settings parser: %d errors\n",errors);
    return errors?1:0;
}
