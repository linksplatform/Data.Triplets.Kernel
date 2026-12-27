#include "Link.h"
#include "PersistentMemoryManager.h"
#include <stdio.h>
#include <time.h>

#define CHECK(condition) do { \
    if (!(condition)) { \
        fprintf(stderr, "Failed at line %d: %s\n", __LINE__, #condition); \
        return 1; \
    } \
} while (0)

int main(void)
{
    CHECK(succeeded(OpenLinks("db.links")));
    CHECK(GetLinksCount() == 0);

    time_t start = time(NULL);
    link_index isA = CreateLink(itself, itself, itself);
    CHECK(isA != null);
    // FILETIME counts 100 ns intervals from 1601, including on Unix.
    signed_integer seconds = GetTime(isA) / 10000000 - 11644473600LL;
    CHECK(seconds >= start && seconds <= time(NULL));
    link_index isNotA = CreateLink(itself, itself, isA);
    CHECK(isNotA != null);
    link_index link = CreateLink(itself, isA, itself);
    CHECK(link != null);
    link_index thing = CreateLink(itself, isNotA, link);
    CHECK(thing != null);
    CHECK(GetLinksCount() == 4);
    CHECK(GetTargetIndex(isA) == isA);
    CHECK(UpdateLink(isA, isA, isA, link) == isA);
    CHECK(GetTargetIndex(isA) == link);
    CHECK(succeeded(CloseLinks()));

    CHECK(succeeded(OpenLinks("db.links")));
    CHECK(GetLinksCount() == 4);
    CHECK(SearchLink(thing, isNotA, link) == thing);
    CHECK(GetTargetIndex(isA) == link);
    DeleteLink(isA);
    CHECK(GetLinksCount() == 0);
    CHECK(succeeded(CloseLinks()));
    puts("Test ok.");
    return 0;
}
