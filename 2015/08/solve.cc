// 2015/08: string literals, one per line, quoted; the only escapes are
// \\, \" and \xHH.  Part 1: total code length minus total memory length.
// Part 2: re-encode each line as a new literal; the increase in total.
// This is free and unencumbered software released into the public domain.

static b32 hexdigit(u8 c)
{
    return digit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static u64 hexval(u8 c)
{
    return digit(c) ? c - '0' : (c | 32) - 'a' + 10;
}

// Decode the literal on line (quotes included) into mem; return the
// memory length.  Every escape is at least two code characters for one
// memory character, so the decoded size never exceeds the line.
static iz decode(Str line, u8 *mem)
{
    assert(line.len >= 2 && line[0] == '"' && line[line.len - 1] == '"');
    iz n = 0;
    for (iz i = 1; i + 1 < line.len;) {
        u8 c = line[i];
        if (c != '\\') {
            mem[n++] = c;
            i++;
        } else if (line[i+1] == '"' || line[i+1] == '\\') {
            mem[n++] = line[i+1];
            i += 2;
        } else {
            assert(line[i+1] == 'x' && i + 4 < line.len);
            assert(hexdigit(line[i+2]) && hexdigit(line[i+3]));
            mem[n++] = (u8)(hexval(line[i+2])*16 + hexval(line[i+3]));
            i += 4;
        }
    }
    return n;
}

// Encode line (quotes included) as a new string literal and return its
// length: quotes and backslashes double, non-printables become \xHH.
static iz encode(Str line)
{
    iz len = 2;  // the surrounding quotes
    for (iz i = 0; i < line.len; i++) {
        u8 c = line[i];
        if (c == '"' || c == '\\') {
            len += 2;
        } else if (c < 0x20 || c > 0x7e) {
            len += 4;
        } else {
            len++;
        }
    }
    return len;
}

static Answer solve(Str input, Arena scratch)
{
    Answer r = {};
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c      = cut(c.tail, '\n');
        Str line = trim(c.head);
        if (!line.len) {
            continue;  // the empty segment after a final newline
        }
        u8 *mem = allocbytes(&scratch, line.len);
        r.part1 += line.len - decode(line, mem);
        r.part2 += encode(line) - line.len;
    }
    return r;
}
