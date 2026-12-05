// 2015/01: follow ( and ) up and down floors
// Part 1: the final floor. Part 2: 1-based position of the first move
// into the basement (floor -1), or 0 if never.
// This is free and unencumbered software released into the public domain.

static Answer solve(Str input, Arena)
{
    Answer r = {};
    input = trimright(input);
    for (iz i = 0; i < input.len; i++) {
        switch (input[i]) {
        case '(': r.part1++; break;
        case ')': r.part1--; break;
        default:  assert(0);
        }
        if (!r.part2 && r.part1==-1) {
            r.part2 = i + 1;
        }
    }
    return r;
}
