// 2015/06: Probably a Fire Hazard. A dim x dim grid of lights, all off
// at first. Instructions turn on, turn off, or toggle inclusive
// rectangles. Part 1: how many lights are lit in the end? Part 2: the
// same instructions as brightness changes (on +1, off -1 with a floor
// of zero, toggle +2); what is the total brightness?
// This is free and unencumbered software released into the public domain.

static iz dim = 1000;  // the grid is dim x dim

struct Cmd {
    u8  action;          // 0 on, 1 off, 2 toggle
    i64 x1, y1, x2, y2;
};

// Parse an "x,y" corner into coordinates, asserting the range.
static void parsexy(Str s, i64 *x, i64 *y)
{
    Cut xy = cut(s, ',');
    assert(xy.ok);
    *x = parsei64(xy.head);
    *y = parsei64(xy.tail);
    assert(*x >= 0 && *x < dim);
    assert(*y >= 0 && *y < dim);
}

// Parse one instruction: "turn on 0,0 through 2,2", "turn off ..." or
// "toggle ...".
static Cmd parsecmd(Str line)
{
    Str toggle  = {(u8*)"toggle", 6};
    Str turn    = {(u8*)"turn", 4};
    Str on      = {(u8*)"on", 2};
    Str off     = {(u8*)"off", 3};
    Str through = {(u8*)"through ", 8};

    Cmd c = {};
    Cut f = cut(line, ' ');
    assert(f.ok);
    if (f.head == toggle) {
        c.action = 2;
    } else {
        assert(f.head == turn);
        Cut a = cut(f.tail, ' ');
        assert(a.ok);
        if (a.head == on) {
            c.action = 0;
        } else {
            assert(a.head == off);
            c.action = 1;
        }
        f.tail = a.tail;
    }
    Cut p = cut(f.tail, ' ');  // first corner
    assert(p.ok);
    assert(startswith(p.tail, through));
    parsexy(p.head, &c.x1, &c.y1);
    parsexy(cuthead(p.tail, through.len), &c.x2, &c.y2);
    assert(c.x1 <= c.x2 && c.y1 <= c.y2);  // corners come in order
    return c;
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};

    Slice<Cmd> cmds = {};
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c = cut(c.tail, '\n');
        Str line = trim(c.head);
        if (!line.len) {
            continue;  // the empty segment after a final newline
        }
        cmds = push(&scratch, cmds, parsecmd(line));
    }

    u8 *grid = allocbytes(&scratch, dim*dim);
    for (iz i = 0; i < cmds.len; i++) {
        Cmd m = cmds[i];
        for (iz y = m.y1; y <= m.y2; y++) {
            u8 *row = grid + y*dim;
            for (iz x = m.x1; x <= m.x2; x++) {
                if (m.action == 2) {
                    row[x] = !row[x];
                } else {
                    row[x] = m.action == 0;
                }
            }
        }
    }
    for (iz i = 0; i < dim*dim; i++) {
        r.part1 += grid[i];
    }

    i32 *bright = alloc<i32>(&scratch, dim*dim);
    for (iz i = 0; i < cmds.len; i++) {
        Cmd m = cmds[i];
        for (iz y = m.y1; y <= m.y2; y++) {
            i32 *row = bright + y*dim;
            for (iz x = m.x1; x <= m.x2; x++) {
                if (m.action == 0) {
                    row[x]++;
                } else if (m.action == 1) {
                    if (row[x] > 0) {
                        row[x]--;
                    }
                } else {
                    row[x] += 2;
                }
            }
        }
    }
    for (iz i = 0; i < dim*dim; i++) {
        r.part2 += bright[i];
    }
    return r;
}
