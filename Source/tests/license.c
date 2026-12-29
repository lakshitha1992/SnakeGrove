#include "../about.c"
#include <assert.h>
#include <stdio.h>

static void expect(const char *input, DWORD expected) {
    char json[128];
    strcpy(json, input);
    assert(licenseResult(json, (DWORD)strlen(json)) == expected);
}

int main(void) {
    expect("{\"valid\":true}", VALID_LICENSE);
    expect("{\"valid\":false}", INVALID_LICENSE);
    expect("{\"valid\":\"true\"}", UNAVAILABLE);
    expect("{\"valid\":1}", UNAVAILABLE);
    expect("{\"nested\":{\"valid\":true}}", UNAVAILABLE);
    expect("{\"valid\":true}invalid", UNAVAILABLE);
    expect("{}", UNAVAILABLE);
    puts("License response checks passed.");
    return 0;
}
