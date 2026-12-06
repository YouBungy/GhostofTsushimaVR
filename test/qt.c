#include "test_game_image.h"

typedef int (*QuickTest)(const wchar_t *, const wchar_t *);
int main(int argc, char **argv) {
    wchar_t game[32768], tests[16384];
    if (argc != 3 || !MultiByteToWideChar(CP_UTF8, 0, argv[2], -1, game, 32768) ||
        !MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, tests, 16384)) {
        fprintf(stderr, "usage: qt.exe tests game-executable-path\n");
        return 2;
    }
    if (!select_test_game_image(game)) return 3;
    HMODULE dll = LoadLibraryA("gotvr_selftest.dll");
    if (!dll) return 9;
    QuickTest quick = (QuickTest)GetProcAddress(dll, "GoTVR_QuickTest");
    if (!quick) return 8;
    int result = quick(game, tests);
    printf("quicktest=%d\n", result);
    return result;
}
