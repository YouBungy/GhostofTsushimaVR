#pragma once
#include "controller_prompts.h"
namespace native_prompt {
using vrprompt::Control;
using vrprompt::Family;
using vrprompt::Key;
enum class Button { A,B,X,Y,LB,LT,RB,RT,Menu,View,LeftStick,LeftClick,RightStick,RightClick,Up,Down,Left,Right,Unknown };
constexpr unsigned buttonCount=unsigned(Button::Unknown);
struct Binding { int hand; Control control; };
struct Route {
    Binding slots[buttonCount];
    bool third, splitPad;
};
inline Route ordinary() {
    return {{{1,Control::Primary},{1,Control::Secondary},{0,Control::Primary},{0,Control::Secondary},
        {0,Control::Grip},{0,Control::Trigger},{1,Control::Grip},{1,Control::Trigger},
        {0,Control::Menu},{-1,Control::Menu},{0,Control::Stick},{0,Control::StickClick},
        {1,Control::Stick},{1,Control::StickClick},{-1,Control::PadUp},{-1,Control::Primary},
        {-1,Control::PadLeft},{-1,Control::PadRight}},false,false};
}
inline Button button(uint16_t cp) {
    if(cp>=0xf236 && cp<=0xf239)return Button(cp-0xf236);
    if(cp>=0xf26e && cp<=0xf271)return Button(cp-0xf26e);
    switch(cp){
    case 0xf080:return Button::B;case 0xf081:return Button::X;case 0xf082:return Button::Y;case 0xf083:return Button::A;
    case 0xf084:case 0xf0e0:case 0xf23a:case 0xf263:case 0xf272:return Button::LB;
    case 0xf085:case 0xf0e1:case 0xf23b:case 0xf264:case 0xf273:return Button::LT;
    case 0xf086:case 0xf0e2:case 0xf23c:case 0xf265:case 0xf274:return Button::RB;
    case 0xf087:case 0xf0e3:case 0xf23d:case 0xf266:case 0xf275:return Button::RT;
    case 0xf088:case 0xf089:case 0xf0e6:case 0xf23e:case 0xf267:case 0xf276:return Button::Menu;
    case 0xf23f:case 0xf268:case 0xf277:return Button::View;
    case 0xf08a:case 0xf240:return Button::LeftStick;
    case 0xf08b:case 0xf0e4:case 0xf241:return Button::LeftClick;
    case 0xf08c:case 0xf242:return Button::RightStick;
    case 0xf08d:case 0xf0e5:case 0xf243:return Button::RightClick;
    case 0xf092:case 0xf246:case 0xf26b:return Button::Up;
    case 0xf094:case 0xf248:case 0xf26d:return Button::Down;
    case 0xf093:case 0xf247:case 0xf26c:return Button::Left;
    case 0xf091:case 0xf245:case 0xf26a:return Button::Right;
    default:return Button::Unknown;
    }
}
inline uint16_t icon(Key key,bool outlined,int hand) {
    if(key>=Key::A && key<=Key::Y)return uint16_t((outlined?0xf26e:0xf236)+unsigned(key)-unsigned(Key::A));
    switch(key){
    case Key::Cross:return 0xf083;case Key::Circle:return 0xf080;case Key::Square:return 0xf081;case Key::Triangle:return 0xf082;
    case Key::L1:return 0xf084;case Key::L2:return 0xf085;case Key::R1:return 0xf086;case Key::R2:return 0xf087;
    case Key::L3:return 0xf08b;case Key::R3:return 0xf08d;case Key::Options:return 0xf089;
    case Key::View:return 0xf23f;case Key::Stick:return hand?0xf242:0xf240;case Key::StickClick:return hand?0xf243:0xf241;
    case Key::PadUp:return 0xf246;case Key::PadDown:return 0xf248;case Key::PadLeft:return 0xf247;case Key::PadRight:return 0xf245;
    default:return 0;
    }
}
struct Legend {
    // Native button atlas glyph and/or a short physical label in the game's own text font.
    uint16_t symbol=0;
    const char *text=nullptr;
    int side=-1;
    bool keep=true;
};
inline Legend legend(uint16_t source,const Route &route,const vrprompt::Map &map,const vrprompt::Localized &names) {
    const auto cue=button(source);
    if(cue==Button::Unknown)return {};
    const auto binding=route.slots[unsigned(cue)];
    if(binding.hand<0 || binding.hand>1)return {};
    const auto &hand=map.hand[binding.hand];
    if(hand.family==Family::Unknown && hand.key[unsigned(binding.control)]==Key::None)return {};
    const auto key=hand.key[unsigned(binding.control)];
    Legend out{};
    const bool outlined=source>=0xf26e && source<=0xf271;
    out.symbol=icon(key,outlined,binding.hand);
    if(key==Key::Trigger || key==Key::Grip) {
        // Both shoulder rows in every authored style have left/right two slots apart.
        // A squeeze bound to another game action still gets the grip-side pictogram.
        const bool grip=key==Key::Grip;
        const auto left=grip?Button::LB:Button::LT, right=grip?Button::RB:Button::RT;
        if(cue==left || cue==right)
            out.symbol=uint16_t(source+(binding.hand-(cue==right?1:0))*2);
        else
            out.symbol=uint16_t((grip?0xf23a:0xf23b)+binding.hand*2);
    }
    if(key==Key::Menu && !vrprompt::handLabel(hand.family,key))out.symbol=0xf23e;
    if(key==Key::None){out.text="Unbound";}
    else if(!out.symbol) {
        out.text=key==Key::Other?names.other[binding.hand][unsigned(binding.control)]:vrprompt::keyName(key);
        if(!out.text || !out.text[0])return {};
    }
    if(vrprompt::handLabel(hand.family,key) && (key==Key::A || key==Key::B || !out.symbol))
        out.side=binding.hand;
    out.keep=out.symbol==source && !out.text && out.side<0;
    return out;
}
}

