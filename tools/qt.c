#include <windows.h>
#include <stdio.h>
typedef int (*QT)(const wchar_t*, const wchar_t*);
int main(int c, char**v){ HMODULE h=LoadLibraryA("gotvr_selftest.dll"); if(!h){printf("load fail %lu\n",GetLastError());return 9;}
 QT f=(QT)GetProcAddress(h,"GoTVR_QuickTest"); if(!f){printf("no GoTVR_QuickTest\n");return 8;}
 wchar_t n[512]=L""; if(c>1) MultiByteToWideChar(CP_UTF8,0,v[1],-1,n,512);
 int r=f(L"Z:\\home\\claude\\got\\bin\\GhostOfTsushima.exe", n); printf("quicktest=%d\n",r); return r; }
