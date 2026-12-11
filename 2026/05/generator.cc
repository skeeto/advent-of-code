// 2026/05: generate representative "Rhythmic Factory" input: one line of
// space-separated microwave buttons — one of each kind plus a couple of
// random extras, in random order, like the Elves' control panel.
// generate SEED is reproducible; plain generate picks a random seed and
// prints it to stderr.
// This is free and unencumbered software released into the public domain.

enum Kind : i64 {
    K_APPEND,
    K_MUL,
    K_DIV,
    K_REPLACE,
    K_OCT,
    K_BKSP,
};

struct GenButton {
    Kind kind;
    i64  a;
    i64  b;
};

static void genargs(u64 *rng, Kind kind, GenButton *btn)
{
    btn->kind = kind;
    btn->a    = randrange(rng, 0, 10);
    btn->b    = randrange(rng, 0, 10);
    if (kind == K_MUL || kind == K_DIV) {
        btn->a = randrange(rng, 2, 10);  // no pointless *1 or /1
    }
    if (kind == K_REPLACE && btn->a == btn->b) {
        btn->b = (btn->b + 1 + randrange(rng, 0, 9)) % 10;  // no no-op
    }
}

static void emit(Buf *b, GenButton *btn)
{
    print(b, "[");
    switch (btn->kind) {
    case K_APPEND:
        putbyte(b, (u8)('0' + btn->a));
        break;
    case K_MUL:
        print(b, "*");
        putbyte(b, (u8)('0' + btn->a));
        break;
    case K_DIV:
        print(b, "/");
        putbyte(b, (u8)('0' + btn->a));
        break;
    case K_REPLACE:
        putbyte(b, (u8)('0' + btn->a));
        print(b, "->");
        putbyte(b, (u8)('0' + btn->b));
        break;
    case K_OCT:
        print(b, "oct");
        break;
    case K_BKSP:
        print(b, "bksp");
        break;
    }
    print(b, "]");
}

static Str generate(u64 seed, Arena *perm)
{
    u64       rng  = seed;
    GenButton btns[8];
    for (iz i = 0; i < 6; i++) {
        genargs(&rng, (Kind)i, &btns[i]);
    }
    for (iz i = 6; i < countof(btns); i++) {
        genargs(&rng, (Kind)randrange(&rng, 0, 6), &btns[i]);
    }
    shuffle(&rng, btns, countof(btns));
    Buf b(perm);
    for (iz i = 0; i < countof(btns); i++) {
        if (i) {
            print(&b, " ");
        }
        emit(&b, &btns[i]);
    }
    print(&b, "\n");
    return finish(&b);
}
