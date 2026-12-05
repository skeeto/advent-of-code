// 2015/02: about 1,000 boxes as "LxWxH" in feet, dimensions mostly
// small with the occasional long side.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<14);

    i64 n = randrange(&rng, 900, 1100);
    for (i64 i = 0; i < n; i++) {
        for (iz j = 0; j < 3; j++) {
            i64 d = randrange(&rng, 1, 31);
            if (randrange(&rng, 0, 10) == 0) {
                d = randrange(&rng, 31, 51);
            }
            if (j) putbyte(&b, 'x');
            print(&b, d);
        }
        putbyte(&b, '\n');
    }
    return finish(&b);
}
