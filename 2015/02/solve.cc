// 2015/02: wrapping paper and ribbon for boxes listed as "LxWxH" feet.
// Part 1: surface area plus the area of the smallest side.
// Part 2: ribbon: shortest perimeter around the box, plus the bow,
// which is the box's volume.
// This is free and unencumbered software released into the public domain.

static Answer solve(Str input, Arena)
{
    Answer r = {};
    input = trimright(input);
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c      = cut(c.tail, '\n');
        Cut c1 = cut(c.head, 'x');
        Cut c2 = cut(c1.tail, 'x');
        assert(c1.ok && c2.ok);
        i64 l = parsei64(c1.head);
        i64 w = parsei64(c2.head);
        i64 h = parsei64(c2.tail);
        assert(l > 0 && w > 0 && h > 0);

        i64 lw = l*w, wh = w*h, hl = h*l;
        i64 side = lw < wh ? lw : wh;
        side     = side < hl ? side : hl;
        r.part1 += 2*(lw + wh + hl) + side;

        i64 lo = l < w ? l : w, hi = l < w ? w : l;
        if      (h < lo) { hi = lo; lo = h; }
        else if (h < hi) { hi = h; }
        r.part2 += 2*(lo + hi) + l*w*h;
    }
    return r;
}
