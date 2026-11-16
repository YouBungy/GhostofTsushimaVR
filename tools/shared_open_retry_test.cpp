#include "shared_open_retry.h"
#include <cstdio>
#include <initializer_list>
int main(){
    shared_open_retry::State retry;
    int failures=0;
    auto check=[&](bool condition){if(!condition)++failures;};
    uint64_t now=100;
    check(retry.ready(4,now));
    for(unsigned delay:{125u,250u,500u,1000u,1000u}) {
        check(retry.failed(4,now)==delay);
        check(!retry.ready(4,now+delay-1));
        check(retry.ready(4,now+delay));
        check(retry.ready(5,now)); // replacement never waits on an older image
        now+=delay;
    }
    check(retry.failed(5,now)==125);
    retry.reset();check(retry.ready(5,now));
    // Long sessions and repeated failures must not wrap a 32-bit clock/counter.
    now=uint64_t{1}<<40;
    retry.generation=5;retry.attempts=UINT32_MAX;
    check(retry.failed(5,now)==1000 && retry.attempts==UINT32_MAX);
    check(!retry.ready(5,now+999) && retry.ready(5,now+1000));
    printf("Shared-image retry: %s (%d failures)\n",failures?"FAIL":"PASS",failures);
    return failures?1:0;
}
