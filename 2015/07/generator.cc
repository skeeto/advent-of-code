// 2015/07: a few hundred instructions of a random 16-bit circuit, like
// the real puzzle's, with wires a and b among the destinations.
// This is free and unencumbered software released into the public domain.

// Print the wire name encoded by id (see solve.cc's wireid).
static void printwire(u32 id, Buf *b)
{
    if (id < 26) {
        putbyte(b, (u8)('a' + id));
    } else {
        id -= 676;
        putbyte(b, (u8)('a' + id/26));
        putbyte(b, (u8)('a' + id%26));
    }
}

static Str generate(u64 seed, Arena *perm)
{
    u64 rng = seed;
    Buf b(perm, 1<<14);

    u8  used[1352]   = {};
    u32 defined[512] = {};
    iz  ndef         = 0;

    used[0] = 1;  // wire a
    used[1] = 1;  // wire b

    i64 n = randrange(&rng, 300, 380);
    for (i64 i = 0; i < n; i++) {
        u32 id;
        if (i == 0) {
            id = 1;  // b, a constant first, like the real input's
        } else if (i == n-1) {
            id = 0;  // a, last: "NOT b -> a", so part 2 changes it
        } else {
            do {
                if (randrange(&rng, 0, 4)) {  // three in four: two letters
                    id = 676 + (u32)(randrange(&rng, 0, 26)*26
                                     + randrange(&rng, 0, 26));
                } else {
                    id = (u32)randrange(&rng, 0, 26);
                }
            } while (used[id]);
        }
        used[id] = 1;

        // Only a constant is possible before any wire exists.
        i64 act = i == n-1 ? 6 : (ndef ? randrange(&rng, 0, 32) : 0);
        if (act == 0) {
            print(&b, randrange(&rng, 0, 65536));
        } else if (act == 1) {
            printwire(defined[randrange(&rng, 0, ndef)], &b);
        } else if (act < 7) {
            print(&b, (Str){(u8*)"NOT ", 4});
            if (i == n-1) {
                printwire(1, &b);
            } else {
                printwire(defined[randrange(&rng, 0, ndef)], &b);
            }
        } else if (act < 17) {
            if (randrange(&rng, 0, 16)) {
                printwire(defined[randrange(&rng, 0, ndef)], &b);
            } else {
                print(&b, (i64)1);  // a constant left operand, as in the real input
            }
            print(&b, (Str){(u8*)" AND ", 5});
            printwire(defined[randrange(&rng, 0, ndef)], &b);
        } else if (act < 24) {
            if (randrange(&rng, 0, 16)) {
                printwire(defined[randrange(&rng, 0, ndef)], &b);
            } else {
                print(&b, (i64)1);
            }
            print(&b, (Str){(u8*)" OR ", 4});
            printwire(defined[randrange(&rng, 0, ndef)], &b);
        } else if (act < 27) {
            printwire(defined[randrange(&rng, 0, ndef)], &b);
            print(&b, (Str){(u8*)" LSHIFT ", 8});
            print(&b, randrange(&rng, 1, 16));
        } else {
            printwire(defined[randrange(&rng, 0, ndef)], &b);
            print(&b, (Str){(u8*)" RSHIFT ", 8});
            print(&b, randrange(&rng, 1, 16));
        }
        print(&b, (Str){(u8*)" -> ", 4});
        printwire(id, &b);
        putbyte(&b, '\n');
        defined[ndef++] = id;
    }
    return finish(&b);
}
