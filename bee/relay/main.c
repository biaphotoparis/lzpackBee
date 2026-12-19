/* The frame of lzpackBee's program, the project's own (a candidate cannot change it): « run encode » reads
   descriptor 3 to its end and writes the message on descriptor 4; « run decode » reads the message on descriptor 3 and
   writes the data on descriptor 4. The judge's gate opened both before the program started, and the program can open
   nothing itself. What lies between is the program's: lz_encode and lz_decode, in codec/, which return the bytes
   written, or (size_t)-1.

   The program is linked with no C library (bee/relay/build): the judge counts every byte of the built file, and a
   static C library would weigh some 800 kB, the same for every candidate. So this frame holds its own start, its two
   system calls (read, write, then exit) and memcpy, memmove, memset and memcmp, which the compiler may call: the
   program may use them, and must not define them, nor call any other function of a C library (there is none). */
#include <stddef.h>

size_t lz_encode(const unsigned char *in, size_t n, unsigned char *out, size_t cap);
size_t lz_decode(const unsigned char *in, size_t n, unsigned char *out, size_t cap);

#define MOST ((size_t)8 << 20)

static unsigned char in_buf[MOST], out_buf[MOST];   /* in .bss: they weigh nothing in the file */

static long sys3(long n, long a, long b, long c)
{
    long r;
    __asm__ volatile("syscall" : "=a"(r) : "0"(n), "D"(a), "S"(b), "d"(c) : "rcx", "r11", "memory");
    return r;
}

void *memcpy(void *d, const void *s, size_t n)
{
    void *r = d;
    __asm__ volatile("rep movsb" : "+D"(d), "+S"(s), "+c"(n) : : "memory");
    return r;
}

void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    if (a <= b || a >= b + n) {
        memcpy(d, s, n);
    } else {
        while (n--)
            a[n] = b[n];
    }
    return d;
}

void *memset(void *d, int c, size_t n)
{
    void *r = d;
    __asm__ volatile("rep stosb" : "+D"(d), "+c"(n) : "a"(c) : "memory");
    return r;
}

int memcmp(const void *x, const void *y, size_t n)
{
    const unsigned char *a = x, *b = y;
    for (; n; n--, a++, b++)
        if (*a != *b)
            return *a < *b ? -1 : 1;
    return 0;
}

static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

static int run(int argc, char **argv)
{
    size_t n = 0, k, written = 0;
    int encode;

    if (argc != 2)
        return 2;
    encode = same(argv[1], "encode");
    if (!encode && !same(argv[1], "decode"))
        return 2;
    while (n < MOST) {
        long got = sys3(0, 3, (long)(in_buf + n), (long)(MOST - n));
        if (got < 0)
            return 3;
        if (got == 0)
            break;
        n += (size_t)got;
    }
    k = encode ? lz_encode(in_buf, n, out_buf, MOST) : lz_decode(in_buf, n, out_buf, MOST);
    if (k == (size_t)-1 || k > MOST)
        return 1;
    while (written < k) {
        long put = sys3(1, 4, (long)(out_buf + written), (long)(k - written));
        if (put <= 0)
            return 5;
        written += (size_t)put;
    }
    return 0;
}

__attribute__((used, noreturn)) void start_c(long *sp)
{
    int code = run((int)sp[0], (char **)(sp + 1));
    for (;;)
        sys3(231, code, 0, 0);   /* exit_group */
}

__asm__(".globl _start\n_start:\n\txor %ebp,%ebp\n\tmov %rsp,%rdi\n\tand $-16,%rsp\n\tcall start_c\n");
