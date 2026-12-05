// 2015/01: a single line of about 7,000 parentheses, slightly biased up,
// which enters the basement somewhere in the first few hundred moves.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<13);

    i64 len   = randrange(&rng, 6000, 8000);
    i64 walk  = randrange(&rng, 1, 300);  // unbiased prefix
    i64 floor = 0;
    b32 below = 0;
    for (i64 i = 0; i < len; i++) {
        b32 up = 0;
        if (i < walk) {
            up = (b32)randrange(&rng, 0, 2);
        } else if (below) {
            up = randrange(&rng, 0, 100) < 53;
        }  // else descend straight into the basement
        floor += up ? 1 : -1;
        below |= floor < 0;
        putbyte(&b, up ? '(' : ')');
    }
    putbyte(&b, '\n');
    return finish(&b);
}
