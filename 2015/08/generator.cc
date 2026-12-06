// Generate representative "Matchsticks" input: quoted string literals of
// lowercase letters mixed with \" \\ and \xHH escapes (lowercase hex),
// like Santa's list.  generate SEED is reproducible; plain generate picks
// a random seed and prints it to stderr.
// This is free and unencumbered software released into the public domain.

static void printhex(Buf *b, u8 v)
{
    static u8 digits[] = "0123456789abcdef";
    putbyte(b, digits[v >> 4]);
    putbyte(b, digits[v & 15]);
}

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm);
    i64 lines = randrange(&rng, 250, 350);
    for (i64 i = 0; i < lines; i++) {
        print(&b, "\"");
        i64 len = randrange(&rng, 2, 32);  // memory characters
        for (i64 j = 0; j < len; j++) {
            switch (randrange(&rng, 0, 20)) {
            case 0:
                print(&b, "\\\"");
                break;
            case 1:
                print(&b, "\\\\");
                break;
            case 2:
                print(&b, "\\x");
                printhex(&b, (u8)randrange(&rng, 0, 256));
                break;
            default:
                putbyte(&b, (u8)randrange(&rng, 'a', 'z' + 1));
                break;
            }
        }
        print(&b, "\"\n");
    }
    return finish(&b);
}
