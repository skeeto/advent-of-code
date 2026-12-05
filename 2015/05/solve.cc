// 2015/05: count the nice strings, under the old rules (three vowels,
// a doubled letter, no ab/cd/pq/xy) and under the new ones (a pair
// appearing twice without overlapping, a letter repeating with one
// letter between).
// This is free and unencumbered software released into the public domain.

// A nice string, old rules: at least three vowels, a doubled letter,
// and none of the forbidden pairs.
static b32 nice1(Str s)
{
    iz   vowels = 0;
    b32  twice  = 0;
    for (iz i = 0; i < s.len; i++) {
        u8 c = s[i];
        if (c=='a' || c=='e' || c=='i' || c=='o' || c=='u') {
            vowels++;
        }
        if (i + 1 < s.len) {
            u8 d = s[i+1];
            if (d == c) {
                twice = 1;
            }
            if ((c=='a' && d=='b') || (c=='c' && d=='d') ||
                (c=='p' && d=='q') || (c=='x' && d=='y')) {
                return 0;
            }
        }
    }
    return vowels >= 3 && twice;
}

// A nice string, new rules: some two-letter pair occurs twice without
// overlapping (aaa's aa's overlap, so they don't count), and some
// letter repeats with exactly one letter between.
static b32 nice2(Str s)
{
    b32 pair = 0;
    for (iz i = 0; i + 3 < s.len && !pair; i++) {
        for (iz j = i + 2; j + 1 < s.len; j++) {
            if (s[i]==s[j] && s[i+1]==s[j+1]) {
                pair = 1;
                break;
            }
        }
    }
    if (!pair) {
        return 0;
    }
    for (iz i = 0; i + 2 < s.len; i++) {
        if (s[i] == s[i+2]) {
            return 1;
        }
    }
    return 0;
}

static Answer solve(Str input, Arena)
{
    Answer r = {};
    for (Cut c = {.tail=input, .ok=1}; c.ok;) {
        c = cut(c.tail, '\n');
        Str line = trim(c.head);
        if (!line.len) {
            continue;  // the empty segment after a final newline
        }
        r.part1 += nice1(line);
        r.part2 += nice2(line);
    }
    return r;
}
