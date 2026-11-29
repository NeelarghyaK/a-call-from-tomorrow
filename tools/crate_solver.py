"""Breadth-first solver for the Storage Bay, using the same rules as the game.

Times: 0 Past, 1 Present, 2 Future. Shifting goes Present -> Future -> Past.
Layout symbols:
  .  floor            #  wall in every time
  r  rubble (Present and Future)      c  cargo / g gate (Past only)
  A  plate, and a hole in the Future  2  plate
  X  steel crate (moves only in the Past)   Y  wooden crate (moves only in the Present)
"""
import sys
from collections import deque

LAYOUT = [
    "........#...",
    "...X....#.Y.",
    "...c...##...",
    "...c...Ag...",
    ".......##r..",
    "........#..2",
    "........#...",
]
if len(sys.argv) > 1:
    LAYOUT = open(sys.argv[1]).read().split()

H, W = len(LAYOUT), len(LAYOUT[0])
MOVABLE = {"X": (True, False, False), "Y": (False, True, False)}
START = (1, 3)
EXIT = (11, 3)
NEXT = {1: 2, 2: 0, 0: 1}
DIRS = [(1, 0), (-1, 0), (0, 1), (0, -1)]
NAMES = ["Past", "Present", "Future"]

plates, start = [], {}
for y, row in enumerate(LAYOUT):
    for x, ch in enumerate(row):
        if ch in "A2":
            plates.append((x, y))
        if ch in "XY":
            start[ch] = (x, y)
IDS = sorted(start)


def sym(c):
    return LAYOUT[c[1]][c[0]]


def inside(c):
    return 0 <= c[0] < W and 0 <= c[1] < H


def obstacle(c, t):
    """Fixed things in the way at time t (not crates, not holes)."""
    s = sym(c)
    if s == "#":
        return True
    if s == "r" and t >= 1:
        return True
    if s in "cg" and t == 0:
        return True
    return False


def hole(c, t):
    return sym(c) == "A" and t == 2


def crate_at(crates, c, t):
    for i, cid in enumerate(IDS):
        if crates[i][t] == c:
            return i
    return None


def walkable(crates, c, t):
    if not inside(c) or obstacle(c, t):
        return False
    i = crate_at(crates, c, t)
    if hole(c, t):
        return i is not None  # a crate in the hole is a bridge
    return i is None


def region(crates, c, t):
    seen = {c}
    q = deque([c])
    while q:
        cur = q.popleft()
        for dx, dy in DIRS:
            n = (cur[0] + dx, cur[1] + dy)
            if n not in seen and walkable(crates, n, t):
                seen.add(n)
                q.append(n)
    return seen


def solved(crates):
    return all(crate_at(crates, p, 1) is not None for p in plates)


def solve():
    crates0 = tuple((start[c],) * 3 for c in IDS)
    first = (1, min(region(crates0, START, 1)), crates0)
    prev = {first: None}
    q = deque([(first, START)])
    while q:
        state, pos = q.popleft()
        t, _, crates = state
        reach = region(crates, pos, t)
        if solved(crates) and t == 1 and EXIT in reach:
            path = []
            while prev[state]:
                state, move = prev[state]
                path.append(move)
            return path[::-1], len(prev)
        moves = []
        # Shift, from any cell that is free in the next time.
        nt = NEXT[t]
        done_regions = set()
        for c in sorted(reach):
            if walkable(crates, c, nt):
                key = min(region(crates, c, nt))
                if key in done_regions:
                    continue
                done_regions.add(key)
                moves.append(((nt, key, crates), c, "shift to %s standing at %s" % (NAMES[nt], c)))
        # Pushes.
        for i, cid in enumerate(IDS):
            if not MOVABLE[cid][t]:
                continue
            c = crates[i][t]
            if hole(c, t):
                continue
            for dx, dy in DIRS:
                stand = (c[0] - dx, c[1] - dy)
                target = (c[0] + dx, c[1] + dy)
                if stand not in reach or not inside(target):
                    continue
                ok = True
                for tt in range(t, 3):
                    if obstacle(target, tt):
                        ok = False
                    j = crate_at(crates, target, tt)
                    if j is not None and j != i:
                        ok = False
                if not ok:
                    continue
                new = list(crates)
                new[i] = tuple(target if tt >= t else crates[i][tt] for tt in range(3))
                new = tuple(new)
                moves.append(((t, min(region(new, stand, t)), new), stand,
                              "%s: push %s from %s to %s" % (NAMES[t], cid, c, target)))
        for nstate, npos, text in moves:
            if nstate not in prev:
                prev[nstate] = (state, text)
                q.append((nstate, npos))
    return None, len(prev)


path, count = solve()
print("states:", count)
if path is None:
    print("NO SOLUTION")
else:
    print("moves:", len(path), " shifts:", sum(1 for m in path if m.startswith("shift")))
    for m in path:
        print("  " + m)
