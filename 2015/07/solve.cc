// 2015/07: Some Assembly Required. A circuit of 16-bit wires driven by
// logic gates; wires resolve to a fixed point. Part 1: what signal is
// ultimately provided to wire a? Part 2: override wire b with that
// signal, reset everything, and re-run.
// This is free and unencumbered software released into the public domain.

// Wire names are one or two lowercase letters, encoded injectively
// into 0..25 (one letter) or 676..1351 (two), so the cells can be a
// flat array.
static u32 wireid(Str s)
{
    assert(s.len >= 1 && s.len <= 2);
    assert(s[0] >= 'a' && s[0] <= 'z');
    if (s.len == 1) {
        return (u32)(s[0] - 'a');
    }
    assert(s[1] >= 'a' && s[1] <= 'z');
    return (u32)(676 + (s[0]-'a')*26 + (s[1]-'a'));
}

// Kinds: 0 const, 1 wire passthrough, 2 AND, 3 OR, 4 LSHIFT,
// 5 RSHIFT, 6 NOT.
struct Inst {
    u32 dst;
    u8  kind;
    u32 a;       // source wire
    u32 b;       // second source wire for AND/OR
    u32 imm;     // constant value or shift amount
    b32 aconst;  // set for AND/OR with a constant left operand: a is
                 // unused and imm is that constant
};

struct Cell {
    u32 value;
    b32  ready;
};

// Parse one instruction: "123 -> x", "x -> y", "NOT x -> y",
// "x AND y -> z", "x OR y -> z", "p LSHIFT 2 -> q", "p RSHIFT 2 -> q".
static Inst parsecmd(Str line)
{
    Str notkw = {(u8*)"NOT", 3};
    Str andkw = {(u8*)"AND", 3};
    Str orkw  = {(u8*)"OR", 2};
    Str lskw  = {(u8*)"LSHIFT", 6};
    Str rskw  = {(u8*)"RSHIFT", 6};

    Inst m = {};
    Str arrow = {(u8*)" -> ", 4};
    Cut ar    = cut(line, arrow);
    assert(ar.ok);
    Str lhs = ar.head;
    m.dst   = wireid(ar.tail);
    assert(lhs.len);

    Cut f1 = cut(lhs, ' ');
    if (!f1.ok) {
        // One token: a constant or a wire passthrough.
        if (digit(lhs[0])) {
            m.kind = 0;
            i64 v  = parsei64(lhs);
            assert(v >= 0 && v <= 65535);  // a 16-bit signal
            m.imm  = (u32)v;
        } else {
            m.kind = 1;
            m.a    = wireid(lhs);
        }
        return m;
    }
    if (f1.head == notkw) {
        Cut w = cut(f1.tail, ' ');
        assert(!w.ok);  // exactly one token after NOT
        m.kind = 6;
        m.a    = wireid(f1.tail);
        return m;
    }
    // First operand: a wire or a constant ("1 AND io -> ip").
    if (digit(f1.head[0])) {
        i64 v = parsei64(f1.head);
        assert(v >= 0 && v <= 65535);  // a 16-bit signal
        m.imm    = (u32)v;
        m.aconst = 1;
    } else {
        m.a = wireid(f1.head);
    }
    Cut op = cut(f1.tail, ' ');
    assert(op.ok);
    Cut rest = cut(op.tail, ' ');
    assert(!rest.ok);  // exactly one token after the operator
    if (op.head == andkw) {
        m.kind = 2;
        m.b    = wireid(op.tail);  // the right operand is a wire
    } else if (op.head == orkw) {
        m.kind = 3;
        m.b    = wireid(op.tail);
    } else if (op.head == lskw) {
        m.kind = 4;
        m.imm  = (u32)parsei64(op.tail);
        assert(m.imm < 16);  // shifting by a full width is undefined
    } else if (op.head == rskw) {
        m.kind = 5;
        m.imm  = (u32)parsei64(op.tail);
        assert(m.imm < 16);
    } else {
        assert(0);
    }
    return m;
}

// Resolve the circuit to a fixed point: a gate provides no signal
// until all of its inputs have one.
static Cell *run(Slice<Inst> insts, Arena *a)
{
    Cell *cells = alloc<Cell>(a, 1352);
    b32 progress = 1;
    while (progress) {
        progress = 0;
        for (iz i = 0; i < insts.len; i++) {
            Inst m = insts[i];
            Cell *d = &cells[m.dst];
            if (d->ready) {
                continue;
            }
            if (m.kind == 0) {
                d->value = m.imm;
                d->ready = 1;
                progress = 1;
            } else if (m.kind == 1) {
                if (cells[m.a].ready) {
                    d->value = cells[m.a].value;
                    d->ready = 1;
                    progress = 1;
                }
            } else if (m.kind == 6) {
                if (cells[m.a].ready) {
                    d->value = (~cells[m.a].value) & 0xffff;
                    d->ready = 1;
                    progress = 1;
                }
            } else if (m.kind == 2 || m.kind == 3) {
                if ((m.aconst || cells[m.a].ready) && cells[m.b].ready) {
                    u32 x = m.aconst ? m.imm : cells[m.a].value;
                    u32 y = cells[m.b].value;
                    d->value = m.kind == 2 ? (x & y) : (x | y);
                    d->ready = 1;
                    progress = 1;
                }
            } else {
                assert(m.kind == 4 || m.kind == 5);
                if (cells[m.a].ready) {
                    d->value = m.kind == 4
                        ? (cells[m.a].value << m.imm) & 0xffff
                        : cells[m.a].value >> m.imm;
                    d->ready = 1;
                    progress = 1;
                }
            }
        }
    }
    return cells;
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};

    Slice<Inst> insts = {};
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c = cut(c.tail, '\n');
        Str line = trim(c.head);
        if (!line.len) {
            continue;  // the empty segment after a final newline
        }
        insts = push(&scratch, insts, parsecmd(line));
    }

    Str awire = {(u8*)"a", 1};
    Str bwire = {(u8*)"b", 1};

    Cell *cells = run(insts, &scratch);
    assert(cells[wireid(awire)].ready);
    r.part1 = cells[wireid(awire)].value;

    // Part 2: wire b takes part 1's signal on wire a, replacing its
    // own source; reset the wires and run again.
    Inst over   = {};
    over.kind   = 0;
    over.imm    = (u32)r.part1;
    over.dst    = wireid(bwire);
    Slice<Inst> insts2 = {};
    insts2 = push(&scratch, insts2, over);
    for (iz i = 0; i < insts.len; i++) {
        if (insts[i].dst != over.dst) {
            insts2 = push(&scratch, insts2, insts[i]);
        }
    }
    Cell *cells2 = run(insts2, &scratch);
    assert(cells2[wireid(awire)].ready);
    r.part2 = cells2[wireid(awire)].value;
    return r;
}
