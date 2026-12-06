#pragma once
#include "native_prompt_art.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace native_prompt {
struct Character { uint16_t code,index; float advance; uint32_t extra[2]; };
struct Line { float width; uint32_t layout[2]; int32_t first,end; uint32_t extra[2]; };
struct Layout {
    uint8_t leading[0x10];
    const Character *chars; int32_t count; uint8_t characterMeta[12];
    const Line *lines; int32_t lineCount; uint8_t lineMeta[20];
    float width; uint8_t tail[36];
};
struct Glyph { uint16_t code;uint8_t atlas[12];uint16_t advance;uint64_t kerning; };
static_assert(sizeof(Character)==16 && sizeof(Line)==28 && offsetof(Line,first)==12);
static_assert(sizeof(Layout)==0x70 && offsetof(Layout,lines)==0x28 && offsetof(Layout,width)==0x48);
static_assert(sizeof(Glyph)==24 && offsetof(Glyph,advance)==0x0e);

struct Font {
    const Glyph *glyphs=nullptr;int count=0;float scale=0;
    int find(uint16_t code) const {
        if(!glyphs || count<=0 || count>0x7fff)return -1;
        int lo=0,hi=count;
        while(lo<hi){int m=lo+(hi-lo)/2;if(glyphs[m].code<code)lo=m+1;else hi=m;}
        return lo<count && glyphs[lo].code==code?lo:-1;
    }
};
constexpr int sourceLimit=768,lineLimit=64,drawLimit=1024;
struct DrawCopy {
    Layout layout;
    Character chars[drawLimit];
    Line lines[lineLimit];
};
inline bool inputBounds(const Layout& l){
    return l.chars && l.lines && l.count>0 && l.count<=sourceLimit && l.lineCount>0 &&
        l.lineCount<=lineLimit && std::isfinite(l.width);
}
inline bool utf16Key(const unsigned char*& p,uint16_t& code){
    const unsigned char first=*p++;
    if(first<0x80){code=first;return true;}
    const int n=first>=0xc2&&first<=0xdf?1:first>=0xe0&&first<=0xef?2:0;
    if(!n)return false;
    uint32_t cp=first&(n==1?31:15);
    for(int i=0;i<n;++i){if((*p&0xc0)!=0x80)return false;cp=(cp<<6)|(*p++&63);}
    if((n==2&&cp<0x800)||(cp>=0xd800&&cp<=0xdfff))return false;
    code=uint16_t(cp);return true;
}
// Rebuild the renderer's transient view only. The engine retains its native
// action layout for the other eye, later profile switches and a physical pad.
inline bool substitute(const Layout& src,const Font (&fonts)[3],const Route& route,const vrprompt::Map& map,
                       const vrprompt::Localized& names,DrawCopy& out) {
    const Font& art=fonts[1];
    if(!inputBounds(src)||!art.glyphs||art.count<=0||art.count>0x7fff)return false;
    bool candidate=false;
    for(int i=0;i<src.count;++i){
        auto encoded=src.chars[i].index;
        int glyph=encoded&0x7fff;
        if((encoded&0x8000) && glyph<art.count &&
           !legend(art.glyphs[glyph].code,route,map,names).keep){candidate=true;break;}
    }
    if(!candidate)return false;
    int count=0,from=0;
    bool alternate=false,applied=false;
    float maxBefore=0,maxAfter=0;
    for(int li=0;li<src.lineCount;++li){
        const Line& old=src.lines[li]; Line& line=out.lines[li];line=old;
        if(old.first<from||old.end<old.first||old.end>src.count||!std::isfinite(old.width))return false;
        while(from<old.first){if(count>=drawLimit)return false;out.chars[count++]=src.chars[from++];}
        line.first=count;
        float delta=0;
        while(from<old.end){
            const Character& ch=src.chars[from++];
            if(ch.code==0xf25b)alternate=true;else if(ch.code==0xf25c)alternate=false;
            const int gi=ch.index&0x7fff;
            auto rep=(ch.index&0x8000)&&gi<art.count?legend(art.glyphs[gi].code,route,map,names):Legend{};
            if(rep.keep){if(count>=drawLimit)return false;out.chars[count++]=ch;continue;}
            const int start=count;
            const auto& text=fonts[alternate?2:0];
            const float base=art.glyphs[gi].advance*art.scale;
            if(!(ch.advance>0.f&&base>0.f&&std::isfinite(ch.advance)&&std::isfinite(base)))return false;
            const float scale=ch.advance/base;
            auto append=[&](uint16_t cp,bool symbol){
                const Font& font=symbol?art:text;
                int ix=font.find(cp);
                if(ix<0||count>=drawLimit||!(font.scale>0.f&&std::isfinite(font.scale)))return false;
                const float advance=float(font.glyphs[ix].advance)*font.scale*scale;
                out.chars[count]={cp,uint16_t(ix|(symbol?0x8000:0)),advance,{ch.extra[0],ch.extra[1]}};
                ++count;return true;
            };
            bool replaced=true;
            if(rep.side>=0)replaced=append(rep.side?'R':'L',false)&&append(' ',false);
            if(replaced&&rep.text){
                auto p=reinterpret_cast<const unsigned char*>(rep.text);
                unsigned n=0;
                while(*p && replaced && n++<64){uint16_t cp;replaced=utf16Key(p,cp)&&append(cp,false);}
                if(*p)replaced=false;
            }
            if(replaced&&rep.symbol)replaced=append(rep.symbol,true);
            if(!replaced||start==count){
                count=start;if(count>=drawLimit)return false;out.chars[count++]=ch;
                continue;
            }
            applied=true;delta-=ch.advance;
            for(int i=start;i<count;++i)delta+=out.chars[i].advance;
        }
        line.end=count;line.width+=delta;
        maxBefore=std::max(maxBefore,old.width);maxAfter=std::max(maxAfter,line.width);
    }
    if(!applied)return false;
    while(from<src.count){if(count>=drawLimit)return false;out.chars[count++]=src.chars[from++];}
    out.layout=src;
    out.layout.chars=out.chars;out.layout.count=count;out.layout.lines=out.lines;
    out.layout.width=src.width+(maxAfter-maxBefore);
    return true;
}
}

