// 2026/05: Rhythmic Factory — a fancy microwave.  Buttons append a digit,
// multiply, divide, swap one digit for another, replace the value with
// its octal digits, or backspace.  Part 1 sums the distinct values
// reachable from 0 within three presses; part 2 sums the values reachable
// by any number of presses, where the screen shows at most four digits
// and a button that would overflow does nothing.
// This is free and unencumbered software released into the public domain.

enum Kind : i64 {
    APPEND,   // [A]: append digit A (0 becomes A, since 0*10+A == A)
    MUL,      // [*A]: multiply by A
    DIV,      // [/A]: divide by A, rounded down
    REPLACE,  // [A->B]: replace every digit A with digit B
    OCT,      // [oct]: the digits of the octal representation
    BKSP,     // [bksp]: drop the rightmost digit
};

struct Button {
    Kind kind;
    i64  a;   // digit to append, multiplier, divisor, or digit to replace
    i64  b;   // replacement digit
};

static Button parsebutton(Str s)
{
    assert(s.len >= 3 && s[0] == '[' && s[s.len-1] == ']');
    Str inner = span(s.data+1, s.data+s.len-1);
    Button b  = {};
    if (inner == "oct") {
        b.kind = OCT;
    } else if (inner == "bksp") {
        b.kind = BKSP;
    } else if (inner[0] == '*') {
        b.kind = MUL;
        b.a    = parsei64(cuthead(inner, 1));
        assert(b.a > 0);
    } else if (inner[0] == '/') {
        b.kind = DIV;
        b.a    = parsei64(cuthead(inner, 1));
        assert(b.a > 0);
    } else if (inner.len == 4 && inner[1] == '-' && inner[2] == '>') {
        b.kind = REPLACE;
        b.a    = inner[0] - '0';
        b.b    = inner[3] - '0';
        assert(digit(inner[0]) && digit(inner[3]));
    } else {
        b.kind = APPEND;
        assert(inner.len == 1 && digit(inner[0]));
        b.a = inner[0] - '0';
    }
    return b;
}

static i64 apply(Button btn, i64 v)
{
    i64 r = v;
    switch (btn.kind) {
    case APPEND:
        r = v*10 + btn.a;  // the screen showing 0 becomes just A
        break;
    case MUL:
        r = v * btn.a;
        break;
    case DIV:
        r = v / btn.a;
        break;
    case REPLACE: {
        u8 rev[24];
        iz n = 0;
        do {
            rev[n++] = (u8)('0' + v % 10);
            v /= 10;
        } while (v);
        r = 0;
        while (n) {
            i64 d = rev[--n] - '0';
            r     = r*10 + (d == btn.a ? btn.b : d);
        }
        break;
    }
    case OCT: {
        if (v) {
            u8 rev[24];
            iz n = 0;
            while (v) {
                rev[n++] = (u8)(v & 7);
                v >>= 3;
            }
            r = 0;
            while (n) {
                r = r*10 + rev[--n];
            }
        }
        break;
    }
    case BKSP:
        r = v / 10;  // 0 stays 0, a single digit becomes 0
        break;
    }
    return r;
}

static b32 i64less(i64 *a, i64 *b)
{
    return *a < *b;
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};
    Slice<Button> btns = {};
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c = cut(c.tail, '\n');
        for (Cut t = {.tail=c.head, .ok=1}; t.ok;) {
            t      = cut(t.tail, ' ');
            Str tok = trim(t.head);
            if (tok.len) {
                btns = push(&scratch, btns, parsebutton(tok));
            }
        }
    }
    assert(btns.len);

    // Part 1: every value reachable within three presses of 0.
    Slice<i64> level = {};
    level = push(&scratch, level, (i64)0);
    Slice<i64> all   = {};
    all   = push(&scratch, all, (i64)0);
    for (i64 d = 0; d < 3; d++) {
        Slice<i64> next = {};
        for (iz i = 0; i < level.len; i++) {
            for (iz j = 0; j < btns.len; j++) {
                next = push(&scratch, next, apply(btns[j], level[i]));
            }
        }
        for (iz i = 0; i < next.len; i++) {
            all = push(&scratch, all, next[i]);
        }
        level = next;
    }
    sort(all.data, all.len, i64less, scratch);
    for (iz i = 0; i < all.len; i++) {
        if (!i || all[i] != all[i-1]) {
            r.part1 += all[i];
        }
    }

    // Part 2: any number of presses on a four-digit screen.  A button
    // whose result would exceed four digits does nothing, so the state
    // space is just the values 0 through 9999.
    u8 *reach = alloc<u8>(&scratch, 10000);
    Slice<i64> queue = {};
    queue = push(&scratch, queue, (i64)0);
    reach[0] = 1;
    for (iz head = 0; head < queue.len; head++) {
        i64 v = queue[head];
        for (iz j = 0; j < btns.len; j++) {
            i64 w = apply(btns[j], v);
            if (w > 9999 || reach[w]) {
                continue;
            }
            reach[w] = 1;
            queue    = push(&scratch, queue, w);
        }
    }
    for (i64 v = 0; v < 10000; v++) {
        if (reach[v]) {
            r.part2 += v;
        }
    }
    return r;
}
