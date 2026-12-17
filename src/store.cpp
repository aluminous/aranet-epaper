#include "store.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define REC 5                           // bytes per sample
#define SEG_BINS (86400 / BIN_SECONDS)  // samples per file

static char root[48];
static uint32_t total;  // samples ever written; the newest is number total-1
static bool prune_due;  // gaps were skipped, so a file boundary may have been too
static uint8_t seg_buf[SEG_BINS * REC];

static void seg_path(char *out, size_t n, uint32_t seg)
{
    snprintf(out, n, "%s/d%06u", root, (unsigned)seg);
}

static bool seg_index(const char *name, uint32_t &idx)
{
    if (name[0] != 'd' || strlen(name) != 7) return false;
    for (int i = 1; i < 7; i++)
        if (name[i] < '0' || name[i] > '9') return false;
    idx = strtoul(name + 1, nullptr, 10);
    return true;
}

static void pack(uint8_t *p, uint16_t co2, int16_t temp20, uint8_t hum)
{
    p[0] = co2 & 0xFF;
    p[1] = co2 >> 8;
    p[2] = (uint16_t)temp20 & 0xFF;
    p[3] = (uint16_t)temp20 >> 8;
    p[4] = hum;
}

// Write n samples starting at sample number `first`; all in one file.
static bool write_records(uint32_t first, const uint8_t *data, uint32_t n)
{
    char path[64];
    seg_path(path, sizeof path, first / SEG_BINS);
    uint32_t pos = first % SEG_BINS;
    FILE *f = pos ? fopen(path, "r+b") : nullptr;
    if (!f) f = fopen(path, "wb");
    if (!f) return false;
    // Samples skipped since the last write become zeros, which read as gaps.
    static const uint8_t gap[REC] = {};
    bool ok = fseek(f, 0, SEEK_END) == 0;
    uint32_t have = ok ? ftell(f) / REC : 0;
    ok = ok && fseek(f, (have < pos ? have : pos) * REC, SEEK_SET) == 0;
    for (; ok && have < pos; have++) ok = fwrite(gap, REC, 1, f) == 1;
    ok = ok && fwrite(data, REC, n, f) == n;
    return fclose(f) == 0 && ok;
}

// Read a whole file into seg_buf, zero-filled (= gaps) past its end.
// Returns the number of complete samples in it.
static uint32_t read_segment(uint32_t seg)
{
    char path[64];
    seg_path(path, sizeof path, seg);
    memset(seg_buf, 0, sizeof seg_buf);
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    size_t n = fread(seg_buf, REC, SEG_BINS, f);
    fclose(f);
    return n;
}

// Delete files numbered below keep_from. Returns how many were deleted;
// at most a few per call, as the folder is not changed while it is listed.
static int prune(uint32_t keep_from)
{
    uint32_t doomed[8];
    int n = 0;
    DIR *d = opendir(root);
    if (!d) return 0;
    while (struct dirent *e = readdir(d)) {
        uint32_t i;
        if (n < 8 && seg_index(e->d_name, i) && i < keep_from) doomed[n++] = i;
    }
    closedir(d);
    for (int k = 0; k < n; k++) {
        char path[64];
        seg_path(path, sizeof path, doomed[k]);
        remove(path);
    }
    return n;
}

bool store_load(const char *dir, History &h)
{
    snprintf(root, sizeof root, "%s", dir);
    hist_reset(h);
    total = 0;
    mkdir(root, 0775);
    DIR *d = opendir(root);
    if (!d) return false;
    bool any = false;
    uint32_t last = 0;
    while (struct dirent *e = readdir(d)) {
        uint32_t i;
        if (!seg_index(e->d_name, i)) continue;
        if (!any || i > last) last = i;
        any = true;
    }
    closedir(d);
    if (!any) return true;

    total = last * SEG_BINS + read_segment(last);
    uint32_t first = total > HIST_BINS ? total - HIST_BINS : 0;
    for (uint32_t seg = first / SEG_BINS; seg <= last; seg++) {
        read_segment(seg);
        uint32_t base = seg * SEG_BINS;
        uint32_t lo = first > base ? first : base;
        uint32_t hi = total < base + SEG_BINS ? total : base + SEG_BINS;
        for (uint32_t q = lo; q < hi; q++) {
            const uint8_t *p = seg_buf + (q - base) * REC;
            hist_put(h, p[0] | p[1] << 8, (int16_t)(p[2] | p[3] << 8), p[4]);
        }
    }
    return true;
}

bool store_append(History &h, const Reading *r)
{
    hist_append(h, r);
    uint8_t rec[REC];
    if (r) pack(rec, r->co2, r->temp20, r->humidity);
    else pack(rec, CO2_MISSING, 0, 0);
    if (!write_records(total, rec, 1)) return false;
    total++;
    // A new file was just started: drop the ones no longer needed.
    if ((prune_due || total % SEG_BINS == 1) && total > HIST_BINS) prune((total - HIST_BINS) / SEG_BINS);
    prune_due = false;
    return true;
}

void store_skip(History &h, uint32_t n)
{
    for (uint32_t i = 0; i < n && i < HIST_BINS; i++) hist_append(h, nullptr);
    total += n;
    prune_due = true;
}

bool store_replace_last(History &h, const Reading &r)
{
    if (!total || !h.count) return false;
    hist_replace_last(h, r);
    uint8_t rec[REC];
    pack(rec, r.co2, r.temp20, r.humidity);
    return write_records(total - 1, rec, 1);
}

uint32_t store_total()
{
    return total;
}
