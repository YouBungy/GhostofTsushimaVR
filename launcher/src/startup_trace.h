// Short, separate-process graphics trace for a launch following a renderer loss.
// Collect only events belonging to this game's executable. No ETL or raw payload is saved.
#pragma once
#include "win.h"
#include "json.h"
#include <evntrace.h>
#include <evntcons.h>
#include <tdh.h>
#include <thread>
#include <mutex>
#include <deque>
#include <array>
#include <map>

namespace startup_trace {
// SDK values from TDH_IN_TYPE and evntprov.h (older llvm-mingw headers omit them).
constexpr USHORT inputInt8=3,inputUint64=10,inputHex32=20,inputHex64=21;
constexpr ULONG executableFilter=0x80000008;
using Tick=unsigned long long;
inline Tick ticks(FILETIME f){return (Tick(f.dwHighDateTime)<<32)|f.dwLowDateTime;}
inline Tick now(){FILETIME f{};GetSystemTimeAsFileTime(&f);return ticks(f);}
static const GUID provider[]={ {0x5d8087dd,0x3a9b,0x4f56,{0x90,0xdf,0x49,0x19,0x6c,0xdc,0x4f,0x11}},
 {0xca11c036,0x0102,0x4a2d,{0xa6,0xad,0xf0,0x3c,0xfe,0xd5,0xd3,0xc9}},
 {0x802ec45a,0x1e99,0x4b83,{0x99,0x20,0x87,0xc9,0x82,0x77,0xba,0x9d}} };
static const char* const names[]={"Direct3D12","DXGI","DxgKrnl"};
inline std::string result(ULONG s){
    if(s==ERROR_SUCCESS)return "enabled";
    if(s==ERROR_ACCESS_DENIED||s==ERROR_PRIVILEGE_NOT_HELD)return "access denied";
    if(s==ERROR_NOT_FOUND)return "unavailable";
    if(s==ERROR_NOT_READY)return "not enabled";
    return "error "+std::to_string(s);
}
struct Event {
    Tick time=0; DWORD tid=0; unsigned short id=0,task=0; unsigned char source=0,version=0,opcode=0,level=0;
    std::string name; std::vector<std::pair<std::string,Tick>> fields; bool error=false;
};
using InfoFn=decltype(&TdhGetEventInformation);
using SizeFn=decltype(&TdhGetPropertySize);
using PropertyFn=decltype(&TdhGetProperty);
struct State {
    std::wstring expected,output;
    Tick start=now(),created=0;DWORD pid=0;HANDLE process=nullptr;
    DWORD startStatus=ERROR_NOT_READY,openStatus=ERROR_NOT_READY,providerStatus[3]={ERROR_NOT_READY,ERROR_NOT_READY,ERROR_NOT_READY};
    Tick seen=0,dropped=0;ULONG lost=0;
    std::deque<Event> recent;std::vector<Event> first,errors;std::mutex lock;
    std::vector<std::string> modules; bool sawExit=false;DWORD exitCode=0;
    InfoFn info=nullptr;SizeFn propSize=nullptr;PropertyFn prop=nullptr;
    std::map<unsigned long long,std::pair<std::string,std::vector<std::wstring>>> schemas;
};
// Only public numeric event attributes are retained. Never save paths, labels, memory contents or shader bytes.
inline bool keepField(const wchar_t* n){
    for(auto s:{L"hr",L"m_hr",L"hresult",L"LastHwCompletedFenceId",L"LastHwSubmittedFenceId",L"result",L"status",L"errorcode",L"reason",L"removalreason",L"deviceremovedreason",
        L"fencevalue",L"submissionid",L"sequence",L"engineordinal",L"nodemetadata",L"packettype",L"queueordinal",
        L"nodeordinal",L"commandlisttype",L"submissionsequence",L"queuecount",L"numcommandlists"})if(!_wcsicmp(n,s))return true;
    return false;
}
inline bool acquire(State& s,DWORD pid){
    if(!pid)return false;
    if(s.process)return pid==s.pid;
    HANDLE h=OpenProcess(SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);if(!h)return false;
    wchar_t path[32768];DWORD length=_countof(path);FILETIME c{},e{},k{},u{};
    if(!QueryFullProcessImageNameW(h,0,path,&length)||_wcsicmp(path,s.expected.c_str())||
       !GetProcessTimes(h,&c,&e,&k,&u)||ticks(c)<s.start-10000000ULL){CloseHandle(h);return false;}
    s.process=h;s.pid=pid;s.created=ticks(c);return true;
}
inline void discover(State& s){
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(snap==INVALID_HANDLE_VALUE)return;
    PROCESSENTRY32W p{};p.dwSize=sizeof(p);auto base=s.expected.substr(s.expected.find_last_of(L"\\/")+1);
    if(Process32FirstW(snap,&p))do{if(!_wcsicmp(p.szExeFile,base.c_str())&&acquire(s,p.th32ProcessID))break;}while(Process32NextW(snap,&p));
    CloseHandle(snap);
}
inline void moduleSnapshot(State& s){
    if(!s.pid)return;
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE|TH32CS_SNAPMODULE32,s.pid);
    if(snap==INVALID_HANDLE_VALUE)return;
    MODULEENTRY32W m{};m.dwSize=sizeof(m);
    if(Module32FirstW(snap,&m))do{
        for(auto name:{L"dxgi.dll",L"d3d12.dll",L"D3D12Core.dll",L"nvwgf2umx.dll",L"nvgpucomp64.dll",
            L"sl.interposer.dll",L"nvngx_dlss.dll",L"GameOverlayRenderer64.dll",L"CheekyFoveatedDLSSRuntime.dll",L"xinput1_4.dll"}){
            if(_wcsicmp(m.szModule,name))continue;auto label=win::utf8(name);
            if(!_wcsicmp(name,L"xinput1_4.dll"))label+=!_wcsicmp(m.szExePath,win::join(win::parent(s.expected),name).c_str())?" (game folder)":" (outside game folder)";
            if(std::find(s.modules.begin(),s.modules.end(),label)==s.modules.end())s.modules.push_back(label);
        }
    }while(Module32NextW(snap,&m));CloseHandle(snap);
}
inline const wchar_t* metadataString(const std::vector<BYTE>& mem,ULONG offset){
    if(!offset||offset%sizeof(wchar_t)||offset+sizeof(wchar_t)>mem.size())return L"";
    auto str=reinterpret_cast<const wchar_t*>(mem.data()+offset);
    return wmemchr(str,0,(mem.size()-offset)/sizeof(wchar_t))?str:L"";
}
inline void WINAPI onEvent(EVENT_RECORD* rec){
    auto& s=*static_cast<State*>(rec->UserContext);int index=0;
    while(index<3&&!IsEqualGUID(rec->EventHeader.ProviderId,provider[index]))++index;if(index==3)return;
    std::lock_guard<std::mutex> guard(s.lock);if(!acquire(s,rec->EventHeader.ProcessId))return;
    auto& desc=rec->EventHeader.EventDescriptor;
    Event e;e.time=rec->EventHeader.TimeStamp.QuadPart;e.source=(BYTE)index;e.tid=rec->EventHeader.ThreadId;
    e.id=desc.Id;e.version=desc.Version;e.task=desc.Task;e.opcode=desc.Opcode;e.level=desc.Level;e.error=e.level>0&&e.level<=2;
    const auto key=(Tick(index)<<48)|(Tick(e.id)<<32)|(Tick(e.task)<<16)|(Tick(e.opcode)<<8)|e.version;
    auto it=s.schemas.find(key);
    if(it==s.schemas.end()&&s.schemas.size()<256){
        auto& schema=s.schemas[key];ULONG sz=0;
        if(s.info&&s.info(rec,0,nullptr,nullptr,&sz)==ERROR_INSUFFICIENT_BUFFER&&sz>=sizeof(TRACE_EVENT_INFO)&&sz<=65536){
            std::vector<BYTE> mem(sz);auto meta=reinterpret_cast<TRACE_EVENT_INFO*>(mem.data());
            if(s.info(rec,0,nullptr,meta,&sz)==ERROR_SUCCESS){
                schema.first=win::utf8(metadataString(mem,meta->TaskNameOffset)).substr(0,80);
                for(ULONG j=0;j<meta->TopLevelPropertyCount&&j<32&&j<meta->PropertyCount;++j){
                    const auto& p=meta->EventPropertyInfoArray[j];if(p.Flags&PropertyStruct)continue;
                    auto n=metadataString(mem,p.NameOffset);
                    auto t=p.nonStructType.InType;
                    if(keepField(n)&&((t>=inputInt8&&t<=inputUint64)||t==inputHex32||t==inputHex64))schema.second.emplace_back(n);
                }
            }
        }it=s.schemas.find(key);
    }
    if(it!=s.schemas.end()){
        e.name=it->second.first;
        if(e.name.find("Fault")!=std::string::npos||e.name.find("Removed")!=std::string::npos||e.name.find("Tdr")!=std::string::npos)e.error=true;
        for(const auto& name:it->second.second){
            PROPERTY_DATA_DESCRIPTOR d{};d.PropertyName=(ULONGLONG)(ULONG_PTR)name.c_str();d.ArrayIndex=ULONG_MAX;
            ULONG n=0;Tick v=0;
            if(s.propSize&&s.prop&&s.propSize(rec,0,nullptr,1,&d,&n)==0&&n&&n<=sizeof(v)&&s.prop(rec,0,nullptr,1,&d,n,(BYTE*)&v)==0){
                e.fields.emplace_back(win::utf8(name),v);
                if((!_wcsicmp(name.c_str(),L"HRESULT")||!_wcsicmp(name.c_str(),L"m_hr")||!_wcsicmp(name.c_str(),L"result"))&&n==4&&(v&0x80000000ULL))e.error=true;
            }
        }
    }
    ++s.seen;if(s.first.size()<12)s.first.push_back(e);if(e.error&&s.errors.size()<48)s.errors.push_back(e);
    if(s.recent.size()==200){s.recent.pop_front();++s.dropped;}s.recent.push_back(std::move(e));
}
template<class Range> inline void addEvents(json::Writer& w,const char* name,const Range& range){
    w.key(name).beginArray();for(const Event& e:range){
        w.beginObject().kv("t",std::to_string(e.time)).kvInt("tid",e.tid).kv("provider",names[e.source]).kvInt("id",e.id).kvInt("version",e.version)
         .kvInt("opcode",e.opcode).kvInt("task",e.task).kvInt("level",e.level);
        if(!e.name.empty())w.kv("name",e.name);
        for(const auto& f:e.fields)w.kv(f.first,std::to_string(f.second));w.endObject();
    }w.endArray();
}
inline void write(State& s,const char* mode,const char* phase){
    std::lock_guard<std::mutex> g(s.lock);json::Writer w;
    w.beginObject().kvInt("schema",1).kvInt("gamePid",s.pid).kv("processStartFiletime",std::to_string(s.created)).kv("captureStartFiletime",std::to_string(s.start))
     .kv("capturedThroughFiletime",std::to_string(now())).kv("mode",mode).kv("phase",phase).kv("session",result(s.startStatus)).kv("consumer",result(s.openStatus))
     .kvInt("eventsSeen",s.seen).kvInt("tailEventsOverwritten",s.dropped).kvInt("eventsLostByWindows",s.lost).kv("processExited",s.sawExit);
    if(s.sawExit)w.kvInt("exitCode",s.exitCode);
    w.key("providers").beginObject();for(int i=0;i<3;i++)w.kv(names[i],result(s.providerStatus[i]));w.endObject();
    w.key("observedModules").beginArray();for(const auto& m:s.modules)w.str(m);w.endArray();
    addEvents(w,"firstEvents",s.first);addEvents(w,"errorEvents",s.errors);addEvents(w,"events",s.recent);
    w.endObject();win::writeFileAtomic(s.output,w.text());
}
inline int watch(const std::wstring& game,const std::wstring& profile,const wchar_t* readyName,const char* mode,
                 const wchar_t* image=L"GhostOfTsushima.exe",DWORD waitMs=120000,DWORD watchMs=120000){
    State s;s.expected=win::fullPath(win::join(game,image));s.output=win::join(profile,L"gpu-startup-trace.json");
    std::wstring session=L"GoTVR.Startup."+std::to_wstring(GetCurrentProcessId());
    struct Props {EVENT_TRACE_PROPERTIES p{};wchar_t name[128]{};} props;
    props.p.Wnode.BufferSize=sizeof(props);props.p.Wnode.Flags=WNODE_FLAG_TRACED_GUID;props.p.Wnode.ClientContext=2;
    props.p.BufferSize=64;props.p.MinimumBuffers=3;props.p.MaximumBuffers=12;props.p.FlushTimer=1;
    props.p.LogFileMode=EVENT_TRACE_REAL_TIME_MODE;props.p.LoggerNameOffset=offsetof(Props,name);
    TRACEHANDLE controller=0,consumer=INVALID_PROCESSTRACE_HANDLE;std::thread reader;
    HMODULE tdh=LoadLibraryExW(L"tdh.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(tdh){s.info=(InfoFn)GetProcAddress(tdh,"TdhGetEventInformation");s.propSize=(SizeFn)GetProcAddress(tdh,"TdhGetPropertySize");s.prop=(PropertyFn)GetProcAddress(tdh,"TdhGetProperty");}
    s.startStatus=StartTraceW(&controller,session.c_str(),&props.p);
    if(s.startStatus==ERROR_SUCCESS){
        EVENT_TRACE_LOGFILEW log{};log.LoggerName=const_cast<wchar_t*>(session.c_str());log.ProcessTraceMode=PROCESS_TRACE_MODE_REAL_TIME|PROCESS_TRACE_MODE_EVENT_RECORD;
        log.EventRecordCallback=onEvent;log.Context=&s;consumer=OpenTraceW(&log);
        s.openStatus=consumer==INVALID_PROCESSTRACE_HANDLE?GetLastError():ERROR_SUCCESS;
        if(s.openStatus==ERROR_SUCCESS){
            reader=std::thread([&]{ProcessTrace(&consumer,1,nullptr,nullptr);});
            EVENT_FILTER_DESCRIPTOR filter{};filter.Type=executableFilter;filter.Ptr=(ULONGLONG)(ULONG_PTR)image;filter.Size=(ULONG)((wcslen(image)+1)*sizeof(wchar_t));
            ENABLE_TRACE_PARAMETERS params{};params.Version=ENABLE_TRACE_PARAMETERS_VERSION_2;params.EnableFilterDesc=&filter;params.FilterDescCount=1;
            const ULONGLONG keywords[]={0x502,0x6,0x408100}; // API/journal/device, present/journal, scheduler/status/diagnostics
            for(int i=0;i<3;i++)s.providerStatus[i]=EnableTraceEx2(controller,&provider[i],EVENT_CONTROL_CODE_ENABLE_PROVIDER,TRACE_LEVEL_INFORMATION,keywords[i],0,500,&params);
        }
    }
    write(s,mode,"armed");
    if(HANDLE h=OpenEventW(EVENT_MODIFY_STATE,FALSE,readyName)){SetEvent(h);CloseHandle(h);}
    ULONGLONG launched=0,lastSeen=0,lastSnap=0,lastWrite=0;const auto start=GetTickCount64();
    for(;;){const auto t=GetTickCount64();
        {std::lock_guard<std::mutex> g(s.lock);if(!s.process)discover(s);
         if(s.process){
            if(!launched)launched=t;
            if(!s.sawExit&&WaitForSingleObject(s.process,0)==WAIT_OBJECT_0){s.sawExit=true;GetExitCodeProcess(s.process,&s.exitCode);lastSeen=t;}
            else if(!s.sawExit&&t-lastSnap>=500){moduleSnapshot(s);lastSnap=t;}
            if((s.sawExit&&t-lastSeen>=1200)||t-launched>=watchMs)break;
         }else if(t-start>=waitMs)break;}
        if(t-lastWrite>=1000){write(s,mode,"recording");lastWrite=t;}Sleep(70);
    }
    if(controller&&s.startStatus==ERROR_SUCCESS){ControlTraceW(controller,session.c_str(),&props.p,EVENT_TRACE_CONTROL_STOP);s.lost=props.p.EventsLost;}
    if(reader.joinable())reader.join();if(consumer!=INVALID_PROCESSTRACE_HANDLE)CloseTrace(consumer);
    write(s,mode,s.sawExit?"process exited":s.pid?"startup window completed":"game process not observed");
    if(s.process)CloseHandle(s.process);if(tdh)FreeLibrary(tdh);return 0;
}
inline bool previousLoss(const std::wstring& path) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};FILETIME modified{};const Tick today=now();
    if(!GetFileSizeEx(h,&size)||!GetFileTime(h,nullptr,nullptr,&modified)||today<ticks(modified)||today-ticks(modified)>7ULL*86400*10000000){
        CloseHandle(h);return false;
    }
    DWORD bytes=(DWORD)std::min<LONGLONG>(size.QuadPart,128*1024);LARGE_INTEGER offset{};offset.QuadPart=size.QuadPart-bytes;
    std::string tail(bytes,'\0');DWORD used=0;
    bool read=SetFilePointerEx(h,offset,nullptr,FILE_BEGIN)&&ReadFile(h,tail.data(),bytes,&used,nullptr);
    CloseHandle(h);if(!read)return false;tail.resize(used);
    auto loss=tail.rfind("[D3D] ERROR! Device removed detected (0x");
    auto boot=tail.rfind("[Startup] Build:");auto good=tail.rfind("[Render] Working set:");
    return loss!=tail.npos&&(boot==tail.npos||boot<loss)&&(good==tail.npos||good<loss);
}
inline void launchWatcher(const std::wstring& game,const std::wstring& profile,bool flat){
    wchar_t exe[32768]{};if(!GetModuleFileNameW(nullptr,exe,_countof(exe)))return;
    auto nonce=std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64());
    std::wstring name=L"Local\\GoTVR.TraceReady."+nonce;
    HANDLE ready=CreateEventW(nullptr,TRUE,FALSE,name.c_str());if(!ready)return;
    std::wstring cmd=L"\""+std::wstring(exe)+L"\" --gpu-startup-trace \""+game+L"\" \""+profile+L"\" \""+name+L"\" "+(flat?L"flat":L"vr");
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION child{};
    if(CreateProcessW(exe,cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&child)){
        CloseHandle(child.hThread);HANDLE handles[]={ready,child.hProcess};WaitForMultipleObjects(2,handles,FALSE,3000);CloseHandle(child.hProcess);
    }CloseHandle(ready);
}
}