// Real uninstall worker against a private fake installation, never the game.
#include "../src/uninstall.h"
#include <cassert>
#include <cstdio>
static void put(const std::wstring&p,const std::string&bytes){assert(win::makeDirs(win::parent(p)));assert(win::writeFileAtomic(p,bytes));}
static std::string wideBytes(const wchar_t*p){return std::string((const char*)p,wcslen(p)*2);}
int wmain(int argc,wchar_t **argv){
    if(argc==2&&!wcscmp(argv[1],L"--wait-fixture")){Sleep(2000);return 0;}
    const auto root=win::join(win::exeDir(),L"uninstall-fixture-' [literal] $x; & "+std::to_wstring(GetTickCount64()));
    // Optional writable base on another drive exercises E:-game to C:-backup
    // moves. Always create a new private child, never use the supplied base itself.
    const auto game=argc==2?win::join(win::fullPath(argv[1]),L"gotvr-uninstall-fixture-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())):win::join(root,L"game");
    assert(!win::isDir(game));
    const auto self=win::join(root,L"launcher\\GoTVRLauncher.exe"),state=win::join(root,L"state");
    const std::string dll="MZGoTVR"+wideBytes(L"GoTVRHost.exe")+wideBytes(L"\\GoTVR");
    put(win::join(game,L"GhostOfTsushima.exe"),"fake game - must remain");
    put(win::join(game,L"xinput1_4.dll"),dll);
    put(win::join(game,L"GoTVR\\GoTVRHost.exe"),"MZGoTVRHost");
    put(win::join(game,L"GoTVR-vr-test\\GoTVRHost.exe"),"MZGoTVRHost");
    put(win::join(game,L"GoTVR\\gotvr.ini"),"calibration must survive");
    put(win::join(game,L"GoTVR\\capture [1].jpg"),"capture must survive");
    put(win::join(game,L"GoTVR\\backups\\old.ini"),"backup must survive");
    put(win::join(game,L"other-mod.dll"),"other mod");put(win::join(game,L"save.sav"),"save");
    put(win::join(game,L"CheekyFoveatedDLSS\\CheekyFoveatedDLSSHost.dll"),"independent companion");
    wchar_t ownExe[32768]{};assert(GetModuleFileNameW(nullptr,ownExe,32768));
    assert(win::makeDirs(win::parent(self)));assert(CopyFileW(ownExe,self.c_str(),TRUE));
    put(win::join(state,L"launcher.json"),"state");
    win::resDirOverride()=win::join(state,L"package");
    svc::Error err;uninstall::Plan p;
    assert(uninstall::prepare(game,self,state,win::join(root,L"archives"),p,err));
    assert(p.entries.size()==5&&!p.revision.empty());
    assert(win::isFile(self)&&win::isFile(win::join(game,L"xinput1_4.dll"))); // preview is read-only
    const auto rev=p.revision;
    put(win::join(game,L"xinput1_4.dll"),"MZanother mod");
    uninstall::Plan refused;assert(!uninstall::prepare(game,self,state,win::join(root,L"archives"),refused,err));
    assert(!uninstall::start(p,err)); // confirmation cannot remove a changed file
    assert(win::isFile(self));put(win::join(game,L"xinput1_4.dll"),dll);
    assert(!uninstall::prepare(game,self,state,win::join(game,L"backup"),refused,err));
    // Reparse points are not traversed. A symbolic link is available on developer
    // machines; the positive/refusal check runs whenever Windows permits it.
    const auto link=win::join(game,L"GoTVR\\outside");
    if(CreateSymbolicLinkW(link.c_str(),win::join(root,L"launcher").c_str(),SYMBOLIC_LINK_FLAG_DIRECTORY|2)){
        assert(!uninstall::prepare(game,self,state,win::join(root,L"archives"),refused,err));
        assert(RemoveDirectoryW(link.c_str()));
        std::puts("uninstall: linked-folder refusal exercised");
    }else std::puts("uninstall: symbolic-link creation unavailable; linked-folder fixture skipped");
    std::wstring victimCommand=L"\""+self+L"\" --wait-fixture";
    STARTUPINFOW victimSi{};victimSi.cb=sizeof victimSi;PROCESS_INFORMATION victim{};
    assert(CreateProcessW(self.c_str(),victimCommand.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,root.c_str(),&victimSi,&victim));
    const auto worker=win::join(root,L"worker.ps1");auto text=uninstall::script(p,victim.dwProcessId,false);
    put(worker,std::string("\xff\xfe",2)+std::string((const char*)text.data(),text.size()*2));
    wchar_t system[MAX_PATH];assert(GetSystemDirectoryW(system,MAX_PATH));
    const auto ps=win::join(system,L"WindowsPowerShell\\v1.0\\powershell.exe");
    std::wstring command=L"\""+ps+L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \""+worker+L"\"";
    STARTUPINFOW si{};si.cb=sizeof si;PROCESS_INFORMATION pi{};
    assert(CreateProcessW(ps.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,root.c_str(),&si,&pi));
    assert(WaitForSingleObject(pi.hProcess,60000)==WAIT_OBJECT_0);DWORD result=99;assert(GetExitCodeProcess(pi.hProcess,&result));
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    assert(WaitForSingleObject(victim.hProcess,0)==WAIT_OBJECT_0);CloseHandle(victim.hThread);CloseHandle(victim.hProcess);
    if(result){std::string e;win::readFile(win::join(p.archive,L"RESULT.txt"),e);std::fprintf(stderr,"%s\n",e.c_str());}assert(result==0);
    assert(!win::isFile(self)&&!win::isFile(win::join(game,L"xinput1_4.dll"))&&!win::isDir(win::join(game,L"GoTVR"))&&!win::isDir(state));
    for(const auto name:{L"GhostOfTsushima.exe",L"other-mod.dll",L"save.sav",L"CheekyFoveatedDLSS\\CheekyFoveatedDLSSHost.dll"})assert(win::isFile(win::join(game,name)));
    for(const auto name:{L"game\\GoTVR\\gotvr.ini",L"game\\GoTVR\\capture [1].jpg",L"game\\GoTVR\\backups\\old.ini",L"launcher\\GoTVRLauncher.exe",L"launcher-state\\launcher.json",L"RESULT.txt"})assert(win::isFile(win::join(p.archive,name)));
    std::string kept;assert(win::readFile(win::join(p.archive,L"game\\GoTVR\\gotvr.ini"),kept)&&kept=="calibration must survive");
    std::puts("uninstall: real worker waited for running fixture launcher and removed it, preserved game/saves/other mods/calibration/captures/backups, literal path/reparse/foreign-DLL/stale-preview guards PASS");
}
