#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sword_whoosh_motion {
using Time=std::uint64_t;
struct Point { float x{},y{},z{}; };
inline Point operator-(Point a,Point b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline Point operator*(Point p,float k) { return {p.x*k,p.y*k,p.z*k}; }
inline float dot(Point a,Point b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
inline float length(Point p) { return std::sqrt(dot(p,p)); }
inline bool finite(Point p) { return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z); }
// gripPose stores physical forward (-Z), left (-X), up (+Y) as world-space columns.
// The render solver's blade axis points from tip toward hilt. Keep the fitted
// direction in grip space so headset turns, root motion and collision never
// contribute to the next tracked sample.
struct BladeFit {
    Point local{}, primary{};
    Time epoch{};
    bool valid{}, supported{}, changed{};
    static Point tipDirection(const float *gripPose,Point towardHilt) {
        const auto along=[&](int i){return gripPose[i]*towardHilt.x+gripPose[i+1]*towardHilt.y+gripPose[i+2]*towardHilt.z;};
        const Point p{along(4),-along(8),along(0)};
        const float n=length(p);
        return std::isfinite(n) && n>.001f ? p*(1.f/n) : Point{};
    }
    void set(Time currentEpoch,bool useSupport,const float *gripPose,Point primaryAxis,Point supportedAxis){
        const Point base=tipDirection(gripPose,primaryAxis);
        const Point actual=useSupport ? tipDirection(gripPose,supportedAxis) : base;
        if (length(base)<.9f || length(actual)<.9f) {valid=false;return;}
        // Regripping, changing a saved grip or switching rigs must never sweep a virtual tip.
        changed|=!valid || epoch!=currentEpoch || supported!=useSupport || dot(base,primary)<.99996f;
        valid=true;epoch=currentEpoch;supported=useSupport;primary=base;local=actual;
    }
};
struct Sample { Point tip,bodyTip,wrist; Time at{}; };
struct Pass { Time id{}; float speed{},travelCm{}; bool reversal{}; };

struct Tracker {
    static constexpr unsigned capacity=64;
    Sample samples[capacity]{};
    unsigned count{},next{};
    std::uint32_t origin{};
    Time serial{},motionAt{},legStart{},lastStart{},valleyAt{},turnAt{};
    float legPeak{},liveSpeed{};
    Point tangent{},turnedFrom{},turnPoint{},legDirection{},restReference{},strokeOrigin{};
    bool sounded{},reversing{},recovered{},distinct{},trackingPaused{},hasStrokeOrigin{};
    Pass last{};

    const Sample &back(unsigned n) const { return samples[(next+capacity-1-n)%capacity]; }
    void clear() { count=next=0; motionAt=legStart=valleyAt=turnAt=0; legPeak=liveSpeed=0; sounded=reversing=recovered=distinct=trackingPaused=hasStrokeOrigin=false; tangent={}; turnedFrom={}; legDirection={}; last={}; }
    Point incomingAt(const Sample &pivot) const {
        // A sideways follow-through can itself be longer than a wrist flick.
        // Measure the approach over the same span used for a well-extended
        // audio stroke, or from the beginning of a genuinely shorter cut.
        for (unsigned i=0; i<count; ++i) {
            const Sample &earlier=back(i);
            if (earlier.at>=pivot.at) continue;
            if (earlier.at<legStart) break;
            const Point approach=pivot.tip-earlier.tip;
            const float distance=length(approach);
            if (distance>=.42f) return approach*(1.f/distance);
        }
        const auto complete=pivot.tip-strokeOrigin;
        const float span=length(complete);
        return hasStrokeOrigin && span>.001f?complete*(1.f/span):legDirection;
    }
    void beginReturn(const Sample &pivot,Point approach) {
        reversing=true;
        turnedFrom=approach;
        turnPoint=pivot.tip;
        turnAt=pivot.at;
    }
    void pauseTracking(){trackingPaused=true;liveSpeed=0;last={};}
    Pass update(std::uint32_t space,Sample cur,float minSpeed,float minTravelCm) {
        if (!cur.at || !finite(cur.tip) || !finite(cur.bodyTip) || !finite(cur.wrist)) { clear(); return {}; }
        if (count) {
            const auto &prev=back(0);
            if (origin!=space) clear();
            else if (cur.at<prev.at && prev.at-cur.at<=220) return {};
            else if (cur.at<prev.at) clear();
            else if (cur.at==prev.at) return last;
            else if (trackingPaused || cur.at-prev.at>65) {
                // No distance or velocity crosses an unobserved interval. The
                // audible stroke, however, may still be following through.
                const bool continuing=sounded && cur.at-prev.at<=220;
                const Point direction=tangent;
                clear();
                if(continuing){sounded=true;tangent=legDirection=direction;}
            }
            else {
                const float dt=(cur.at-prev.at)*.001f;
                const auto move=cur.tip-prev.tip;
                const float d=length(move),velocity=d/dt;
                // A discontinuous pose must begin a new history. Its returning edge is
                // equally untrustworthy. A single sample can never start a sound.
                if (d>.09f+23.f*dt || length(cur.wrist-prev.wrist)>.055f+9.f*dt) { const bool wasMoving=sounded; clear(); sounded=wasMoving; }
                else if (d>=.009f) {
                    const auto dir=move*(1.f/d);
                    if (sounded && !reversing && dot(tangent,dir)<-.42f) {
                        beginReturn(prev,incomingAt(prev));
                    } else if (sounded && !reversing && count>=3) {
                        // Real reversals often round the end of the cut. Compare two short
                        // sections of the path. A broad, continuous arc keeps its local tangent.
                        const Sample *pivot=nullptr;
                        for (unsigned i=0;i<count;++i) {
                            const auto &candidate=back(i);
                            if (candidate.at<lastStart || cur.at-candidate.at>180) break;
                            if (!pivot) {
                                if (length(cur.tip-candidate.tip)>=.095f) pivot=&candidate;
                            } else {
                                const auto incoming=pivot->tip-candidate.tip;
                                const float span=length(incoming);
                                if (span<.125f) continue;
                                const auto outgoing=cur.tip-pivot->tip;
                                if (dot(incoming,outgoing)<-.34f*span*length(outgoing)) {
                                    beginReturn(*pivot,incomingAt(*pivot));
                                }
                                break;
                            }
                        }
                    } else if (reversing && dot(turnedFrom,dir)>.35f) {
                        reversing=false;
                    }
                    tangent=dir; motionAt=cur.at; restReference=cur.tip;
                } else if (velocity>.24f || length(cur.tip-restReference)>.02f) {
                    // Slow forward travel is still the same cut. Only retire
                    // the sound if the tip actually stays in a small area.
                    motionAt=cur.at; restReference=cur.tip;
                }
                else if (cur.at-motionAt>=240) {
                    recovered|=sounded;
                    sounded=reversing=false; tangent={}; legStart=cur.at;
                }
                if (count && sounded && !reversing) {
                    const bool slow=velocity<std::min(1.6f,legPeak*.32f);
                    if (slow && !valleyAt) valleyAt=prev.at;
                    if (valleyAt && cur.at-valleyAt>=48 && cur.at-lastStart>=100 &&
                        d>.001f && dot(legDirection,move)<-.30f*d) {
                        // A speed dip alone does not retire the outgoing sound.
                        for (unsigned i=0;i<count;++i) {
                            const Sample &pivot=back(i);
                            if (pivot.at<=valleyAt) { beginReturn(pivot,incomingAt(pivot)); break; }
                        }
                        valleyAt=0;
                    } else if (!slow && valleyAt && (cur.at-valleyAt>180 || dot(legDirection,move)>.50f*d)) valleyAt=0;
                } else valleyAt=0;
                if (count) {
                    legPeak=std::max(legPeak,velocity);
                    if (!valleyAt && d>.001f && velocity>legPeak*.60f) legDirection=move*(1.f/d);
                }
            }
        }
        if (!count) { legStart=motionAt=cur.at; restReference=cur.tip; }
        trackingPaused=false;
        origin=space; samples[next]=cur; next=(next+1)%capacity; count=std::min(count+1,capacity);
        last={};
        Point pathStart{};float path=0; unsigned movingIntervals=0; bool speedSample=false;
        for (unsigned j=1;j<count;++j) {
            const auto &a=back(j), &b=back(j-1);
            const auto ms=cur.at-a.at;
            if (ms>360) break;
            const float step=length(b.tip-a.tip);
            path+=step; movingIntervals+=step>=.009f;
            if (!speedSample && ms) {
                liveSpeed=path*1000.f/ms;
                speedSample=ms>=25;
            }
            if (a.at<(reversing?turnAt:legStart)) { if (speedSample) break; else continue; }
            if (ms<40 || movingIntervals<2) continue;
            const auto delta=cur.tip-a.tip;
            const float net=length(delta),speed=net*1000.f/ms;
            // A relaxed eight-degree wrist correction moves an 85 cm tip 12 cm.
            // Require a sustained cut in both the room and the player's yaw frame.
            const bool extended=net*100.f>=std::max(42.f,minTravelCm*1.5f);
            const bool fullCut=net*100.f>=std::max(50.f,minTravelCm*1.8f);
            // Deliberately sweeping half a metre can be slower than a short flick.
            // Old, short path segments cannot requalify the tail of a stroke.
            if (ms>245 && !fullCut) continue;
            if (net*100.f<std::max(26.f,minTravelCm) || speed<(fullCut?.60f:extended?.72f:1.f)*minSpeed ||
                length(cur.bodyTip-a.bodyTip)<(extended?.12f:.16f) || path>1.38f*net || net*100.f<=last.travelCm) continue;
            if (reversing) {
                // Both the whole excursion from the corner and this fast
                // section must be coming back along the incoming cut.
                const Point fromTurn=cur.tip-turnPoint;
                const float retreat=-dot(fromTurn,turnedFrom);
                if (retreat<.18f || retreat<.62f*length(fromTurn) ||
                    -dot(delta,turnedFrom)<.62f*net) continue;
            }
            if (dot(cur.tip-back(1).tip,delta)<-.002f*net) continue;
            last.speed=speed; last.travelCm=net*100.f;pathStart=a.tip;
        }
        if (!last.travelCm) return last;
        if (!sounded || reversing) {
            if (lastStart && cur.at>=lastStart && cur.at-lastStart<95) return {};
            ++serial; lastStart=cur.at; distinct=reversing||recovered;recovered=false;
            if(reversing)legStart=turnAt;
            strokeOrigin=pathStart;hasStrokeOrigin=true;
            sounded=true; reversing=false; valleyAt=0;legPeak=last.speed;
        }
        last.id=serial;last.reversal=distinct;
        return last;
    }
};
}
