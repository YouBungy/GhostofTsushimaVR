#pragma once
// The practice layer uses a texture in both eyes. All drawing happens only
// when its instructions change. Controller models remain in the 3D layer.
namespace card {
static constexpr COLORREF ink=RGB(19,25,22),band=RGB(27,35,30),paper=RGB(242,236,221),
    secondary=RGB(198,201,187),gold=RGB(219,194,141),jade=RGB(168,207,171),
    red=RGB(217,105,81),lineColor=RGB(67,78,67),buttonFill=RGB(37,46,39);
static HFONT titleFont=nullptr,actionFont=nullptr,noteFont=nullptr,keyFont=nullptr;
static HANDLE privateFont=nullptr;
static HFONT font(int size,int weight,const wchar_t *family){
    return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_TT_PRECIS,
                       CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,family);
}
static bool initFonts(){
    std::wstring file=g_dir;
    if(!file.empty()){
        file+=L"\\fonts\\ShipporiMincho-SemiBold-sub.ttf";
        // Windows can refuse a path-backed font inside a synced game folder.
        // The process-private memory form also works in an offline WARP run.
        if(FILE *f=_wfopen(file.c_str(),L"rb")){
            if(!fseek(f,0,SEEK_END)){
                const long bytes=ftell(f);
                if(bytes>0&&bytes<=4*1024*1024&&!fseek(f,0,SEEK_SET)){
                    std::vector<unsigned char> data(size_t(bytes),0);
                    if(fread(data.data(),1,data.size(),f)==data.size()){
                        DWORD count=0;privateFont=AddFontMemResourceEx(data.data(),DWORD(bytes),nullptr,&count);
                    }
                }
            }
            fclose(f);
        }
    }
    titleFont=font(58,FW_SEMIBOLD,privateFont?L"Shippori Mincho SemiBold":L"Georgia");
    actionFont=font(39,FW_SEMIBOLD,L"Segoe UI");noteFont=font(28,FW_NORMAL,L"Segoe UI");keyFont=font(25,FW_SEMIBOLD,L"Segoe UI");
    return titleFont&&actionFont&&noteFont&&keyFont;
}
static void stopFonts(){
    for(HFONT f:{titleFont,actionFont,noteFont,keyFont})if(f)DeleteObject(f);
    titleFont=actionFont=noteFont=keyFont=nullptr;
    if(privateFont){RemoveFontMemResourceEx(privateFont);privateFont=nullptr;}
}
static void fill(RECT r,COLORREF color){
    const COLORREF old=SetDCBrushColor(dc,color);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));SetDCBrushColor(dc,old);
}
static int measure(HFONT f,const std::wstring &text){
    auto old=SelectObject(dc,f);SIZE extent{};GetTextExtentPoint32W(dc,text.data(),int(text.size()),&extent);SelectObject(dc,old);return extent.cx;
}
static void text(const std::wstring &s,HFONT f,RECT box,COLORREF color,UINT flags=DT_LEFT|DT_SINGLELINE|DT_VCENTER){
    if(s.empty()||box.right<=box.left)return;
    auto old=SelectObject(dc,f);SetTextColor(dc,color);DrawTextW(dc,s.data(),int(s.size()),&box,flags|DT_NOPREFIX);SelectObject(dc,old);
}
static bool instruction(const std::wstring &s,RECT box,COLORREF color){
    auto old=SelectObject(dc,actionFont);RECT natural=box;
    DrawTextW(dc,s.data(),int(s.size()),&natural,DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT);
    const bool atReadingSize=natural.bottom<=box.bottom;
    if(!atReadingSize)SelectObject(dc,noteFont);
    SetTextColor(dc,color);DrawTextW(dc,s.data(),int(s.size()),&box,DT_WORDBREAK|DT_NOPREFIX);SelectObject(dc,old);
    return atReadingSize;
}
static bool faceKey(vrprompt::Key k){return k>=vrprompt::Key::A&&k<=vrprompt::Key::Triangle;}
static bool shapeKey(vrprompt::Key k){return k>=vrprompt::Key::Cross&&k<=vrprompt::Key::Triangle;}
static void keyShape(vrprompt::Key k,int x,int y,int size,COLORREF color){
    auto pen=CreatePen(PS_SOLID,3,color);auto oldPen=SelectObject(dc,pen),oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
    if(k==vrprompt::Key::Circle)Ellipse(dc,x-size,y-size,x+size+1,y+size+1);
    if(k==vrprompt::Key::Square)Rectangle(dc,x-size,y-size,x+size+1,y+size+1);
    if(k==vrprompt::Key::Triangle){POINT pts[]={{x,y-size-1},{x+size+1,y+size-1},{x-size-1,y+size-1},{x,y-size-1}};Polyline(dc,pts,4);}
    if(k==vrprompt::Key::Cross){MoveToEx(dc,x-size,y-size,nullptr);LineTo(dc,x+size,y+size);MoveToEx(dc,x+size,y-size,nullptr);LineTo(dc,x-size,y+size);}
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(pen);
}
static std::wstring shortKey(const Prompt &p){
    // The adjacent hand label supplies the side. Keep localized custom bindings.
    for(const auto* prefix:{L"Left ",L"Right "}){const size_t n=wcslen(prefix);
        if(!p.label.compare(0,n,prefix))return p.label.substr(n);}
    return p.label;
}
static int keycap(const Prompt &p,int x,int cy,int available,COLORREF accent){
    if(p.label.empty()||available<=0)return 0;
    const auto name=shortKey(p);int w=std::min(available,faceKey(p.key)?44:std::max(48,measure(keyFont,name)+26));
    RECT cap{x,cy-21,x+w,cy+21};fill(cap,lineColor);InflateRect(&cap,-1,-1);fill(cap,buttonFill);
    if(shapeKey(p.key)&&w>=36)keyShape(p.key,x+w/2,cy,10,accent);
    else text(name,keyFont,{x+6,cy-20,x+w-6,cy+20},accent,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    return w;
}
static std::wstring side(const Prompt &p,int hand){
    return p.label.empty()?L"":hand?L"Right":L"Left";
}
static void controls(const Page &p){
    const bool paired=!p.hands[0].label.empty()&&!p.hands[1].label.empty();
    for(int h=0;h<2;++h){
        if(p.hands[h].label.empty())continue;
        int x=paired&&h?width/2:49;
        const int right=paired&&!h?width/2-24:width-49;
        const auto name=side(p.hands[h],h);const int len=measure(noteFont,name);
        text(name,noteFont,{x,291,x+len+2,336},secondary);x+=len+13;
        const bool extra=!p.additional[h].label.empty();
        x+=keycap(p.hands[h],x,314,extra?(right-x-36)/2:right-x,gold);
        if(extra){text(L"+",keyFont,{x+8,291,x+35,336},secondary);x+=36;keycap(p.additional[h],x,314,right-x,gold);}
    }
}
static void footer(const Page &p){
    fill({0,351,width,height},band);fill({0,351,width,352},lineColor);
    struct Action{int hand;const wchar_t *verb;const wchar_t *name;bool shown;};
    const Action items[]={{0,L"Tap",L"Back",p.back},{0,L"Hold",L"Leave",!p.navigation[0].label.empty()},
                          {1,L"Tap",p.finish?L"Return to menu":p.informational?L"Next":L"Skip",p.skip}};
    unsigned count=0;for(const auto &a:items)if(a.shown)++count;
    if(!count)return;
    int index=0;const int inner=width-98;
    for(const auto &a:items){
        if(!a.shown)continue;
        int x=49+inner*index/count;const int right=49+inner*(index+1)/count;
        if(index)fill({x-18,374,x-17,405},lineColor);
        const auto &button=p.navigation[a.hand];const auto physical=shortKey(button);
        const bool needsHand=button.label!=physical;
        // Index uses B on both hands and a Vive uses two menu buttons. The
        // same symbol is accompanied by its side for these binding pairs.
        const std::wstring verb=needsHand?std::wstring(a.verb)+(a.hand?L" right":L" left"):a.verb;
        const int verbWidth=measure(keyFont,verb),labelWidth=measure(keyFont,a.name);
        text(verb,keyFont,{x,367,x+verbWidth+2,412},secondary);x+=verbWidth+10;
        x+=keycap(button,x,390,right-x-labelWidth-16,paper)+10;
        text(a.name,keyFont,{x,367,right-2,412},paper,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);++index;
    }
}
static bool paint(const Page &p){
    SetBkMode(dc,TRANSPARENT);
    if(!p.active){
        fill({0,0,width,inviteHeight},ink);fill({0,0,6,inviteHeight},red);
        text(p.title,titleFont,{40,4,480,inviteHeight-4},paper);
        const int keyWidth=faceKey(p.navigation[0].key)?44:std::min(225,measure(keyFont,shortKey(p.navigation[0]))+26);
        const bool sameButton=shortKey(p.navigation[0])==shortKey(p.navigation[1]) && !p.navigation[0].label.empty();
        std::wstring hold=sameButton?L"Hold left":L"Hold";int x=width-38-keyWidth-13-measure(noteFont,L"for 1 second")-14-measure(noteFont,hold);
        text(hold,noteFont,{x,0,width,inviteHeight},secondary);x+=measure(noteFont,hold)+13;
        x+=keycap(p.navigation[0],x,inviteHeight/2,keyWidth,gold)+14;
        text(L"for 1 second",noteFont,{x,0,width-30,inviteHeight},paper);
        return true;
    }
    fill({0,0,width,height},ink);
    text(p.section,noteFont,{49,16,600,58},gold);
    const std::wstring count=p.finish?L"Complete":std::to_wstring(p.number)+L" of "+std::to_wstring(p.total);
    text(count,noteFont,{width-240,16,width-49,58},secondary,DT_RIGHT|DT_SINGLELINE|DT_VCENTER);
    fill({49,64,width-49,67},lineColor);
    const int right=49+int((width-98)*std::min(p.total,p.number)/p.total);
    fill({49,63,right,68},p.success||p.finish?jade:gold);
    text(p.title,titleFont,{46,76,width-42,150},paper);
    if(p.cue||p.success)fill({25,158,30,208},p.success?jade:red);
    const bool readable=instruction(p.description,{49,153,width-48,258},p.success?jade:paper);
    text(p.note,noteFont,{49,255,width-49,291},secondary,DT_LEFT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    if(!p.success&&!p.disabled)controls(p);
    footer(p);return readable;
}
}
