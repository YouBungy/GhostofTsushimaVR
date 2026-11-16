#include "../mod/src/bow.h"
#include <cassert>
#include <cstdio>
int main(){bow::In i{};bow::Cfg c;c.grabM=.32f;i.head[1]=1.7f;i.headQ[3]=1;
 i.hand[0][0]=-.17f;i.hand[0][1]=1.62f;i.hand[0][2]=.1f;assert(bow::bowReach(i,c));
 i.hand[0][1]=1.5f;i.hand[0][2]=-.1f;assert(!bow::bowReach(i,c)); // chest was inside old sphere
 i.hand[0][2]=.1f;i.hand[0][1]=1.3f;assert(!bow::bowReach(i,c));
 i.hand[0][1]=1.62f;i.hand[0][0]=.05f;assert(!bow::bowReach(i,c));
 i.headQ[1]=.70710678f;i.headQ[3]=.70710678f;bow::shoulder(i,c,0,i.hand[0]);assert(bow::bowReach(i,c));
 puts("PASS bow: shoulder accepted, chest/low/cross-body rejected, rotated reach accepted");}
