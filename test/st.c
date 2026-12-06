#include "test_game_image.h"
typedef int (*ST)(const wchar_t*);
int main(int argc, char **argv) {
    wchar_t game[32768];
    if (argc != 2 || !MultiByteToWideChar(CP_UTF8, 0, argv[1], -1, game, 32768) ||
        !select_test_game_image(game)) {
        fprintf(stderr, "usage: st.exe game-executable-path\n");
        return 2;
    }
    HMODULE dll = LoadLibraryA("gotvr_selftest.dll");
    if (!dll) return 9;
    ST test = (ST)GetProcAddress(dll, "GoTVR_SelfTest");
    if (!test) return 8;
    int result = test(game);
    printf("selftest=%d\n", result);
    return result;
}
