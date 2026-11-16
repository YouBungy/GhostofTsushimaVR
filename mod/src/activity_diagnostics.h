#pragma once
namespace activity_diagnostics {
inline const char* label(unsigned key) {
    switch(key) {
    case 1:return "cutscene:owner-mark";
    case 2:return "clash:owner-mark";
    case 3:return "bamboo:owner-mark";
    case 4:return "haiku:owner-mark";
    case 5:return "hot_spring:owner-mark";
    case 6:return "climb:owner-mark";
    case 7:return "assassination:available:owner-mark";
    case 8:return "assassination:unavailable:owner-mark";
    default:return nullptr;
    }
}
// A held key never creates multiple windows; keys pressed while another app
// owns focus cannot become a mark merely by switching back to the game.
struct Keys {
    unsigned previous=0;
    unsigned poll(unsigned down,bool focused,bool modifiers,bool controlOnly=false) {
        const unsigned pressed=down&~previous;previous=down;
        if(!focused)return 0;
        // Explicit owner labels, never inferred from a key sequence or enemy distance.
        // Ctrl+Numpad7 is the negative control; Ctrl+Alt legacy keys remain excluded.
        if(modifiers)return controlOnly && (pressed & (1u<<6)) ? 8 : 0;
        for(unsigned key=1;key<=7;key++)if(pressed&(1u<<(key-1)))return key;
        return 0;
    }
};
}
