#ifndef GOTVR_TEST_GAME_IMAGE_H
#define GOTVR_TEST_GAME_IMAGE_H
#include <windows.h>
#include <stdio.h>

/* Select test constants before loading the DLL into the fixture process. */
static int select_test_game_image(const wchar_t *file) {
    IMAGE_DOS_HEADER dos;
    IMAGE_FILE_HEADER header;
    DWORD signature;
    FILE *image = _wfopen(file, L"rb");
    if (!image) return 0;
    int valid = fread(&dos, sizeof(dos), 1, image) == 1 &&
        dos.e_magic == IMAGE_DOS_SIGNATURE && dos.e_lfanew > 0 &&
        fseek(image, dos.e_lfanew, SEEK_SET) == 0 &&
        fread(&signature, sizeof(signature), 1, image) == 1 && signature == IMAGE_NT_SIGNATURE &&
        fread(&header, sizeof(header), 1, image) == 1;
    fclose(image);
    if (!valid) return 0;
    wchar_t stamp[16];
    swprintf(stamp, 16, L"%lu", (unsigned long)header.TimeDateStamp);
    return SetEnvironmentVariableW(L"GOTVR_TEST_IMAGE_STAMP", stamp) != 0;
}
#endif
