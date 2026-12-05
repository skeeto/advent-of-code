// 2015/06: a few hundred light instructions on a 1000x1000 grid, like
// the real puzzle's.
// This is free and unencumbered software released into the public domain.

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<14);

    i64 n = randrange(&rng, 250, 350);
    for (i64 i = 0; i < n; i++) {
        i64 act = randrange(&rng, 0, 3);
        if (act == 0) {
            print(&b, (Str){(u8*)"turn on ", 8});
        } else if (act == 1) {
            print(&b, (Str){(u8*)"turn off ", 9});
        } else {
            print(&b, (Str){(u8*)"toggle ", 7});
        }
        i64 x1 = randrange(&rng, 0, 1000);
        i64 x2 = randrange(&rng, 0, 1000);
        i64 y1 = randrange(&rng, 0, 1000);
        i64 y2 = randrange(&rng, 0, 1000);
        if (x2 < x1) {
            i64 t = x1;
            x1 = x2;
            x2 = t;
        }
        if (y2 < y1) {
            i64 t = y1;
            y1 = y2;
            y2 = t;
        }
        print(&b, x1);
        putbyte(&b, ',');
        print(&b, y1);
        print(&b, (Str){(u8*)" through ", 9});
        print(&b, x2);
        putbyte(&b, ',');
        print(&b, y2);
        putbyte(&b, '\n');
    }
    return finish(&b);
}
