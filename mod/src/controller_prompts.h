#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace vrprompt {
enum class Family : uint8_t { Unknown, Touch, Sense, Index, Frame, Vive, Wmr, Reverb, Pico, Simple, Pimax };
enum class Control : uint8_t { Primary, Secondary, Trigger, Grip, Stick, StickClick, Menu, PadUp, PadLeft, PadRight, PadX, PadY, PadMenu, Shoulder, Count };
enum class Key : uint8_t { None, A, B, X, Y, Cross, Circle, Square, Triangle, Trigger, Grip, Stick,
    StickClick, Menu, Create, Options, View, Pad, PadClick, PadCenter, PadForce, PadUp, PadDown,
    PadLeft, PadRight, Bumper, L1, R1, L2, R2, L3, R3, Select, Other };
constexpr int controlCount=static_cast<int>(Control::Count);
struct Hand {
    Family family;
    Key key[controlCount];
};
// Only this small table crosses from the XR process to the game's native font renderer.
// Runtime-localized display strings stay with the tutorial that draws them.
struct Map { Hand hand[2]; };
static_assert(sizeof(Map)==30,"compact per-hand prompt table");
struct Localized { char other[2][controlCount][64]; };

inline bool containsAscii(const char *s,const char *word) {
    if(!s || !word || !*word)return false;
    for(;*s;++s){
        const char *a=s,*b=word;
        while(*a && *b){
            char c=*a;if(c>='A'&&c<='Z')c=char(c-'A'+'a');
            if(c!=*b)break;
            ++a;++b;
        }
        if(!*b)return true;
    }
    return false;
}
inline bool isSense(const char *s) {
    return containsAscii(s,"playstation_vr2") || containsAscii(s,"psvr2") ||
        containsAscii(s,"ps vr2") || containsAscii(s,"playstation vr2") ||
        containsAscii(s,"playstation vr 2") || containsAscii(s,"ps vr 2");
}
inline Family identify(const char *profile,const char *device,const char *system) {
    if(!profile || !*profile)return Family::Unknown;
    if(isSense(device) || isSense(profile))return Family::Sense;
    if(containsAscii(device,"pimax") && (containsAscii(device,"controller") || containsAscii(device,"crystal")))return Family::Pimax;
    if(containsAscii(profile,"index_controller"))return Family::Index;
    if(containsAscii(profile,"frame_controller"))return Family::Frame;
    if(containsAscii(profile,"vive_controller"))return Family::Vive;
    // Cosmos and Focus 3 print X/Y on the left and A/B on the right.
    if(containsAscii(profile,"vive_cosmos_controller")||containsAscii(profile,"vive_focus3_controller"))return Family::Touch;
    if(containsAscii(profile,"/hp/"))return Family::Reverb;
    if(containsAscii(profile,"motion_controller"))return Family::Wmr;
    if(containsAscii(profile,"/pico") || containsAscii(profile,"/bytedance/"))return Family::Pico;
    if(containsAscii(profile,"/simple_controller"))return Family::Simple;
    if(containsAscii(profile,"touch")){
        // Some runtimes expose a Touch alias for both hands in a mixed pair.
        // The localized controller identification belongs to this hand alone.
        if(containsAscii(device,"index controller")||containsAscii(device,"knuckles"))return Family::Index;
        if(containsAscii(device,"pico"))return Family::Pico;
        if(containsAscii(device,"quest")||containsAscii(device,"rift")||containsAscii(device,"touch plus")||
           containsAscii(device,"touch pro")||containsAscii(device,"cosmos")||containsAscii(device,"focus 3")||
           containsAscii(profile,"/meta/")||containsAscii(profile,"/facebook/"))return Family::Touch;
        return isSense(system)?Family::Sense:Family::Touch;
    }
    return Family::Unknown;
}
inline Key physicalKey(Family f,int h,const char *path) {
    if(!path)return Key::None;
    const char *p=std::strstr(path,"/input/");
    if(!p)return Key::Other;
    p+=7;
    const auto match=[&](const char *n){const auto count=std::strlen(n);return !std::strncmp(p,n,count)&&(p[count]==0||p[count]=='/');};
    if(match("a"))return f==Family::Sense ? (h?Key::Cross:Key::Square) : f==Family::Pimax&&!h?Key::X:Key::A;
    if(match("b"))return f==Family::Sense ? (h?Key::Circle:Key::Triangle) : f==Family::Pimax&&!h?Key::Y:Key::B;
    if(match("x"))return f==Family::Sense?Key::Square:f==Family::Index&&!h?Key::A:Key::X;
    if(match("y"))return f==Family::Sense?Key::Triangle:f==Family::Index&&!h?Key::B:Key::Y;
    if(match("cross"))return Key::Cross;
    if(match("circle"))return Key::Circle;
    if(match("square"))return Key::Square;
    if(match("triangle"))return Key::Triangle;
    if(match("trigger"))return f==Family::Sense?(h?Key::R2:Key::L2):Key::Trigger;
    if(match("squeeze")||match("grip"))return f==Family::Sense?(h?Key::R1:Key::L1):Key::Grip;
    if(match("thumbstick"))return std::strstr(p,"/click")?(f==Family::Sense?(h?Key::R3:Key::L3):Key::StickClick):Key::Stick;
    if(match("trackpad"))return std::strstr(p,"/force")?Key::PadForce:std::strstr(p,"/click")?Key::PadClick:Key::Pad;
    if(match("menu"))return f==Family::Sense?(h?Key::Options:Key::Create):Key::Menu;
    if(match("view"))return Key::View;
    if(match("options"))return Key::Options;
    if(match("create"))return Key::Create;
    if(match("select"))return Key::Select;
    if(match("bumper"))return Key::Bumper;
    if(match("dpad_up"))return Key::PadUp;
    if(match("dpad_down"))return Key::PadDown;
    if(match("dpad_left"))return Key::PadLeft;
    if(match("dpad_right"))return Key::PadRight;
    return Key::Other;
}
inline Key localizedShoulder(Family family,int hand,const char *name) {
    if(!name || unsigned(hand)>1)return Key::Other;
    const auto matches=[&](const char *word){
        return std::strlen(name)==std::strlen(word) && containsAscii(name,word);
    };
    if(matches(hand?"r1 grip":"l1 grip") || matches(hand?"r1 button":"l1 button"))
        return hand?Key::R1:Key::L1;
    if(matches("grip") || matches("squeeze") || matches("grip button") ||
       matches(hand?"right grip":"left grip") || matches(hand?"right squeeze":"left squeeze"))
        return physicalKey(family,hand,"/input/squeeze/value");
    if(matches(hand?"r2 trigger":"l2 trigger"))return hand?Key::R2:Key::L2;
    if(matches("trigger") || matches(hand?"right trigger":"left trigger") ||
       matches(hand?"rt":"lt"))
        return physicalKey(family,hand,"/input/trigger/value");
    return Key::Other;
}
inline const char *keyName(Key k) {
    static const char *const names[]={"","A","B","X","Y","Cross","Circle","Square","Triangle","trigger","grip",
        "stick","stick click","Menu","Create","Options","View","trackpad","trackpad click","trackpad center",
        "trackpad press","D-pad up","D-pad down","D-pad left","D-pad right","bumper","L1","R1","L2","R2","L3","R3","Select",""};
    static_assert(sizeof(names)/sizeof(*names)==size_t(Key::Other)+1,"complete control names");
    return unsigned(k)<sizeof(names)/sizeof(*names)?names[unsigned(k)]:"";
}
inline bool handLabel(Family f,Key k) {
    switch(k){
    case Key::A:case Key::B:return f==Family::Index || f==Family::Unknown;
    case Key::Grip:case Key::Trigger:case Key::Stick:case Key::StickClick:case Key::Pad:case Key::PadClick:
    case Key::PadCenter:case Key::PadForce:case Key::Bumper:case Key::Select:case Key::Other:return true;
    case Key::Menu:return f==Family::Vive||f==Family::Wmr||f==Family::Reverb||f==Family::Simple;
    default:return false;
    }
}
// Updated on the host frame thread after focus/profile changes. Drawing reads this cache only.
struct Cache {
    Map map{};
    Localized localized{};
    char labels[2][controlCount][128]{};
    void bind(int h,Control c,Key k,const char *runtimeName=nullptr) {
        if(unsigned(h)>1 || unsigned(c)>=controlCount)return;
        map.hand[h].key[unsigned(c)]=k;
        const char *name=k==Key::Other && runtimeName ? runtimeName:keyName(k);
        auto &other=localized.other[h][unsigned(c)];
        if(k==Key::Other && std::strlen(name)<sizeof other)std::memcpy(other,name,std::strlen(name)+1);
        else other[0]=0;
        std::snprintf(labels[h][unsigned(c)],sizeof(labels[h][unsigned(c)]),"%s%s",
            *name&&handLabel(map.hand[h].family,k)?(h?"Right ":"Left "):"",name);
    }
};
inline Cache current{};
inline const char *label(int hand,Control c) {
    return unsigned(hand)<2 && unsigned(c)<controlCount ? current.labels[hand][unsigned(c)] : "";
}
inline Family profileFamily(int hand) {
    return unsigned(hand)<2?current.map.hand[hand].family:Family::Unknown;
}
} // namespace vrprompt

