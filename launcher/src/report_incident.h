// Existing GPU incident evidence. Export only fixed field names, known modules, numbers, and explicit associations.
#pragma once
#include "win.h"
#include "json.h"
#include <winevt.h>
#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <functional>
#include <map>
#include <string_view>

namespace report_incident {
using Time = unsigned long long; // UTC FILETIME, in 100-ns ticks.
constexpr Time second=10000000ULL;
inline Time ticks(FILETIME t){return (Time(t.dwHighDateTime)<<32)|t.dwLowDateTime;}
inline FILETIME filetime(Time t){return FILETIME{DWORD(t),DWORD(t>>32)};}
inline Time distance(Time a,Time b){return a>b?a-b:b-a;}
inline Time modified(const std::wstring& p){
    WIN32_FILE_ATTRIBUTE_DATA d{};
    return GetFileAttributesExW(p.c_str(),GetFileExInfoStandard,&d)&&!(d.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)?ticks(d.ftLastWriteTime):0;
}
inline std::string utc(Time t){
    FILETIME f=filetime(t); SYSTEMTIME s{};if(!FileTimeToSystemTime(&f,&s))return {};
    char b[40];snprintf(b,sizeof b,"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ",s.wYear,s.wMonth,s.wDay,s.wHour,s.wMinute,s.wSecond,s.wMilliseconds);return b;
}
inline Time number(std::string_view s,int radix=10){
    if(s.empty()||s.size()>20)return 0;
    if(radix==16&&s.size()>2&&s[0]=='0'&&(s[1]=='x'||s[1]=='X'))s.remove_prefix(2);
    Time n=0;
    for(char c:s){int d=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;
        if(d<0||d>=radix||n>(~Time(0)-unsigned(d))/unsigned(radix))return 0;n=n*radix+d;}
    return n;
}
inline bool equal(const std::string& a,const char* b){return !_stricmp(a.c_str(),b);}
inline std::string knownModule(const std::string& value){
    for(auto n:{"GhostOfTsushima.exe","xinput1_4.dll","GoTVRHost.exe","dxgi.dll","d3d12.dll","d3d12core.dll","dxcore.dll",
          "nvwgf2umx.dll","nvgpucomp64.dll","nvapi64.dll","sl.interposer.dll","nvngx_dlss.dll","nvngx_dlssg.dll",
          "dxgidebug.dll","kernelbase.dll","ntdll.dll","amdxc64.dll","atidxx64.dll","igd12umd64.dll"})if(equal(value,n))return n;
    return {};
}
struct Incident {Time time=0;DWORD tid=0,pid=0;std::string reason,api,phase="unestablished";Time apiTime=0;std::string apiResult;};
inline Time wallTime(Time mtime,unsigned h,unsigned m,unsigned s,unsigned ms){
    FILETIME ft=filetime(mtime);SYSTEMTIME fileUtc{},local{},atUtc{};
    if(!mtime||h>23||m>59||s>59||ms>999||!FileTimeToSystemTime(&ft,&fileUtc)||!SystemTimeToTzSpecificLocalTime(nullptr,&fileUtc,&local))return 0;
    local.wHour=WORD(h);local.wMinute=WORD(m);local.wSecond=WORD(s);local.wMilliseconds=WORD(ms);
    if(!TzSpecificLocalTimeToSystemTime(nullptr,&local,&atUtc)||!SystemTimeToFileTime(&atUtc,&ft))return 0;
    const Time raw=ticks(ft),day=86400*second; Time matched=raw;
    if(raw>day&&distance(raw-day,mtime)<distance(matched,mtime))matched=raw-day;
    if(distance(raw+day,mtime)<distance(matched,mtime))matched=raw+day;
    return distance(matched,mtime)<=300*second?matched:0;
}
inline std::string failedHresult(const std::wstring& field);
inline void identifyNativeCall(Incident& e,std::string_view body,size_t cursor,Time nativeWrite){
    // The game logs memory and temperature queries between the HRESULT and removal.
    // Another thread can report a different call within the same millisecond.
    const size_t limit=cursor>128*1024?cursor-128*1024:0;
    while(cursor!=body.npos&&cursor>limit){
        const size_t newline=body.rfind('\n',cursor-1), begin=newline==body.npos?0:newline+1;
        auto row=body.substr(begin,cursor-begin);cursor=newline;
        if(!row.empty()&&row.back()=='\r')row.remove_suffix(1);
        const auto sep=row.find(" > ");if(sep==row.npos||sep>42)continue;
        unsigned h,m,s,ms,tid;
        const std::string stamp(row.substr(0,sep));
        if(sscanf(stamp.c_str(),"%u:%u:%u:%u (%u)",&h,&m,&s,&ms,&tid)!=5||tid!=e.tid)continue;
        const auto at=wallTime(nativeWrite,h,m,s,ms);
        if(!at||at>e.time||e.time-at>2*second)break;
        const auto msg=row.substr(sep+3);
        if(!e.apiTime){
            constexpr std::string_view marker=" failed with HRESULT ";
            const auto failure=msg.find(marker);
            if(msg.substr(0,6)!="[D3D] "||failure==msg.npos)continue;
            auto token=msg.substr(failure+marker.size());token=token.substr(0,token.find_first_of(" \t\r"));
            const auto hr=failedHresult(win::wide(std::string(token)));
            if(hr.empty()||(!equal(hr,"0x887A0005")&&!equal(hr,e.reason.c_str())))break;
            e.apiTime=at;e.apiResult=hr;
            for(const char* api:{"CreateCommandAllocator","CreateComputePipelineState","CreateGraphicsPipelineState","CreateCommittedResource","Present","ResizeBuffers"}){
                if(msg.substr(0,failure).find(std::string("->")+api+"(")!=msg.npos){e.api=api;return;}
            }
            // The compute worker prints its call separately on the preceding same-thread record.
            if(msg.substr(0,failure)!="[D3D] hr")break;
        }else{
            if(at<=e.apiTime&&e.apiTime-at<=second/4){
                for(const char* api:{"CreateComputePipelineState","CreateGraphicsPipelineState"}){
                    if(msg==std::string("[Render] ")+api+" failed."){e.api=api;break;}
                }
            }
            break;
        }
    }
}
inline Incident identify(const std::string& native,Time nativeWrite,const std::string& mod,Time modWrite){
    Incident e;const auto start=native.rfind("[Startup] Build:");
    std::string_view body(native);if(start!=std::string::npos)body.remove_prefix(start);
    const auto hit=body.rfind("[D3D] ERROR! Device removed detected (0x");
    if(hit==std::string_view::npos)return e;
    const auto code=body.find("0x",hit);auto digits=body.substr(code+2,8);
    if(digits.size()!=8||!number(digits,16))return e;
    const auto previous=body.rfind('\n',hit);std::string line(body.substr(previous==body.npos?0:previous+1,hit-(previous==body.npos?0:previous+1)));
    unsigned h=0,m=0,s=0,ms=0,tid=0;
    if(sscanf(line.c_str(),"%u:%u:%u:%u (%u) >",&h,&m,&s,&ms,&tid)!=5)return e;
    e.time=wallTime(nativeWrite,h,m,s,ms);if(!e.time)return {};
    e.tid=tid;e.reason="0x"+std::string(digits);
    if(previous!=body.npos)identifyNativeCall(e,body,previous,nativeWrite);
    // Process ID and phase require independent agreement between both logs; a retained host log is not sufficient.
    if(!e.tid||!modWrite||distance(modWrite,e.time)>120*second)return e;
    const auto mark=mod.rfind("CRASH (first chance");if(mark==std::string::npos)return e;
    const auto end=mod.find('\n',mark);const auto crash=mod.substr(mark,std::min<size_t>(end==std::string::npos?mod.size()-mark:end-mark,2048));
    if(crash.find("thread "+std::to_string(e.tid)+" at game+")==crash.npos)return e;
    auto pid=mod.rfind("pid=",mark);if(pid==std::string::npos)return e;
    size_t pe=mod.find(' ',pid+4);if(pe==std::string::npos||mod.compare(pe,5," exe="))return e;
    const auto id=number(std::string_view(mod).substr(pid+4,pe-pid-4));
    if(!id||id>0xffffffffULL)return e;
    e.pid=DWORD(id);
    if(mod.find("before native GPU confirmation; renderer hooks stayed inactive",pid)<mark)e.phase="before first confirmed native Present; VR renderer hooks deferred";
    else if(mod.find("before first native Present",pid)<mark)e.phase="before first confirmed native Present";
    else if(mod.find("session running",pid)<mark)e.phase="OpenXR session had started";
    return e;
}
inline std::wstring folder(REFKNOWNFOLDERID id){
    PWSTR w=nullptr;std::wstring result;if(SUCCEEDED(SHGetKnownFolderPath(id,KF_FLAG_DONT_VERIFY,nullptr,&w))&&w)result=w;CoTaskMemFree(w);return result;
}
inline std::map<std::string,std::string> werFields(const std::string& input){
    std::map<std::string,std::string> f;
    for(size_t pos=0;pos<input.size();){
        size_t end=input.find('\n',pos);if(end==input.npos)end=input.size();
        size_t eq=input.find('=',pos);
        if(eq<end&&eq-pos<24){auto k=input.substr(pos,eq-pos);if(k=="EventType"||k=="NsAppName"||k=="EventTime"||k.rfind("Sig[",0)==0){
            const auto count=end-eq-1;if(count<=90){auto v=input.substr(eq+1,count);if(!v.empty()&&v.back()=='\r')v.pop_back();f[k]=v;}
        }}
        pos=end+1;
    }return f;
}
inline bool addWer(json::Writer& j,const std::string& input,const Incident& incident){
    auto f=werFields(input);const auto t=number(f["EventTime"]);
    if(!t||distance(t,incident.time)>120*second)return false; // file modification can be a later WER upload.
    const auto type=f["EventType"],first=f["Sig[0].Value"];const bool kernel=equal(type,"LiveKernelEvent");
    std::string category,subtype;
    if(kernel){for(auto k:{"141","117","116","142","1b0","1b8"})if(equal(first,k))subtype=k;if(subtype.empty())return false;category="system GPU report; time correlation only";}
    else {if(!(equal(type,"APPCRASH")||equal(type,"AppHangB1")||equal(type,"BEX64")||equal(type,"MoAppCrash")))return false;
        if(!equal(first,"GhostOfTsushima.exe")&&!equal(f["NsAppName"],"GhostOfTsushima.exe"))return false;category="named game and time; PID unverified";}
    j.beginObject().kv("utc",utc(t)).kv("association",category);
    if(kernel)j.kv("gpuCode",subtype);
    for(int i=0;i<12;i++){const auto base="Sig["+std::to_string(i)+"].";const auto label=f[base+"Name"],value=f[base+"Value"];
        if(equal(label,"Fault Module Name")||equal(label,"Faulting Module Name")){const auto module=knownModule(value);if(!module.empty())j.kv("module",module);}
        if(equal(label,"Exception Code")&&number(value,16))j.kv("exceptionCode",value);}
    j.endObject();return true;
}
inline bool readWer(const std::wstring& file,std::string& text){
    WIN32_FILE_ATTRIBUTE_DATA d{};if(!GetFileAttributesExW(file.c_str(),GetFileExInfoStandard,&d)||(d.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||d.nFileSizeHigh||d.nFileSizeLow>256*1024)return false;
    HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
    std::string raw(d.nFileSizeLow,'\0');DWORD n=0;bool ok=ReadFile(h,raw.data(),d.nFileSizeLow,&n,nullptr)&&n==d.nFileSizeLow;CloseHandle(h);if(!ok)return false;
    if(raw.size()>=2&&(unsigned char)raw[0]==0xff&&(unsigned char)raw[1]==0xfe){if(raw.size()%2)return false;
        std::wstring w((raw.size()-2)/2,L'\0');memcpy(w.data(),raw.data()+2,w.size()*2);text=win::utf8(w);}
    else text=(raw.size()>=3&&raw.compare(0,3,"\xef\xbb\xbf")==0)?raw.substr(3):raw;
    return true;
}
inline unsigned filesAt(const std::wstring& dir,const wchar_t* glob,bool directories, const std::function<void(const WIN32_FIND_DATAW&)>& visit){
    const DWORD attrs=GetFileAttributesW(dir.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES)return GetLastError();
    if(!(attrs&FILE_ATTRIBUTE_DIRECTORY)||(attrs&FILE_ATTRIBUTE_REPARSE_POINT))return ERROR_ACCESS_DENIED;
    WIN32_FIND_DATAW d{};HANDLE h=FindFirstFileW(win::join(dir,glob).c_str(),&d);
    if(h==INVALID_HANDLE_VALUE)return GetLastError();unsigned count=0;DWORD status=ERROR_SUCCESS;
    do{if(++count>128){status=ERROR_MORE_DATA;break;}if((d.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)||bool(d.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=directories)continue;visit(d);}
    while(FindNextFileW(h,&d));FindClose(h);return status;
}
inline std::wstring recordText(const std::wstring& xml,const wchar_t* tag){
    const auto start=xml.find(tag);if(start==xml.npos)return {};auto a=xml.find(L'>',start),b=xml.find(L'<',a);if(a==xml.npos||b==xml.npos||b-a>100)return {};return xml.substr(a+1,b-a-1);
}
inline std::wstring namedData(const std::wstring& xml,const wchar_t* name){
    auto value=recordText(xml,(std::wstring(L"<Data Name='")+name+L"'").c_str());if(!value.empty())return value;
    return recordText(xml,(std::wstring(L"<Data Name=\"")+name+L"\"").c_str());
}
inline std::string eventNumber(const std::wstring& field){
    const auto s=win::utf8(field);
    const bool hex=s.size()>=3&&s[0]=='0'&&(s[1]=='x'||s[1]=='X');
    const auto first=hex?2u:0u;
    if(s.empty()||s.size()-first>(hex?16u:20u)||s.find_first_not_of(hex?"0123456789abcdefABCDEF":"0123456789",first)!=s.npos)return {};
    return s;
}
inline std::string failedHresult(const std::wstring& field){
    const auto raw=win::utf8(field);
    if(raw.empty()||raw.size()>11)return {};
    const bool neg=raw[0]=='-';const auto magnitude=neg?raw.substr(1):raw;
    const bool hex=magnitude.size()>2&&magnitude[0]=='0'&&(magnitude[1]=='x'||magnitude[1]=='X');
    if((neg&&hex)||eventNumber(win::wide(magnitude)).empty())return {};
    const auto value=number(magnitude,hex?16:10);
    if(value>MAXDWORD||(neg&&value>0x80000000ULL))return {};
    const DWORD hr=neg?0u-DWORD(value):DWORD(value);
    if(!(hr&0x80000000u))return {};char out[16];snprintf(out,sizeof out,"0x%08lX",hr);return out;
}
inline Time eventProcessId(const std::wstring& xml){
    const auto start=xml.find(L"<Execution ");if(start==xml.npos)return 0;const auto end=xml.find('>',start);
    const auto key=xml.find(L"ProcessID=",start);if(key==xml.npos||key+11>=end||end==xml.npos)return 0;
    wchar_t quote=xml[key+10];if(quote!=L'\''&&quote!=L'"')return 0;
    const auto stop=xml.find(quote,key+11);if(stop==xml.npos||stop>end)return 0;
    return number(win::utf8(xml.substr(key+11,stop-key-11)));
}
inline bool addEvent(json::Writer& out,const std::wstring& xml,const std::string& provider,const Incident& i){
    const auto id=number(win::utf8(recordText(xml,L"<EventID")));if(!id||id>65535)return false;
    bool app=provider=="Application Error"||provider=="Application Hang";Time pid=0;
    const bool d3dResult=provider=="Microsoft-Windows-Direct3D12"&&(id==95||id==107||id==108);
    const auto result=d3dResult?failedHresult(namedData(xml,L"m_hr")):std::string{};
    if(d3dResult){pid=eventProcessId(xml);if(result.empty()||(i.pid&&pid&&i.pid!=pid))return false;}
    if(app){if(id!=(provider=="Application Error"?1000u:1002u)||_wcsicmp(namedData(xml,L"AppName").c_str(),L"GhostOfTsushima.exe"))return false;
        auto txt=win::utf8(namedData(xml,L"ProcessId"));pid=number(txt,txt.size()>2&&txt[0]=='0'&&(txt[1]=='x'||txt[1]=='X')?16:10);
        if(pid&&i.pid&&pid!=i.pid)return false;}
    const auto time=xml.find(L"SystemTime=");if(time==xml.npos||time+12>=xml.size())return false;
    const auto end=xml.find(xml[time+11],time+12);if(end==xml.npos||end-time>48)return false;
    auto eventUtc=xml.substr(time+12,end-time-12);if(eventUtc.empty()||eventUtc.find_first_not_of(L"0123456789-:.TZ")!=eventUtc.npos)return false;
    out.beginObject().kv("provider",provider).kvInt("eventId",id).kv("utc",win::utf8(eventUtc))
       .kv("association",app?(pid&&i.pid?"matching game PID and event window":"named game and time; PID unverified"):
           d3dResult&&i.pid&&pid?"D3D result recorded in game PID and time window":"system driver event; time correlation only");
    if(d3dResult)out.kv("returnedHresult",result);
    if(app){auto mod=knownModule(win::utf8(namedData(xml,L"ModuleName")));if(!mod.empty())out.kv("module",mod);
        auto code=win::utf8(namedData(xml,L"ExceptionCode"));if(number(code,16))out.kv("exceptionCode",code);}
    else {
        // Use only named numerical fields. Do not expose service SIDs, binary dumps, text, or process paths.
        for(const wchar_t* n:{L"Reason",L"ErrorCode",L"HResult",L"Status",L"NodeOrdinal",L"EngineOrdinal",
                              L"LastHwCompletedFenceId",L"LastHwSubmittedFenceId",L"NumberOfPendingSuspendRequests",L"PresentId"}){
            auto v=eventNumber(namedData(xml,n));if(!v.empty())out.kv(win::utf8(n),v);
        }
    }
    out.endObject();return true;
}
struct EventApi{
    HMODULE dll=LoadLibraryExW(L"wevtapi.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    decltype(&EvtQuery) query=dll?(decltype(&EvtQuery))GetProcAddress(dll,"EvtQuery"):nullptr;
    decltype(&EvtNext) next=dll?(decltype(&EvtNext))GetProcAddress(dll,"EvtNext"):nullptr;
    decltype(&EvtRender) render=dll?(decltype(&EvtRender))GetProcAddress(dll,"EvtRender"):nullptr;
    decltype(&EvtOpenChannelConfig) config=dll?(decltype(&EvtOpenChannelConfig))GetProcAddress(dll,"EvtOpenChannelConfig"):nullptr;
    decltype(&EvtGetChannelConfigProperty) get=dll?(decltype(&EvtGetChannelConfigProperty))GetProcAddress(dll,"EvtGetChannelConfigProperty"):nullptr;
    decltype(&EvtClose) close=dll?(decltype(&EvtClose))GetProcAddress(dll,"EvtClose"):nullptr;
    ~EventApi(){if(dll)FreeLibrary(dll);}
};
struct SourceStatus{
    const wchar_t* channel;
    const wchar_t* provider;
    DWORD error=0,examined=0,retained=0;
    bool disabled=false,limited=false,configKnown=false;
    const char* state() const {
        if(error==ERROR_ACCESS_DENIED)return "access_denied";
        if(error==ERROR_EVT_CHANNEL_NOT_FOUND||error==ERROR_FILE_NOT_FOUND||error==ERROR_PATH_NOT_FOUND)return "not_present";
        if(error)return "unavailable";
        if(limited)return "bounded";
        if(disabled)return retained?"disabled_with_retained_events":"disabled";
        return retained?"matching_events":"no_matching_events";
    }
    void write(json::Writer& j) const {
        j.beginObject().kv("channel",win::utf8(channel)).kv("provider",win::utf8(provider)).kv("status",state());
        if(configKnown)j.kv("disabledAtReportTime",disabled);
        j.kvInt("win32Error",error).kvInt("examined",examined).kvInt("retained",retained).endObject();
    }
};
inline unsigned events(json::Writer& j,const Incident& i,std::vector<SourceStatus>* details=nullptr){
    EventApi api;DWORD status=ERROR_SUCCESS;
    const std::wstring from=win::wide(utc(i.time-120*second)),to=win::wide(utc(i.time+120*second));
    const wchar_t* dx=L"Microsoft-Windows-DxgKrnl",*d3d=L"Microsoft-Windows-Direct3D12";
    SourceStatus sources[]={{L"Application",L"Application Error"},{L"Application",L"Application Hang"},{L"System",L"Display"},
       {L"System",L"nvlddmkm"},{L"System",L"amdwddmg"},{L"System",L"igfx"},{L"System",dx},
       {L"Microsoft-Windows-DxgKrnl-Admin",dx},{L"Microsoft-Windows-DxgKrnl-Operational",dx},
       {L"Microsoft-Windows-DxgKrnl/Diagnostic",dx},{L"Microsoft-Windows-Direct3D12/Logging",d3d},{L"Microsoft-Windows-Direct3D12/Analytic",d3d}};
    for(auto& s:sources){
        if(!api.query||!api.next||!api.render||!api.close||!api.config||!api.get){s.error=ERROR_PROC_NOT_FOUND;continue;}
        // Preserve previously configured Windows channels. Never enable an analytic session from the reporter.
        EVT_HANDLE cfg=api.config(nullptr,s.channel,0);
        if(!cfg){s.error=GetLastError();continue;}
        EVT_VARIANT value{};DWORD used=0;
        if(!api.get(cfg,EvtChannelConfigEnabled,0,sizeof(value),&value,&used))s.error=GetLastError();
        else if(value.Type!=EvtVarTypeBoolean)s.error=ERROR_INVALID_DATA;
        else {s.configKnown=true;s.disabled=!value.BooleanVal;}
        api.close(cfg);if(s.error)continue;
        const bool dedicated=wcsncmp(s.channel,L"Microsoft-Windows-",18)==0;
        std::wstring extra;
        if(dedicated&&s.provider==dx)extra=L" and ((Level >= 1 and Level <= 3) or EventID=71 or EventID=467 or EventID=540 or EventID=541)";
        auto filter=L"*[System[Provider[@Name='"+std::wstring(s.provider)+L"'] and TimeCreated[@SystemTime >= '"+from+L"' and @SystemTime <= '"+to+L"']"+extra+L"]";
        if(dedicated&&s.provider==d3d){
            // D3D12 command allocator/recorder result events carry m_hr at level 0 on retail Windows.
            const auto exec=i.pid?(L" and Execution[@ProcessID="+std::to_wstring(i.pid)+L"]"):std::wstring{};
            filter+=L" and (System[(Level >= 1 and Level <= 3)] or (System[(EventID=95 or EventID=107 or EventID=108)"+exec+L"] and EventData[Data[@Name='m_hr'] != 0]))";
        }
        filter+=L"]";
        EVT_HANDLE q=api.query(nullptr,s.channel,filter.c_str(),EvtQueryChannelPath|(dedicated?EvtQueryForwardDirection:EvtQueryReverseDirection));
        if(!q){s.error=GetLastError();continue;}
        for(int count=0;count<24;count++){
            EVT_HANDLE ev{};DWORD n=0;if(!api.next(q,1,&ev,250,0,&n)){DWORD e=GetLastError();if(e!=ERROR_NO_MORE_ITEMS)s.error=e;break;}
            ++s.examined;
            DWORD bytes=0,props=0;api.render(nullptr,ev,EvtRenderEventXml,0,nullptr,&bytes,&props);
            if(bytes>=sizeof(wchar_t)&&bytes<=64*1024){std::wstring xml(bytes/sizeof(wchar_t),L'\0');
                if(api.render(nullptr,ev,EvtRenderEventXml,bytes,xml.data(),&bytes,&props))s.retained+=addEvent(j,xml,win::utf8(s.provider),i);
                else s.error=GetLastError();
            }else if(bytes>64*1024)s.limited=true;else s.error=GetLastError();
            api.close(ev);if(count==23)s.limited=true;
        }api.close(q);
    }
    for(const auto& s:sources){
        if(details)details->push_back(s);
        // Optional channel absence/disabled is an explicit per-source result rather than failure of the entire query.
        if(s.error&&strcmp(s.state(),"not_present")&&!status)status=s.error;
    }
    return status;
}
inline unsigned cacheWord(const std::string& data,size_t at){
    unsigned value=0;memcpy(&value,data.data()+at,4);return value;
}
inline void pipelineCache(json::Writer& j,const std::wstring& file,bool user){
    j.beginObject();
    HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE){j.kv("status",GetLastError()==ERROR_FILE_NOT_FOUND||GetLastError()==ERROR_PATH_NOT_FOUND?"not present":"could not open").endObject();return;}
    BY_HANDLE_FILE_INFORMATION initial{},final{};
    if(!GetFileInformationByHandle(h,&initial)||(initial.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))){
        CloseHandle(h);j.kv("status","unavailable or not a regular local file").endObject();return;
    }
    Time size=(Time(initial.nFileSizeHigh)<<32)|initial.nFileSizeLow; j.kvInt("bytes",size);
    if(size>(user?4u:16u)*1024*1024){CloseHandle(h);j.kv("status","above bounded read limit").kv("hashComplete",false).endObject();return;}
    std::string data(size_t(size),'\0');DWORD n=0;
    bool read=ReadFile(h,data.data(),DWORD(size),&n,nullptr)&&n==size&&GetFileInformationByHandle(h,&final)&&
        final.nFileSizeHigh==initial.nFileSizeHigh&&final.nFileSizeLow==initial.nFileSizeLow&&
        ticks(final.ftLastWriteTime)==ticks(initial.ftLastWriteTime);
    CloseHandle(h);
    if(!read){j.kv("status","short read or cache changed").kv("hashComplete",false).endObject();return;}
    const auto hash=win::sha256(data);j.kv("hashComplete",hash.size()==64);if(hash.size()==64)j.kv("sha256",hash);
    if(!user){j.kv("status","stock fingerprint only").endObject();return;}
    constexpr size_t header=12,stride=204;
    if(data.size()<header||cacheWord(data,0)!=2||cacheWord(data,4)!=6||cacheWord(data,8)!=0xdecafbadu||(data.size()-header)%stride){
        j.kv("status","unrecognized user cache layout; no row data exported").endObject();return;}
    const auto rows=(data.size()-header)/stride;
    j.key("header").beginArray().integer(2).integer(6).str("0xdecafbad").endArray().kvInt("recordBytes",stride).kvInt("rowCount",rows);
    if(rows>256){j.kv("status","recognized header; too many rows for the per-entry report").kv("rowsOmitted",true).endObject();return;}
    for(size_t at=header;at<data.size();at+=stride){
        unsigned rolling=0;for(size_t k=4;k<stride;k++)rolling=rolling*0x3e5u+static_cast<unsigned char>(data[at+k]);
        if(rolling!=cacheWord(data,at)){j.kv("status","row checksum mismatch; no row data exported").kv("rowsOmitted",true).endObject();return;}
    }
    j.kv("status","header, stride and every row checksum validated").kv("rowsOmitted",false).key("rows").beginArray();
    for(size_t at=header;at<data.size();at+=stride){
        j.beginObject().kvInt("nativeChecksum",cacheWord(data,at)).kvInt("wordAtOffset4",cacheWord(data,at+4))
         .kv("sha256",win::sha256(data.substr(at,stride))).endObject();
    }
    j.endArray().endObject();
}
inline std::string cacheReport(const std::wstring& game,const std::wstring& roaming){
    json::Writer j;j.beginObject().kv("scope","Files at report time; not proof of the pipelines submitted or present at failure. No raw cache data included.").key("stock");
    pipelineCache(j,win::join(game,L"default.pso"),false);j.key("user");
    if(roaming.empty())j.beginObject().kv("status","roaming folder unavailable").endObject();
    else pipelineCache(j,win::join(roaming,L"Sucker Punch Productions\\Ghost of Tsushima DIRECTOR'S CUT\\user.pso"),true);
    return j.endObject().text();
}
inline std::string build(const Incident& i,const std::wstring& documents,const std::wstring& local,const std::wstring& common,bool querySystem=true){
    json::Writer j;j.beginObject().kvInt("schema",1);
    if(!i.time){j.kv("status","no dated native device-removal entry tied to the on-disk renderer log; Windows records not queried");return j.endObject().text();}
    j.kv("status",i.reason.empty()?"corroborated first graphics fault; native renderer reason unavailable":"native device removal").kv("nativeFailureUtc",utc(i.time)).kv("phase",i.phase);
    if(i.tid)j.kvInt("nativeThreadId",i.tid);if(!i.reason.empty())j.kv("deviceReason",i.reason);
    if(i.pid)j.kvInt("gamePid",i.pid);if(!i.api.empty())j.kv("apiReportingFailure",i.api);
    if(i.apiTime)j.kv("nativeApiFailureUtc",utc(i.apiTime)).kv("nativeApiHresult",i.apiResult);
    j.kvInt("nearbyWindowSeconds",120).key("gameDumpMetadata").beginArray();
    unsigned limited=0,unreadable=0;
    auto countStatus=[&](unsigned s){if(s==ERROR_MORE_DATA)++limited;else if(s&&s!=ERROR_FILE_NOT_FOUND&&s!=ERROR_PATH_NOT_FOUND)++unreadable;};
    for(auto kind:{0,1,2}){
        if(kind&&local.empty())continue;
        const std::wstring dir=kind?win::join(local,L"CrashDumps"):documents;if(dir.empty())continue;
        const wchar_t* glob=kind==0?L"Ghost of Tsushima DIRECTOR'S CUT*.mdmp":kind==1?L"GhostOfTsushima.exe.*.dmp":L"GhostOfTsushima-*.dxdmp";
        countStatus(filesAt(dir,glob,false,[&](const WIN32_FIND_DATAW& fd){Time t=ticks(fd.ftLastWriteTime);if(distance(t,i.time)>120*second)return;
            Time pid=0;if(kind==1){std::wstring name=fd.cFileName;const auto first=name.find(L".exe.");if(first!=name.npos){auto last=name.rfind(L'.');if(last>first+5)pid=number(win::utf8(name.substr(first+5,last-first-5)));}if(i.pid&&pid&&pid!=i.pid)return;}
            j.beginObject().kv("kind",kind==2?"game GPU dump":kind==1?"Windows game minidump":"native game minidump").kv("modifiedUtc",utc(t))
             .kvInt("bytes",(Time(fd.nFileSizeHigh)<<32)|fd.nFileSizeLow).kv("association",i.pid&&pid?"game filename PID and time":"game filename and time; PID unverified").endObject();
        }));
    }
    j.endArray().key("archivedWindowsErrorReports").beginArray();
    for(const auto& base:{local,common})for(const auto suffix:{L"ReportArchive",L"ReportQueue"}){
        if(base.empty())continue;const auto dir=win::join(win::join(base,L"Microsoft\\Windows\\WER"),suffix);
        for(auto glob:{L"AppCrash_GhostOfTsus*",L"AppHang_GhostOfTsus*",L"Kernel_*",L"BEX64_GhostOfTsus*"})
            countStatus(filesAt(dir,glob,true,[&](const WIN32_FIND_DATAW& fd){
                const auto file=win::join(win::join(dir,fd.cFileName),L"Report.wer");
                // Ignore old archive files before opening; EventTime is separately mandatory for an actual match.
                if(modified(file)+86400*second<i.time)return;std::string data;if(readWer(file,data))addWer(j,data,i);else ++unreadable;
            }));
    }
    std::vector<SourceStatus> checks;
    j.endArray().key("windowsEvents").beginArray();unsigned es=querySystem?events(j,i,&checks):ERROR_NOT_SUPPORTED;
    j.endArray().key("eventSources").beginArray();for(const auto& s:checks)s.write(j);
    j.endArray().kvInt("eventQueryStatus",es).kvInt("boundedFileSearches",limited).kvInt("unreadableFilesOrLocations",unreadable)
     .kv("scope","Existing records on this computer. Windows driver events and live-kernel reports are system-wide. Dump contents and event message text are excluded.");
    return j.endObject().text();
}
}
