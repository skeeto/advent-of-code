// 2015/04: mine AdventCoins. Find the lowest positive number which,
// appended in decimal to the secret key, MD5-hashes to a hex digest
// starting with five zeroes (part 2: six).
// This is free and unencumbered software released into the public domain.

static u32 md5rol(u32 x, u32 n)
{
    return (x << n) | (x >> (32-n));
}

// One 64-byte block of the MD5 compression function.
static void md5block(u32 *h, u8 *blk)
{
    static u32 K[64] = {  // K[i] = floor(2^32 * abs(sin(i+1)))
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee,
        0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be,
        0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa,
        0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed,
        0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c,
        0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05,
        0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
        0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1,
        0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391
    };
    static u8 S[64] = {  // per-round shift amounts
        7,12,17,22, 7,12,17,22, 7,12,17,22, 7,12,17,22,
        5, 9,14,20, 5, 9,14,20, 5, 9,14,20, 5, 9,14,20,
        4,11,16,23, 4,11,16,23, 4,11,16,23, 4,11,16,23,
        6,10,15,21, 6,10,15,21, 6,10,15,21, 6,10,15,21
    };
    u32 m[16];
    for (iz i = 0; i < 16; i++) {
        m[i] = (u32)blk[i*4] | (u32)blk[i*4+1]<<8 |
               (u32)blk[i*4+2]<<16 | (u32)blk[i*4+3]<<24;
    }
    u32 a = h[0], b = h[1], c = h[2], d = h[3];
    for (iz i = 0; i < 64; i++) {
        u32 f;
        iz  g;
        if (i < 16) {
            f = (b & c) | (~b & d);
            g = i;
        } else if (i < 32) {
            f = (d & b) | (~d & c);
            g = (5*i + 1) & 15;
        } else if (i < 48) {
            f = b ^ c ^ d;
            g = (3*i + 5) & 15;
        } else {
            f = c ^ (b | ~d);
            g = (7*i) & 15;
        }
        u32 tmp = d;
        d = c;
        c = b;
        b = b + md5rol(a + f + K[i] + m[g], S[i]);
        a = tmp;
    }
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
}

static void md5(Str msg, u8 *out)
{
    u32 h[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    u64 bits = (u64)msg.len << 3;

    iz i = 0;
    while (msg.len - i >= 64) {
        md5block(h, msg.data + i);
        i += 64;
    }
    // Tail, a 0x80 byte, zeroes, then the little-endian bit count.
    u8 pad[128] = {};
    iz used = msg.len - i + 1;
    for (iz j = 0; i + j < msg.len; j++) {
        pad[j] = msg.data[i+j];
    }
    pad[used-1] = 0x80;
    iz zeros = (56 - used) & 63;
    for (iz j = 0; j < 8; j++) {
        pad[used + zeros + j] = (u8)(bits >> (8*j));
    }
    for (iz j = 0; j + 64 <= used + zeros + 8; j += 64) {
        md5block(h, pad + j);
    }
    for (iz j = 0; j < 4; j++) {
        out[j*4+0] = (u8)h[j];
        out[j*4+1] = (u8)(h[j]>>8);
        out[j*4+2] = (u8)(h[j]>>16);
        out[j*4+3] = (u8)(h[j]>>24);
    }
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};
    input = trimright(input);
    assert(input.len);

    // The message is the key followed by the candidate in decimal.
    u8 *buf = allocbytes(&scratch, input.len + 32);
    copybytes(buf, input.data, input.len);

    for (i64 n = 1; ; n++) {
        u8 digits[24];
        iz dlen = 0;
        for (i64 v = n; v; v /= 10) {
            digits[dlen++] = (u8)('0' + v%10);
        }
        iz len = input.len;
        for (iz i = 0; i < dlen; i++) {
            buf[len+i] = digits[dlen-1-i];
        }
        len += dlen;

        u8 digest[16];
        md5(Str(buf, len), digest);
        // Part 1: five leading zero hex digits (20 bits); part 2: six
        // (24). Keep mining until part 2 is found.
        if (!r.part1 && !digest[0] && !digest[1] && !(digest[2] & 0xf0)) {
            r.part1 = n;
        }
        if (!digest[0] && !digest[1] && !digest[2]) {
            r.part2 = n;
            break;
        }
    }
    return r;
}
