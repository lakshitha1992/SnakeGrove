#include "../update.c"
#include <assert.h>

int main(void) {
    // Run from an isolated temporary directory. The relaunched copy writes a marker.
    if (GetFileAttributesW(L"test.exe.previous") != INVALID_FILE_ATTRIBUTES) {
        FILE *marker = fopen("restarted.txt", "w");
        assert(marker);
        fclose(marker);
        return 0;
    }
    ULONGLONG a, b;
    assert(versionNumber("v1.10.0", &a) && versionNumber("v1.9.9", &b) && a > b);
    assert(!versionNumber("v1.0.2-beta", &a));
    assert(!versionNumber("v1.0.2/other", &a));
    assert(!versionNumber("v999999.1.1", &a));
    cJSON *json = cJSON_Parse("{\"tag_name\":\"v" GAME_VERSION "\"}");
    assert(releaseInfo(json) == CURRENT);
    cJSON_Delete(json);
    json = cJSON_Parse("{\"tag_name\":\"v65000.1.1\",\"assets\":[]}");
    assert(releaseInfo(json) == FAILED_CHECK);
    cJSON_Delete(json);
    json = cJSON_Parse("{\"tag_name\":\"v65000.1.1\",\"assets\":[{\"name\":\"SnakeGrove.exe\","
                       "\"digest\":\"sha256:ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad\"}]}");
    assert(releaseInfo(json) == AVAILABLE);
    cJSON_Delete(json);
    assert(matchesDigest((BYTE *)"abc", 3));
    assert(!matchesDigest((BYTE *)"abd", 3));
    puts("Version, asset and integrity checks passed");
    assert(GetModuleFileNameW(NULL, original, MAX_PATH));
    assert(!_wcsicmp(wcsrchr(original, L'\\'), L"\\test.exe"));
    swprintf(backup, MAX_PATH, L"%ls.previous", original);
    swprintf(staged, MAX_PATH, L"%ls.new", original);
    assert(CopyFileW(original, staged, TRUE));
    restart = TRUE;
    restartUpdatedGame();
    return 0;
}
