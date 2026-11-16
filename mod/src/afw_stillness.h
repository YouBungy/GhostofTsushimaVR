#pragma once
#include "afwmotion.h"
// AFW guide 9.6: compare both grips with the newest sample >=50 ms old.
namespace afw_stillness {
template<class Pose> struct History {
 struct Sample {int64_t time=0;Pose grip[2]{};};Sample ring[32]{};unsigned next=0,count=0,epoch=0;int64_t last=0;bool still=false;
 void reset(){next=count=0;last=0;still=false;}
 bool update(int64_t time,const Pose* grips,unsigned valid,unsigned currentEpoch){
  if(epoch!=currentEpoch){reset();epoch=currentEpoch;}
  if(valid!=3 || time<=0){reset();return false;}
  if(last && (time<last || time-last>250000000))reset();
  if(time==last)return still;
  const Sample* old=nullptr;
  for(unsigned i=0;i<count;i++){const auto& s=ring[(next+31-i)%32];if(time-s.time>=50000000){old=&s;break;}}
  still=old!=nullptr;
  if(old){const double dt=(time-old->time)*1e-9;for(int h=0;h<2;h++){
   double d2=0;for(int j=0;j<3;j++){double d=grips[h].p[j]-old->grip[h].p[j];d2+=d*d;}
   if(!std::isfinite(d2)||sqrt(d2)>=.06*dt||afwm::qAngDeg(grips[h].q,old->grip[h].q)>=12*dt)still=false;
  }}
  auto& s=ring[next];s.time=time;s.grip[0]=grips[0];s.grip[1]=grips[1];next=(next+1)%32;if(count<32)count++;last=time;return still;
 }
};
}
