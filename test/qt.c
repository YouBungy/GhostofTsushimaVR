#include <windows.h>
#include <stdio.h>
typedef int (*QT)(const wchar_t*, const wchar_t*);
int main(int c, char**v){ HMODULE h=LoadLibraryA("gotvr_selftest.dll"); if(!h){printf("load fail %lu\n",GetLastError());return 9;}
 QT f=(QT)GetProcAddress(h,"GoTVR_QuickTest"); if(!f){printf("no GoTVR_QuickTest\n");return 8;}
 static wchar_t n[16384]=L""; if(c>1) MultiByteToWideChar(CP_UTF8,0,v[1],-1,n,16384);
 if(c<3){fprintf(stderr,"usage: qt.exe tests game-executable-path\n");return 2;}
 wchar_t game[32768]; if(!MultiByteToWideChar(CP_UTF8,0,v[2],-1,game,32768))return 3;
 int r=f(game, n); printf("quicktest=%d\n",r); return r; }
