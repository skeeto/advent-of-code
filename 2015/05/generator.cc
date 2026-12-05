// 2015/05: about a thousand lines of random lowercase strings, like
// the real puzzle's.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<14);

    i64 lines = randrange(&rng, 900, 1100);
    for (i64 l = 0; l < lines; l++) {
        i64 len = randrange(&rng, 8, 25);
        for (i64 i = 0; i < len; i++) {
            putbyte(&b, (u8)('a' + randrange(&rng, 0, 26)));
        }
        putbyte(&b, '\n');
    }
    return finish(&b);
}
