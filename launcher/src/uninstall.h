#pragma once
#include "services.h"
#include <set>

// Uninstall is explicit and local. Remove the active installation by archiving
// its owned paths outside the game, preserving captures/settings/backups. Never
// recurse over the game directory, Steam, another mod, or a VR runtime.
namespace uninstall {
struct Entry {std::wstring path,label;bool directory=false;std::string sha;};
struct Plan {std::wstring game,self,state,archive;std::vector<Entry> entries;std::string revision;};
inline std::wstring lower(std::wstring s){for(auto&c:s)c=towlower(c);return s;}
inline bool inside(const std::wstring&child,const std::wstring&parent){
    const auto c=lower(win::fullPath(child)),p=lower(win::fullPath(parent));
    return c.size()>p.size()&&c.compare(0,p.size(),p)==0&&c[p.size()]==L'\\';
}
inline bool nameLink(const std::wstring&path){
    HANDLE h=CreateFileW(path.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    if(h==INVALID_HANDLE_VALUE)return true;
    FILE_ATTRIBUTE_TAG_INFO tag{};const bool ok=GetFileInformationByHandleEx(h,FileAttributeTagInfo,&tag,sizeof tag)!=0;
    CloseHandle(h);return !ok||((tag.FileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&(tag.ReparseTag&0x20000000u));
}
inline bool plainPath(const std::wstring&path){
    auto p=win::fullPath(path);if(p.size()<4||p[1]!=L':')return false;
    for(;p.size()>3;p=win::parent(p)){
        const DWORD a=GetFileAttributesW(p.c_str());
        // Cloud placeholders (OneDrive) are not path redirections. Refuse
        // name-surrogate reparse tags such as junctions and symbolic links.
        if(a!=INVALID_FILE_ATTRIBUTES&&nameLink(p))return false;
    }
    return true;
}
inline bool plainTree(const std::wstring&path){
    if(!plainPath(path))return false;
    if(!win::isDir(path))return true;
    WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW(win::join(path,L"*").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
    bool ok=true;do{
        const std::wstring n=fd.cFileName;if(n==L"."||n==L"..")continue;
        if(((fd.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)&&nameLink(win::join(path,n)))||
           ((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)&&!plainTree(win::join(path,n)))){ok=false;break;}
    }while(FindNextFileW(h,&fd));FindClose(h);return ok;
}
inline bool containsWide(const std::string&bytes,const wchar_t*text){
    return bytes.find(std::string((const char*)text,wcslen(text)*sizeof(wchar_t)))!=std::string::npos;
}
inline bool ownedDll(const std::wstring&path){
    std::string b;return win::readFile(path,b)&&b.size()>2&&b.substr(0,2)=="MZ"&&
        containsWide(b,L"GoTVRHost.exe")&&(containsWide(b,L"\\GoTVR")||containsWide(b,L"gotvr.ini"));
}
inline bool ownedEarlyLoader(const std::wstring&path){
    std::string b;return win::readFile(path,b)&&b.size()>2&&b.substr(0,2)=="MZ"&&containsWide(b,L"GoTVR early loader for GoTVRHost.exe");
}
inline bool ownedLauncher(const std::wstring&path){
    std::string b;return win::readFile(path,b)&&b.size()>2&&b.substr(0,2)=="MZ"&&containsWide(b,L"GoTVRLauncherWindow");
}
inline bool ownedProfile(const std::wstring&path){
    std::string b;return win::readFile(win::join(path,L"GoTVRHost.exe"),b)&&b.size()>2&&b.substr(0,2)=="MZ"&&b.find("GoTVRHost")!=std::string::npos;
}
inline std::string fingerprint(const Plan&p){
    std::string s=win::utf8(p.game)+"\n"+win::utf8(p.self);
    for(const auto&e:p.entries)s+="\n"+win::utf8(e.path)+"\n"+e.sha;
    return win::sha256(s);
}
inline bool prepare(const std::wstring&game,const std::wstring&self,const std::wstring&state,
                    const std::wstring&archiveRoot,Plan&p,svc::Error&err){
    p={};p.game=win::fullPath(game);p.self=win::fullPath(self);p.state=win::fullPath(state);
    if(!svc::isGameDir(p.game)||!plainPath(p.game)||!plainPath(p.self)||!ownedLauncher(p.self)){
        err={"invalid","The selected game or launcher could not be verified. Nothing was removed."};return false;
    }
    if(svc::gameRunning()){err={"running","Close the game and VR host before uninstalling."};return false;}
    p.archive=win::join(win::fullPath(archiveRoot),win::stamp()+L"-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    if(!plainPath(p.archive)||inside(p.archive,p.game)||inside(p.archive,p.state)||inside(p.archive,win::parent(p.self))){
        err={"path","Choose a backup location outside the installation."};return false;
    }
    std::set<std::wstring> seen;
    auto add=[&](const std::wstring&path,const std::wstring&label){
        if(!win::isFile(path)&&!win::isDir(path))return true;
        const auto key=lower(win::fullPath(path));if(!seen.insert(key).second)return true;
        for(const auto&e:p.entries)if(e.directory&&inside(path,e.path))return true;
        if(!plainTree(path)){err={"link","An installation folder contains a linked path. Nothing was removed."};return false;}
        Entry e{win::fullPath(path),label,win::isDir(path),{}};
        if(!e.directory){e.sha=win::sha256File(path);if(e.sha.empty()){err={"read","An installation file cannot be read. Nothing was removed."};return false;}}
        if(e.directory)p.entries.erase(std::remove_if(p.entries.begin(),p.entries.end(),[&](const Entry&old){return inside(old.path,e.path);}),p.entries.end());
        p.entries.push_back(e);return true;
    };
    const auto dll=win::join(p.game,L"xinput1_4.dll");
    if(win::isFile(dll)&&!ownedDll(dll)){err={"foreign","xinput1_4.dll belongs to another mod or cannot be identified. It has not been removed."};return false;}
    if(!add(dll,L"game\\xinput1_4.dll"))return false;
    // HID.DLL is GoTVR's only when it is the early loader; another program's copy stays.
    const auto loader=win::join(p.game,L"HID.DLL");
    if(ownedEarlyLoader(loader)&&!add(loader,L"game\\HID.DLL"))return false;
    for(const auto name:{L"GoTVR",L"GoTVR-vr-test",L"GoTVR-observer"}){
        const auto folder=win::join(p.game,name);
        if(ownedProfile(folder)&&!add(folder,std::wstring(L"game\\")+name))return false;
    }
    const auto installedLauncher=win::join(p.game,L"GoTVRLauncher.exe");
    if(ownedLauncher(installedLauncher)&&!add(installedLauncher,L"game\\GoTVRLauncher.exe"))return false;
    if(!add(p.self,L"launcher\\GoTVRLauncher.exe"))return false;
    if(!add(p.state,L"launcher-state"))return false;
    // The non-embedded distribution has dedicated, known resource paths.
    // Never remove the enclosing folder: it may be the game or Downloads.
    if(win::resDirOverride().empty()){
        const auto root=win::parent(p.self);
        for(const auto name:{L"ui\\launcher",L"ui\\fonts",L"payload",L"cheeky-afw",L"mod-licenses",L"WebView2Loader.dll",L"WebView2-LICENSE.txt",L"miniz-LICENSE.txt",L"OpenXR-LICENSE.txt"})
            if(!add(win::join(root,name),std::wstring(L"launcher-files\\")+name))return false;
    }
    p.revision=fingerprint(p);return true;
}
inline std::string preview(const Plan&p){
    json::Writer w;w.beginObject().kv("revision",p.revision).kv("backupDir",win::utf8(p.archive)).key("paths").beginArray();
    for(const auto&e:p.entries)w.str(win::utf8(e.path));
    return w.endArray().endObject().text();
}
inline std::wstring psQuote(const std::wstring&s){std::wstring out=L"'";for(auto c:s){out+=c;if(c==L'\'')out+=c;}return out+L"'";}
inline std::wstring script(const Plan&p,DWORD parentPid,bool showResult){
    std::wstring s=LR"PS($ErrorActionPreference='Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class GoTVRUninstallPaths {
  [StructLayout(LayoutKind.Sequential)] struct Tag { public uint Attributes,ReparseTag; }
  [DllImport("kernel32.dll",CharSet=CharSet.Unicode,SetLastError=true)] static extern IntPtr CreateFile(string p,uint access,uint share,IntPtr security,uint disposition,uint flags,IntPtr template);
  [DllImport("kernel32.dll",SetLastError=true)] static extern bool GetFileInformationByHandleEx(IntPtr h,int kind,out Tag tag,uint bytes);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  public static bool IsRedirect(string path) {
    var h=CreateFile(path,0,7,IntPtr.Zero,3,0x02200000,IntPtr.Zero);
    if(h==new IntPtr(-1))return true;
    Tag t;bool ok=GetFileInformationByHandleEx(h,9,out t,8);CloseHandle(h);
    return !ok||((t.Attributes&0x400)!=0&&(t.ReparseTag&0x20000000)!=0);
  }
}
'@
function Check-Plain([string]$path) {
  $check=[IO.Path]::GetFullPath($path)
  while($check.Length -gt 3) {
    if(Test-Path -LiteralPath $check) {
      if([GoTVRUninstallPaths]::IsRedirect($check)){throw ('A linked path appeared: '+$check)}
    }
    $check=[IO.Path]::GetDirectoryName($check)
  }
}
function Check-Tree([string]$path) {
  Check-Plain $path
  if(Test-Path -LiteralPath $path -PathType Container) {
    foreach($item in Get-ChildItem -LiteralPath $path -Force) {
      if([GoTVRUninstallPaths]::IsRedirect($item.FullName)){throw ('A linked path appeared: '+$item.FullName)}
      if($item.PSIsContainer){Check-Tree $item.FullName}
    }
  }
}
function File-Sha([string]$path) {
  $stream=[IO.File]::OpenRead($path);$hash=[Security.Cryptography.SHA256]::Create()
  try { return [BitConverter]::ToString($hash.ComputeHash($stream)).Replace('-','').ToLowerInvariant() }
  finally { $stream.Dispose();$hash.Dispose() }
}
function Move-Owned([string]$source,[string]$target) {
  Check-Plain $source; Check-Plain $target
  if(Test-Path -LiteralPath $target){throw 'Backup destination already exists.'}
  [void][IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target))
  if(Test-Path -LiteralPath $source -PathType Container) {
    [void][IO.Directory]::CreateDirectory($target)
    foreach($item in Get-ChildItem -LiteralPath $source -Force){Move-Owned $item.FullName ([IO.Path]::Combine($target,$item.Name))}
    [IO.Directory]::Delete($source,$false)
  } else {
    # Literal paths, one shell, no wildcards or recursive deletion. Windows
    # handles cross-volume file moves. Allow WebView2 time to release files.
    for($attempt=0;;$attempt++) {
      try { Move-Item -LiteralPath $source -Destination $target -ErrorAction Stop; break }
      catch { if($attempt -ge 19 -or (Test-Path -LiteralPath $target)){throw}; Start-Sleep -Milliseconds 250 }
    }
    if((Test-Path -LiteralPath $source) -or !(Test-Path -LiteralPath $target)){throw 'A file could not be archived.'}
  }
}
)PS";
    s+=L"$backup="+psQuote(p.archive)+L"\n$entries=@(\n";
    for(const auto&e:p.entries)s+=L"@{source="+psQuote(e.path)+L";target="+psQuote(win::join(p.archive,e.label))+L";sha="+psQuote(win::wide(e.sha))+L"}\n";
    s+=L")\n$ok=$false\ntry {\n";
    if(parentPid)s+=L"$parent=Get-Process -Id "+std::to_wstring(parentPid)+L" -ErrorAction SilentlyContinue\nif($parent -and !$parent.WaitForExit(60000)){throw 'Launcher did not close; nothing removed.'}\n";
    s+=LR"PS(if(Get-Process -Name GhostOfTsushima,GoTVRHost -ErrorAction SilentlyContinue){throw 'The game or VR host is running; nothing removed.'}
Check-Plain $backup
foreach($entry in $entries){
  Check-Tree $entry.source
  if($entry.sha -and (File-Sha $entry.source) -ne $entry.sha){throw 'An installation file changed; nothing removed.'}
}
[void][IO.Directory]::CreateDirectory($backup)
foreach($entry in $entries){Move-Owned $entry.source $entry.target}
$ok=$true
$result='GoTVR and this launcher have been uninstalled. Game files, saves, other mods, VR runtimes and WebView2 were left alone. Settings, logs and backups are preserved in: '+$backup
} catch { $result='Uninstall stopped: '+$_.Exception.Message+' Any files already moved are preserved in: '+$backup }
[void][IO.Directory]::CreateDirectory($backup)
[IO.File]::WriteAllText([IO.Path]::Combine($backup,'RESULT.txt'),$result)
)PS";
    if(showResult)s+=LR"PS(Add-Type -AssemblyName System.Windows.Forms
[void][System.Windows.Forms.MessageBox]::Show($result,'GoTVR uninstall')
)PS";
    s+=L"if($ok){exit 0}else{exit 1}\n";return s;
}
inline bool start(const Plan&p,svc::Error&err){
    if(svc::gameRunning()){err={"running","Close the game and VR host before uninstalling."};return false;}
    for(const auto&e:p.entries)if(!plainTree(e.path)||(!e.directory&&win::sha256File(e.path)!=e.sha)){
        err={"changed","Installation files changed. Review the uninstall list again."};return false;
    }
    // Powershell's system interpreter waits for this process to exit, then
    // removes its files. No temporary executable, reboot registration or
    // shared runtime uninstall is needed. Script contains only quoted paths.
    const auto source=script(p,GetCurrentProcessId(),true);
    if(!win::makeDirs(p.archive)){err={"io","The uninstall backup folder cannot be created."};return false;}
    const auto path=win::join(p.archive,L"uninstall.ps1");
    const std::string bytes("\xff\xfe",2);
    if(!win::writeFileAtomic(path,bytes+std::string((const char*)source.data(),source.size()*sizeof(wchar_t)))){
        err={"io","The uninstall helper cannot be prepared."};return false;
    }
    wchar_t system[MAX_PATH]{};if(!GetSystemDirectoryW(system,MAX_PATH)){err={"io","Windows PowerShell cannot be located."};return false;}
    const auto powershell=win::join(system,L"WindowsPowerShell\\v1.0\\powershell.exe");
    std::wstring command=L"\""+powershell+L"\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \""+path+L"\"";
    STARTUPINFOW si{};si.cb=sizeof(si);si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_HIDE;PROCESS_INFORMATION pi{};
    if(!CreateProcessW(powershell.c_str(),command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,p.archive.c_str(),&si,&pi)){
        err={"io","The uninstall helper could not start. Nothing has been removed."};return false;
    }
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return true;
}
}
