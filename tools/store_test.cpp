// Host test for src/store.cpp. Run tools/store_test.sh.
#include <assert.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>

#include "store.h"

static std::string dir;
static const int SEG = 86400 / BIN_SECONDS;

static Reading sample(uint32_t i)
{
    Reading r = {};
    r.co2 = 400 + i % 3000;
    r.temp20 = (int16_t)(i % 900) - 200;  // includes negatives
    r.humidity = i % 101;
    return r;
}

static void same(const History &a, const History &b)
{
    assert(a.count == b.count);
    for (int i = 0; i < a.count; i++) {
        int x = hist_slot(a, i), y = hist_slot(b, i);
        assert(a.co2[x] == b.co2[y] && a.temp20[x] == b.temp20[y] && a.hum[x] == b.hum[y]);
    }
}

static int files()
{
    int n = 0;
    DIR *d = opendir(dir.c_str());
    while (struct dirent *e = readdir(d)) n += e->d_name[0] == 'd';
    closedir(d);
    return n;
}

static void reload_matches(const History &h, uint32_t total)
{
    static History again;
    assert(store_load(dir.c_str(), again));
    assert(store_total() == total);
    same(h, again);
}

int main(int argc, char **argv)
{
    std::string base = argv[1];
    dir = base + "/h";
    static History h;

    // Empty start.
    assert(store_load(dir.c_str(), h) && h.count == 0 && store_total() == 0);
    Reading r0 = sample(7);
    assert(!store_replace_last(h, r0));

    // Appends with gaps, reloading (as each wake-up does) at awkward points.
    uint32_t n = 0;
    auto add = [&](uint32_t upto) {
        for (; n < upto; n++) {
            Reading r = sample(n);
            assert(store_append(h, n % 37 == 5 ? nullptr : &r));
        }
        reload_matches(h, n);
    };
    add(1); add(2); add(SEG - 1); add(SEG); add(SEG + 1); add(1000);

    // Replace the newest, including one that is first in its file.
    Reading r = sample(424242);
    assert(store_replace_last(h, r));
    reload_matches(h, n);
    add(2 * SEG + 1);
    assert(store_replace_last(h, r));
    reload_matches(h, n);

    // Skipped time: within a file, across files, and up to a file's first slot.
    for (uint32_t gap : { 1u, 5u, (uint32_t)SEG, 2u * SEG + 40, SEG - (n + 2 * SEG + 46 + SEG + 4) % SEG }) {
        store_skip(h, gap);
        n += gap;
        add(n + 1);
    }

    // Past the retention limit: old files go, the newest HIST_BINS remain.
    add(HIST_BINS - 1); add(HIST_BINS); add(HIST_BINS + 1); add(HIST_BINS + 3 * SEG + 17);
    assert(h.count == HIST_BINS);
    assert(files() <= HIST_DAYS + 1);
    store_skip(h, HIST_BINS - 10);  // off for a long time: old files still go
    n += HIST_BINS - 10;
    add(n + 1);
    assert(files() <= HIST_DAYS + 1);
    printf("append/reload/prune ok, %d files for %u samples\n", files(), n);

    return 0;
}
