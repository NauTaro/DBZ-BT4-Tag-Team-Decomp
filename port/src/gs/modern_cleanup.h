/* Retire only a known legacy or identical pack after verifying its replacement. */
#ifndef BT4_MODERN_CLEANUP_H
#define BT4_MODERN_CLEANUP_H
#define BT4_MODERN_LEGACY_SHA "70c5c23db0e2bca16fbbb0d2b5cb383fb7ec6b8a0596b47b6c3a4e214d556cff"
#define BT4_MODERN_SHA "0f748c4f1ebc9ab391aa257e674bf44dabb8a1c3480ee4dd697b241b0c652722"
#define BT4_MODERN_NAME "Modern-0f748c4f1ebc9ab3.zip"
#ifdef _WIN32
#include <windows.h>
#include <stdint.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "update_sign.h"

static int modern_regular(HANDLE file, int directory) {
    BY_HANDLE_FILE_INFORMATION info;
    return file != INVALID_HANDLE_VALUE && GetFileInformationByHandle(file, &info) &&
        !(info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) &&
        !!(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == directory;
}

static int modern_verified(HANDLE file, const uint8_t expected[32]) {
    uint8_t buf[32768], digest[32];
    DWORD got;
    UpdSha256 ctx;
    UpdSha256_Init(&ctx);
    for (;;) {
        if (!ReadFile(file, buf, sizeof(buf), &got, NULL)) return 0;
        if (!got) break;
        UpdSha256_Add(&ctx, buf, got);
    }
    UpdSha256_End(&ctx, digest);
    return memcmp(digest, expected, sizeof(digest)) == 0;
}

/* Hold both files against writes/renames throughout the comparison. Delete
   by handle, never by a path that might have changed since verification. */
static int modern_rewind(HANDLE file) {
#ifdef LAB
    return fseek(file,0,SEEK_SET)==0;
#else
    return SetFilePointer(file,0,NULL,FILE_BEGIN)!=INVALID_SET_FILE_POINTER;
#endif
}
static int modern_prune(const char *root, const char *hex) {
    wchar_t path[1600];
    char utf8[1600];
    uint8_t expected[32],legacy[32];
    HANDLE dir = INVALID_HANDLE_VALUE, old = INVALID_HANDLE_VALUE, live = INVALID_HANDLE_VALUE;
    FILE_DISPOSITION_INFO disposition = {TRUE};
    int removed = 0;
    if (!root || !*root || !Upd_HexBytes(hex, expected, 32)) return 0;
    int n = SDL_snprintf(utf8, sizeof(utf8), "%smodern_renders", root);
    if (n <= 0 || n >= (int)sizeof(utf8) - 64) return 0;
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, path, 1600)) return 0;
    dir = CreateFileW(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
        OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (!modern_regular(dir, 1)) goto done;
    SDL_strlcpy(utf8+n, "/Modern.zip", sizeof(utf8)-n);
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, path, 1600)) goto done;
    old = CreateFileW(path, GENERIC_READ | DELETE, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (old == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION) {
        removed = -1;
        goto done;
    }
    if (!modern_regular(old, 0)) goto done;
    SDL_strlcpy(utf8+n, "/" BT4_MODERN_NAME, sizeof(utf8)-n);
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8, -1, path, 1600)) goto done;
    live = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
        FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (!modern_regular(live, 0)) goto done;
    if (Upd_HexBytes(BT4_MODERN_LEGACY_SHA,legacy,32) && modern_verified(live, expected) &&
        (modern_verified(old,legacy) ||
         (modern_rewind(old) && modern_verified(old,expected))))
        removed = SetFileInformationByHandle(old, FileDispositionInfo, &disposition, sizeof(disposition));
done:
    if (old != INVALID_HANDLE_VALUE) CloseHandle(old);
    if (live != INVALID_HANDLE_VALUE) CloseHandle(live);
    if (dir != INVALID_HANDLE_VALUE) CloseHandle(dir);
    return removed;
}
#endif
#endif
