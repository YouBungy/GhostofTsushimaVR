#include "../mod/src/scripted_activity.h"
#include <cstdio>
using namespace scripted_activity;
int main(){State s;Observation o;char op;unsigned long long a,b,c,t,partner;unsigned frame;int n,k,stand;while(scanf(" %c",&op)==1){
 if(op=='L'){if(scanf("%llx %llx %llx %u %llu",&a,&b,&c,&frame,&t)!=5)return 2;s.launch(a,b,c,frame,t);}
 else if(op=='S'){if(scanf("%llx",&a)!=1)return 2;s.stop(a);}
 else if(op=='O'){if(scanf("%llx %llx %d",&a,&b,&n)!=3||n<0||n>8)return 2;o={};o.valid=o.alive=true;o.hero=a;o.scene=b;o.count=n;for(int i=0;i<n;i++){if(scanf("%d %llx",&k,&c)!=2)return 2;o.members[i]={k,(uintptr_t)c};}if(scanf("%llu %llx %d",&t,&partner,&stand)!=3)return 2;o.time=t;o.combatPartner=partner;o.standoff=stand!=0;printf("%d\n",(int)s.observe(o));}
 else return 2;
}return 0;}
