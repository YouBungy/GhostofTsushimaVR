// Join the launcher's bounded trace and the game's first-fault witness to one launch.
#pragma once
#include "report_incident.h"

namespace report_launch_fault {
using namespace report_incident;
struct Attachment {std::string body,status,association;};
struct Evidence {Attachment fault,trace;std::string index;DWORD faultPid=0;Time processStart=0,faultTime=0;};

inline std::string readLocal(const std::wstring& file,DWORD cap,std::string& body,Time& modifiedAt){
    HANDLE h=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    if(h==INVALID_HANDLE_VALUE){const DWORD e=GetLastError();return e==ERROR_FILE_NOT_FOUND||e==ERROR_PATH_NOT_FOUND?"not_present":e==ERROR_ACCESS_DENIED?"access_denied":"unreadable";}
    BY_HANDLE_FILE_INFORMATION a{},b{};DWORD n=0;std::string status;
    if(!GetFileInformationByHandle(h,&a)||(a.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)))status="unavailable_or_nonregular";
    else if(a.nFileSizeHigh||a.nFileSizeLow>cap)status="above_size_bound";
    else{
        body.assign(a.nFileSizeLow,'\0');
        if(!ReadFile(h,body.data(),a.nFileSizeLow,&n,nullptr)||n!=a.nFileSizeLow||!GetFileInformationByHandle(h,&b)||
           b.nFileSizeHigh!=a.nFileSizeHigh||b.nFileSizeLow!=a.nFileSizeLow||ticks(a.ftLastWriteTime)!=ticks(b.ftLastWriteTime))status="changed_during_read";
        else modifiedAt=ticks(b.ftLastWriteTime);
    }
    CloseHandle(h);if(!status.empty())body.clear();return status;
}
inline Time word(std::string_view line,const char* prefix){
    const auto pos=line.find(prefix);if(pos==line.npos)return 0;
    const auto a=pos+std::char_traits<char>::length(prefix),end=line.find_first_of(" \r\n\t",a);
    return number(line.substr(a,end==line.npos?line.npos:end-a));
}
inline DWORD modProcess(const std::string& log){
    auto p=log.rfind("pid=");
    while(p!=log.npos){
        const auto e=log.find(' ',p);
        if(e!=log.npos&&!log.compare(e,5," exe=")){
            const auto pid=number(std::string_view(log).substr(p+4,e-p-4));return pid&&pid<=MAXDWORD?DWORD(pid):0;
        }
        p=p?log.rfind("pid=",p-1):log.npos;
    }return 0;
}
inline bool within(Time t,Time low,Time high,Time slack){
    return t&&low&&high>=low&&(t>=low||low-t<=slack)&&(t<=high||t-high<=slack);
}
inline DWORD jsonPid(const json::Value& v){
    auto p=v.get("gamePid");if(!p||p->type!=json::Value::Number||!(p->n>0&&p->n<=MAXDWORD))return 0;
    const auto id=DWORD(p->n);return id==p->n?id:0;
}
inline Evidence collect(const std::wstring& dir,const Incident& native,const std::string& mod,Time modTime,Time nativeWrite,Time now){
    Evidence e;Time faultWrite=0,traceWrite=0;
    std::string captureSession,capturePhase;
    auto& f=e.fault;auto& s=e.trace;
    f.status=readLocal(win::join(dir,L"gpu-first-fault.log"),64*1024,f.body,faultWrite);
    Time faultAt=0;
    if(f.status.empty()){
        const auto header=std::string_view(f.body).substr(0,f.body.find('\n'));
        const auto pid=word(header," pid="),at=word(header," utc_filetime="),start=word(header," gameStartFiletime=");
        if(header.substr(0,24)!="GOTVR_GPU_FIRST_FAULT v1"||!pid||pid>MAXDWORD||!at||!faultWrite||at>now+5*second||at>faultWrite+5*second||(start&&start>at))f.status="invalid_header";
        else if(native.time){
            if((native.pid&&native.pid!=pid)||distance(native.time,at)>120*second)f.status="different_incident";
            else {f.status="included";f.association=native.pid?"game PID and native failure time":"native failure time; PID not independently confirmed";}
        }else if(modProcess(mod)==pid&&mod.find("CRASH (first chance")!=mod.npos&&modTime&&distance(modTime,at)<=120*second&&
                  (!nativeWrite||nativeWrite<=at+120*second)){
            f.status="included";f.association="same game PID and terminal log time; no native device reason line";
        }else f.status="no_matching_incident";
        if(f.status=="included"){e.faultPid=DWORD(pid);e.processStart=start;e.faultTime=faultAt=at;}
    }
    s.status=readLocal(win::join(dir,L"gpu-startup-trace.json"),384*1024,s.body,traceWrite);
    if(s.status.empty()){
        json::Value v;
        if(!json::parse(s.body,v)||!v.get("schema")||v.get("schema")->type!=json::Value::Number||v.get("schema")->n!=1)s.status="invalid_schema";
        else {
            auto session=v.str("session"),phase=v.str("phase");
            if(session=="enabled"||session=="access denied"||session=="unavailable"||
               (session.rfind("error ",0)==0&&number(std::string_view(session).substr(6))))captureSession=session;
            for(auto name:{"armed","recording","process exited","startup window completed","game process not observed"})
                if(phase==name)capturePhase=phase;
            const auto pid=jsonPid(v),expected=native.pid?native.pid:e.faultPid;
            const Time start=number(v.str("processStartFiletime")),capture=number(v.str("captureStartFiletime")),end=number(v.str("capturedThroughFiletime"));
            const Time failureAt=native.time?native.time:faultAt;
            if(!capture||end<capture||end>now+5*second||traceWrite+5*second<end||
               (start&&start>end+5*second)||(pid&&start&&e.processStart&&e.processStart!=start))s.status="invalid_or_different_process_generation";
            else if(pid&&expected&&pid!=expected)s.status="different_process";
            else if(failureAt){
                const auto slack=pid&&expected?120*second:5*second;
                if(!within(failureAt,capture,end,slack)||(start&&start>failureAt+second))s.status="different_incident";
                else {s.status="included";s.association=pid&&expected?(start&&e.processStart?"exact game PID and creation time; native fault window":"matching game PID and fault window"):"capture time only; game PID unverified";}
            }else if((modTime||nativeWrite)&&!within(std::max(modTime,nativeWrite),capture,end,120*second))s.status="different_launch";
            else if(distance(now,end)>24*3600*second)s.status="stale_unmatched_trace";
            else {s.status="included";s.association="latest launch attempt; no independently confirmed native device fault";}
            if(s.status=="included"&&f.status=="no_matching_incident"&&start&&pid){
                const auto h=std::string_view(f.body).substr(0,f.body.find('\n'));
                const auto at=word(h," utc_filetime=");
                if(word(h," pid=")==pid&&word(h," gameStartFiletime=")==start&&within(at,capture,end,5*second)){
                    f.status="included";f.association="same game PID and creation time as launcher capture";
                    s.association="exact game PID and creation time of the first graphics fault";
                    e.faultPid=pid;e.processStart=start;e.faultTime=at;
                }
            }
        }
        if(s.status!="included")s.body.clear();
    }
    if(f.status!="included")f.body.clear();
    json::Writer j;j.beginObject().kvInt("schema",1);
    for(const auto& item:{std::make_pair("nativeFirstFault",&f),std::make_pair("startupTrace",&s)}){
        j.key(item.first).beginObject().kv("status",item.second->status);
        if(!item.second->association.empty())j.kv("association",item.second->association);
        if(item.second==&s){
            if(!captureSession.empty())j.kv("captureServiceStatus",captureSession);
            if(!capturePhase.empty())j.kv("capturePhase",capturePhase);
        }
        j.endObject();
    }
    e.index=j.endObject().text();return e;
}
}
