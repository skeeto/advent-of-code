// utils: Advent of Code foundation: types, arenas, strings, parsing,
// slices, maps, buffers, PRNG, sorting
//
// Force-included first into every unity build (see GNUmakefile). Includes
// nothing; the platform layer provides os_oom and the mem* functions.
//
// This is free and unencumbered software released into the public domain.

using u8   = unsigned char;
using b32  = decltype(0);
using i32  = decltype(0);
using u32  = decltype(0u);
using i64  = decltype(0ll);
using u64  = decltype(0ull);
using u128 = unsigned __int128;
using iz   = decltype((u8 *)0 - (u8 *)0);
using uz   = decltype(sizeof(0));
using byte = decltype('0');

#define assert(c)   while (!(c)) __builtin_unreachable()
#define countof(a)  (iz)(sizeof(a) / sizeof(*(a)))

enum : i64 {
    I64MAX = (i64)((u64)-1 >> 1),
    I64MIN = -I64MAX - 1,
};

template<typename T>
void *operator new(uz, T *p) noexcept { return p; }

struct Arena {
    byte *beg = {};
    byte *end = {};
};

// Provided by the platform layer: report out-of-memory and exit.
[[noreturn]] static void os_oom();

template<typename T>
static T *alloc(Arena *a, iz count = 1)
{
    iz size = sizeof(T);
    iz pad  = -(uz)a->beg & (alignof(T) - 1);
    if (count >= (a->end - a->beg - pad)/size) {
        os_oom();
    }
    T *r = (T *)(a->beg + pad);
    a->beg += pad + count*size;
    for (iz i = 0; i < count; i++) {
        new (r+i) T();
    }
    return r;
}

// Like alloc<u8>, but does not zero the memory.
static u8 *allocbytes(Arena *a, iz count)
{
    if (count > a->end - a->beg) {
        os_oom();
    }
    u8 *r = (u8 *)a->beg;
    a->beg += count;
    return r;
}

static void copybytes(void *dst, void *src, iz len)
{
    if (len) __builtin_memcpy(dst, src, (uz)len);
}


// Strings

struct Str {
    union {
        u8         *data = 0;
        char const *cdata;
    };
    iz len = 0;

    Str() = default;

    constexpr Str(u8 *data, iz len) : data{data}, len{len} {}

    template<iz N>
    constexpr Str(char const (&s)[N]) : cdata{s}, len{N-1} {}

    u8 &operator[](iz i)
    {
        assert(i >= 0 && i < len);
        return data[i];
    }

    bool operator==(Str s)
    {
        return len==s.len && (!len || !__builtin_memcmp(data, s.data, (uz)len));
    }
};

static Str span(u8 *beg, u8 *end)
{
    return {beg, end - beg};
}

static Str takehead(Str s, iz n)
{
    assert(n >= 0 && n <= s.len);
    s.len = n;
    return s;
}

static Str cuthead(Str s, iz n)
{
    assert(n >= 0 && n <= s.len);
    s.data += n;
    s.len  -= n;
    return s;
}

static Str taketail(Str s, iz n)
{
    return cuthead(s, s.len-n);
}

static Str cuttail(Str s, iz n)
{
    return takehead(s, s.len-n);
}

static b32 startswith(Str s, Str prefix)
{
    return s.len>=prefix.len && takehead(s, prefix.len)==prefix;
}

static b32 endswith(Str s, Str suffix)
{
    return s.len>=suffix.len && taketail(s, suffix.len)==suffix;
}

static i32 compare(Str a, Str b)  // like memcmp, byte-wise
{
    iz len = a.len<b.len ? a.len : b.len;
    for (iz i = 0; i < len; i++) {
        i32 d = a[i] - b[i];
        if (d) return d;
    }
    return a.len<b.len ? -1 : a.len>b.len;
}

static iz find(Str s, Str needle)  // -1 if not found
{
    if (!needle.len) {
        return 0;
    }
    u8 *last = s.data + s.len - needle.len;
    for (u8 *p = s.data; p <= last; p++) {
        if (*p==needle.data[0] && !__builtin_memcmp(p, needle.data, (uz)needle.len)) {
            return p - s.data;
        }
    }
    return -1;
}

// Iterate fields: for (Cut c = {.tail=s, .ok=1}; c.ok;) { c = cut(c.tail, ','); ... }
struct Cut {
    Str head = {};
    Str tail = {};
    b32 ok   = {};
};

// Split at the first c. Without c, head is all of s and ok is false.
static Cut cut(Str s, u8 c)
{
    Cut r = {};
    iz  i = 0;
    for (; i < s.len && s[i] != c; i++) {}
    r.ok   = i < s.len;
    r.head = takehead(s, i);
    r.tail = cuthead(s, i+r.ok);
    return r;
}

// Split at the first occurrence of a non-empty delimiter.
static Cut cut(Str s, Str delim)
{
    assert(delim.len > 0);
    Cut r = {};
    iz  i = find(s, delim);
    if (i < 0) {
        r.head = s;
        r.tail = cuthead(s, s.len);
        return r;
    }
    r.ok   = 1;
    r.head = takehead(s, i);
    r.tail = cuthead(s, i+delim.len);
    return r;
}

static b32 whitespace(u8 c)
{
    return c==' ' || c=='\t' || c=='\n' || c=='\r' || c=='\f' || c=='\v';
}

static b32 digit(u8 c)
{
    return c>='0' && c<='9';
}

static b32 letter(u8 c)
{
    return (c>='a' && c<='z') || (c>='A' && c<='Z');
}

static Str trimleft(Str s)
{
    for (; s.len && whitespace(*s.data); s.data++, s.len--) {}
    return s;
}

static Str trimright(Str s)
{
    for (; s.len && whitespace(s.data[s.len-1]); s.len--) {}
    return s;
}

static Str trim(Str s)
{
    return trimleft(trimright(s));
}

static Str clone(Arena *a, Str s)
{
    Str r = s;
    r.data = allocbytes(a, s.len);
    copybytes(r.data, s.data, s.len);
    return r;
}

// Concatenate, extending head in place when it sits at the arena's end.
static Str concat(Arena *a, Str head, Str tail)
{
    if (!head.data || (byte *)(head.data+head.len) != a->beg) {
        head = clone(a, head);
    }
    head.len += clone(a, tail).len;
    return head;
}


// Integer parsing

// Parse a decimal integer with optional sign. The input is trusted, so a
// malformed or overflowing number is a bug in the caller's parser.
static i64 parsei64(Str s)
{
    b32 neg = 0;
    if (s.len && (s[0]=='-' || s[0]=='+')) {
        neg = s[0] == '-';
        s   = cuthead(s, 1);
    }
    assert(s.len > 0);
    i64 r = 0;  // accumulate negatively to reach I64MIN
    for (iz i = 0; i < s.len; i++) {
        i32 d = s[i] - '0';
        assert(d>=0 && d<=9);
        assert(r >= (I64MIN + d)/10);
        r = r*10 - d;
    }
    assert(neg || r!=I64MIN);
    return neg ? r : -r;
}

struct U64Parsed {
    u64 value;
    b32 ok;
};

// Parse an untrusted unsigned decimal integer.
static U64Parsed parseu64(Str s)
{
    U64Parsed r = {};
    if (!s.len) {
        return r;
    }
    for (iz i = 0; i < s.len; i++) {
        i32 d = s[i] - '0';
        if (d<0 || d>9 || r.value > (~(u64)0 - (u64)d)/10) {
            return r;
        }
        r.value = r.value*10 + (u64)d;
    }
    r.ok = 1;
    return r;
}


// Dynamic arrays

template<typename T>
struct Slice {
    T *data = {};
    iz len  = {};
    iz cap  = {};

    T &operator[](iz i)
    {
        assert(i >= 0 && i < len);
        return data[i];
    }
};

template<typename T>
static Slice<T> push(Arena *a, Slice<T> s, T v)
{
    if (s.len == s.cap) {
        if (!s.data || (byte *)(s.data+s.cap) != a->beg) {
            T *data = alloc<T>(a, s.cap);
            for (iz i = 0; i < s.len; i++) {
                data[i] = s.data[i];
            }
            s.data = data;
        }
        iz extend = s.cap ? s.cap : 8;
        alloc<T>(a, extend);
        s.cap += extend;
    }
    s.data[s.len++] = v;
    return s;
}


// Hash trie. Keys need hash() and ==. Overload both for custom key
// structs next to their definition. With a null arena, lookup only.

static u64 hash(Str s)
{
    u64 h = 0x100;
    for (iz i = 0; i < s.len; i++) {
        h ^= s[i];
        h *= 1111111111111111111u;
    }
    return h;
}

static u64 hash(i64 x)
{
    u64 h = (u64)x * 1111111111111111111u;
    h ^= h >> 32;
    h *= 1111111111111111111u;
    return h ^ h>>32;
}

template<typename K, typename V>
struct Map {
    Map *child[4];
    K    key;
    V    val;
};

template<typename K, typename V>
static V *upsert(Map<K, V> **m, K key, Arena *a)
{
    for (u64 h = hash(key); *m; h <<= 2) {
        if ((*m)->key == key) {
            return &(*m)->val;
        }
        m = &(*m)->child[h>>62];
    }
    if (!a) {
        return 0;
    }
    *m = alloc<Map<K, V>>(a);
    (*m)->key = key;
    return &(*m)->val;
}


// Output buffers: appending grows in the arena, in place when possible.

struct Buf {
    u8    *data = {};
    iz     len  = {};
    iz     cap  = {};
    Arena *a    = {};

    Buf() = default;
    Buf(Arena *a, iz cap = 1<<12) : data{allocbytes(a, cap)}, cap{cap}, a{a} {}
};

static void reserve(Buf *b, iz need)
{
    if (b->cap - b->len >= need) {
        return;
    }
    Arena *a = b->a;
    iz extend = b->cap > need ? b->cap : need;
    if ((byte *)(b->data+b->cap) == a->beg) {
        allocbytes(a, extend);
    } else {
        u8 *data = allocbytes(a, b->cap+extend);
        copybytes(data, b->data, b->len);
        b->data = data;
    }
    b->cap += extend;
}

static void print(Buf *b, Str s)
{
    reserve(b, s.len);
    copybytes(b->data+b->len, s.data, s.len);
    b->len += s.len;
}

static void putbyte(Buf *b, u8 c)
{
    reserve(b, 1);
    b->data[b->len++] = c;
}

static void print(Buf *b, i64 v)
{
    u8  tmp[32];
    u8 *end = tmp + countof(tmp);
    u8 *beg = end;
    i64 t   = v<0 ? v : -v;
    do {
        *--beg = (u8)('0' - t%10);
    } while (t /= 10);
    if (v < 0) {
        *--beg = '-';
    }
    print(b, span(beg, end));
}

static Str finish(Buf *b)
{
    return {b->data, b->len};
}


// Pseudo-random numbers: an LCG with a permuted output. Any seed is fine.

static u64 rand64(u64 *rng)
{
    u64 r = *rng = *rng*0x3243f6a8885a308d + 1;
    r ^= r >> 32;
    r *= 1111111111111111111u;
    return r ^ r>>32;
}

// Uniform in [lo, hi).
static i64 randrange(u64 *rng, i64 lo, i64 hi)
{
    assert(lo < hi);
    u64 n = (u64)hi - (u64)lo;
    u64 r = (u64)(((u128)rand64(rng) * n) >> 64);
    return (i64)((u64)lo + r);
}

template<typename T>
static void shuffle(u64 *rng, T *a, iz n)
{
    for (iz i = n-1; i > 0; i--) {
        iz j = (iz)randrange(rng, 0, i+1);
        T  t = a[i];
        a[i] = a[j];
        a[j] = t;
    }
}


// Stable merge sort

template<typename T>
static void sort(T *a, iz n, b32 (*less)(T *, T *), Arena scratch)
{
    if (n < 2) {
        return;
    }
    T *tmp = alloc<T>(&scratch, n);
    for (iz width = 1; width < n; width *= 2) {
        for (iz lo = 0; lo < n; lo += 2*width) {
            iz mid = lo+width < n ? lo+width : n;
            iz hi  = lo+2*width < n ? lo+2*width : n;
            iz i = lo, j = mid, k = lo;
            while (i < mid && j < hi) {
                tmp[k++] = less(a+j, a+i) ? a[j++] : a[i++];
            }
            while (i < mid) tmp[k++] = a[i++];
            while (j < hi)  tmp[k++] = a[j++];
        }
        for (iz i = 0; i < n; i++) {
            a[i] = tmp[i];
        }
    }
}
