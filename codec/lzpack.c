/* lzpackBee: a small LZ77 compressor, one file.

   Format of the message:
     varint   the data's length (7 bits a byte, low bits first)
     groups   one flag byte, then up to 8 items, the flag's bit 0 for the first item:
                bit 0: a literal, one byte
                bit 1: a match, three bytes: distance - 1 (16 bits, low byte first), length - 3 (one byte)
   A match copies `length` bytes from `distance` bytes back (3 <= length <= 258, 1 <= distance <= 65536); it may
   overlap what it writes. The decoder trusts nothing: a message that reads or writes out of bounds gives (size_t)-1.

   lz_encode and lz_decode return the bytes written to `out`, or (size_t)-1. The frame (bee/relay/main.c) calls
   them; this file is the whole program a volunteer improves. */
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WINDOW 65536u
#define MIN_MATCH 3u
#define MAX_MATCH 258u
#define HASH_BITS 16
#define CHAIN 512
#define NICE 192u

static unsigned hash3(const unsigned char *p)
{
    return (((unsigned)p[0] << 8) ^ ((unsigned)p[1] << 4) ^ (unsigned)p[2] * 2654435761u >> 16) & ((1u << HASH_BITS) - 1);
}

static void find(const unsigned char *in, size_t n, size_t i, const int32_t *head, const int32_t *prev,
                 size_t *blen, size_t *bdist)
{
    *blen = 0; *bdist = 0;
    if (i + MIN_MATCH > n) return;
    int32_t cand = head[hash3(in + i)];
    unsigned tries = CHAIN;
    size_t room = n - i < MAX_MATCH ? n - i : MAX_MATCH;
    while (cand >= 0 && i - (size_t)cand <= WINDOW && tries--) {
        size_t len = 0;
        while (len < room && in[(size_t)cand + len] == in[i + len]) len++;
        if (len > *blen) { *blen = len; *bdist = i - (size_t)cand; if (len >= NICE || len == room) break; }
        cand = prev[(size_t)cand % WINDOW];
    }
}

size_t lz_encode(const unsigned char *in, size_t n, unsigned char *out, size_t cap)
{
    static int32_t head[1u << HASH_BITS];
    static int32_t prev[WINDOW];
    size_t o = 0, i = 0, flag_at = 0;
    unsigned items = 8, flags = 0;
    size_t v = n;

    do {                                    /* the length, as a varint */
        if (o >= cap) return (size_t)-1;
        out[o++] = (unsigned char)((v & 0x7f) | (v > 0x7f ? 0x80 : 0));
        v >>= 7;
    } while (v);
    memset(head, 0xff, sizeof head);        /* -1: no position */

    while (i < n) {
        size_t best_len = 0, best_dist = 0;

        find(in, n, i, head, prev, &best_len, &best_dist);
        if (best_len >= MIN_MATCH && best_len < NICE && i + 1 < n) {   /* lazy: is the next position better? */
            size_t l2 = 0, d2 = 0;
            /* the next position is not indexed yet: index i first */
            if (i + MIN_MATCH <= n) {
                unsigned h = hash3(in + i);
                prev[i % WINDOW] = head[h];
                head[h] = (int32_t)i;
                find(in, n, i + 1, head, prev, &l2, &d2);
                head[h] = prev[i % WINDOW];     /* undo: the loop below indexes i again */
            }
            if (l2 > best_len + 1) best_len = 0;   /* emit a literal, take the longer match next */
        }
        if (items == 8) {                   /* a new group: reserve its flag byte */
            if (o >= cap) return (size_t)-1;
            flag_at = o++; items = 0; flags = 0;
        }
        size_t step;
        if (best_len >= MIN_MATCH) {
            if (o + 3 > cap) return (size_t)-1;
            flags |= 1u << items;
            out[o++] = (unsigned char)((best_dist - 1) & 0xff);
            out[o++] = (unsigned char)((best_dist - 1) >> 8);
            out[o++] = (unsigned char)(best_len - MIN_MATCH);
            step = best_len;
        } else {
            if (o >= cap) return (size_t)-1;
            out[o++] = in[i];
            step = 1;
        }
        items++;
        out[flag_at] = (unsigned char)flags;
        for (size_t k = 0; k < step; k++, i++) {   /* index every position we pass */
            if (i + MIN_MATCH <= n) {
                unsigned h = hash3(in + i);
                prev[i % WINDOW] = head[h];
                head[h] = (int32_t)i;
            }
        }
    }
    return o;
}

size_t lz_decode(const unsigned char *in, size_t n, unsigned char *out, size_t cap)
{
    size_t i = 0, o = 0, total = 0;
    unsigned shift = 0;

    for (;;) {                              /* the length */
        if (i >= n || shift > 56) return (size_t)-1;
        unsigned char b = in[i++];
        total |= (size_t)(b & 0x7f) << shift;
        shift += 7;
        if (!(b & 0x80)) break;
    }
    if (total > cap) return (size_t)-1;
    while (o < total) {
        if (i >= n) return (size_t)-1;
        unsigned flags = in[i++];
        for (unsigned k = 0; k < 8 && o < total; k++) {
            if (flags >> k & 1u) {
                if (i + 3 > n) return (size_t)-1;
                size_t dist = ((size_t)in[i] | (size_t)in[i + 1] << 8) + 1;
                size_t len = (size_t)in[i + 2] + MIN_MATCH;
                i += 3;
                if (dist > o || len > total - o) return (size_t)-1;
                for (size_t j = 0; j < len; j++, o++) out[o] = out[o - dist];
            } else {
                if (i >= n) return (size_t)-1;
                out[o++] = in[i++];
            }
        }
    }
    return i == n ? o : (size_t)-1;
}
