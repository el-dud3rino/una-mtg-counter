"""Build screens.txt: which simulator frame the watch shows on each video frame.

The edit follows the first Mana Life video (cut to its music): match_old.py
found, for every frame of it, the nearest frame of the two simulator runs
(Tests/sim/video-duel.txt, video-four.txt, a screenshot every 100 ms).
Identical sim frames make that ambiguous, so this picks, among the frames with
the same picture, the first one that does not go back in time. It also works
out from the scripts which button is down at that moment, for the glow.

python timeline.py match.txt SIMOUT > screens.txt
   line: time  run/frame  buttons-down(or -)"""
import hashlib, re, sys
from collections import defaultdict

match, simout = sys.argv[1], sys.argv[2]
RUNS = {"vid-duel": "Tests/sim/video-duel.txt", "vid-four": "Tests/sim/video-four.txt"}
WATCH = (7.5, 40.8)
CUTS = [21.1, 37.5, 38.0, 38.467, 38.933, 39.4, 39.867, 40.333]   # reset "no going back" here
MONTAGE = 37.5

# sim time of each screenshot and press intervals, per run
shot_t, presses = {}, {}
for run, path in RUNS.items():
    t, down, ts, iv = 0, {}, {}, []
    for line in open(path):
        line = line.split("#")[0].split()
        if not line:
            continue
        t = t + int(line[0][1:]) if line[0].startswith("+") else int(line[0])
        if line[1] == "screenshot":
            ts[int(line[2][1:])] = t
        elif line[1] == "press":
            down[line[2]] = t
        elif line[1] == "release":
            iv.append((line[2], down.pop(line[2]), t))
    shot_t[run], presses[run] = ts, iv

# frames with the same picture
digest, same = {}, defaultdict(list)
for run in RUNS:
    for i in sorted(shot_t[run]):
        h = hashlib.md5(open(f"{simout}/{run}/f{i:05d}.png", "rb").read()).hexdigest()
        digest[(run, i)] = h
        same[(run, h)].append(i)

rows = []
for line in open(match):
    t, name, _ = line.split()
    rows.append([float(t), name.split("/")[0], int(name.split("/")[1][1:])])

# drop flickers of one or two frames (cross-fades in the old video)
runs, i = [], 0
while i < len(rows):
    j = i
    while j < len(rows) and rows[j][1:] == rows[i][1:]:
        j += 1
    runs.append((i, j))
    i = j
for k, (a, b) in enumerate(runs):
    if b - a <= 2 and 0 < k < len(runs) - 1:
        for r in range(a, b):
            rows[r][1:] = rows[runs[k - 1][0]][1:]

prev, last, st, st_end = {}, None, 0, 0
for t, run, i in rows:
    if not (WATCH[0] <= t < WATCH[1]):
        continue
    if any(abs(t - c) < 0.02 for c in CUTS):
        prev = {}
    cands = same[(run, digest[(run, i)])]
    p = prev.get(run, -1)
    later = [c for c in cands if c >= p]
    pick = min(later) if later else p
    prev[run] = pick
    if (run, digest[(run, pick)]) != last:          # new picture: the sim clock jumps to it
        end = pick
        while digest.get((run, end + 1)) == digest[(run, pick)]:
            end += 1
        st, st_end = shot_t[run][pick], shot_t[run][end]
    else:                                             # same picture: run on through its block
        st = min(st + 1000 / 30, st_end)
    last = (run, digest[(run, pick)])
    btn = "-"
    if t < MONTAGE:
        down = sorted({b for b, a, r in presses[run] if a - 40 <= st <= r + 100})
        btn = ",".join(down) or "-"
    print(f"{t:.3f} {run}/f{pick:05d} {btn}")
