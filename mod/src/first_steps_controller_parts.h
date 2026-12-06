#pragma once
#include "gotvr_shared.h"

namespace first_steps_controller_parts {
inline int bound(int hand, vrprompt::Control control) {
    using namespace vrprompt;
    if (unsigned(hand)>1 || unsigned(control)>=controlCount) return -1;
    const bool frame=profileFamily(hand)==Family::Frame;
    switch (current.map.hand[hand].key[unsigned(control)]) {
    case Key::X: return frame&&hand ? 7 : 4;
    case Key::Y: return frame&&hand ? 8 : 5;
    case Key::A: case Key::Square: case Key::Cross: return 4;
    case Key::B: case Key::Triangle: case Key::Circle: return 5;
    case Key::Menu: case Key::Options: case Key::Create: return 6;
    case Key::Grip: case Key::L1: case Key::R1: return 3;
    case Key::Trigger: case Key::R2: case Key::L2: case Key::Select: return 2;
    case Key::Stick: case Key::StickClick: case Key::Pad: case Key::PadClick:
    case Key::PadCenter: case Key::PadForce: case Key::L3: case Key::R3: return 1;
    case Key::View: return frame ? 6 : -1;
    case Key::PadUp: case Key::PadDown: case Key::PadLeft: case Key::PadRight:
        return frame&&!hand ? 5 : -1; // Valve's left controller has one rocker mesh.
    case Key::Bumper: return frame ? 9 : -1;
    default: return -1;
    }
}
// The OpenXR action bit says what was pressed. Its effective binding identifies
// the component on this controller to light, including custom runtime remaps.
inline unsigned pressed(int hand, const GvHand &sample, uint32_t secondaryMask) {
    using vrprompt::Control;
    unsigned mask=0;
    const auto add=[&](bool down, Control c) {
        if (!down) return;
        const int part=bound(hand,c);
        if (part>=0) mask|=1u<<part;
    };
    add(sample.buttons&GV_BTN_STICK,Control::StickClick);
    add(sample.trigger>.6f,Control::Trigger);
    add(sample.squeeze>.6f,Control::Grip);
    add(sample.buttons&GV_BTN_PRIMARY,Control::Primary);
    add(sample.buttons&secondaryMask,Control::Secondary);
    add(sample.buttons&GV_BTN_MENU,Control::Menu);
    if (sample.buttons&GV_BTN_FRAME_PAD) {
        const auto extra=sample.buttons>>16;
        if (!hand) {
            add(extra&1u,Control::PadUp);
            add(extra&4u,Control::PadLeft);
            add(extra&8u,Control::PadRight);
        } else {
            add(extra&0x4000u,Control::PadX);
            add(extra&0x8000u,Control::PadY);
            add(extra&16u,Control::PadMenu);
        }
        add(extra&(hand?0x200u:0x100u),Control::Shoulder);
    }
    return mask;
}
} // namespace first_steps_controller_parts
