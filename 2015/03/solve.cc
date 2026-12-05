// 2015/03: Santa delivers presents following a line of arrow moves on
// an infinite grid. Part 1: houses receiving at least one present.
// Part 2: Santa and Robo-Santa split the moves, each starting from
// the origin and making every other move; count their union.
// This is free and unencumbered software released into the public domain.

struct Pos {
    i32 x;
    i32 y;
};

static u64 hash(Pos p)
{
    u64 h = (u32)p.x * 1111111111111111111u;
    h ^= (u32)p.y + 0x9e3779b97f4a7c15ull;
    h *= 1111111111111111111u;
    return h ^ h>>33;
}

static bool operator==(Pos a, Pos b)
{
    return a.x==b.x && a.y==b.y;
}

// Step one house in the direction named by c.
static void step(Pos *p, u8 c)
{
    switch (c) {
    case '^': p->y++; break;
    case 'v': p->y--; break;
    case '>': p->x++; break;
    case '<': p->x--; break;
    default:  assert(0);
    }
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};
    input = trimright(input);

    // Part 1: Santa makes every move; count the distinct houses.
    Map<Pos, u8> *m = 0;
    Pos pos = {};
    *upsert(&m, pos, &scratch) = 1;
    r.part1 = 1;
    for (iz i = 0; i < input.len; i++) {
        step(&pos, input[i]);
        u8 *v = upsert(&m, pos, &scratch);
        if (!*v) {
            *v = 1;
            r.part1++;
        }
    }

    // Part 2: two walkers share the move list, alternating, each
    // starting from the origin; count the union of their houses.
    Map<Pos, u8> *m2 = 0;
    Pos santa = {}, robot = {};
    *upsert(&m2, santa, &scratch) = 1;  // both begin at the origin
    r.part2 = 1;
    for (iz i = 0; i < input.len; i++) {
        Pos *p = (i & 1) ? &robot : &santa;
        step(p, input[i]);
        u8 *v = upsert(&m2, *p, &scratch);
        if (!*v) {
            *v = 1;
            r.part2++;
        }
    }
    return r;
}
