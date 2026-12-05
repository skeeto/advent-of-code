// 2015/04: a secret key: one line of a handful of random lowercase
// letters, like the real puzzle's.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 64);

    i64 len = randrange(&rng, 6, 13);
    for (i64 i = 0; i < len; i++) {
        putbyte(&b, (u8)('a' + randrange(&rng, 0, 26)));
    }
    putbyte(&b, '\n');
    return finish(&b);
}
