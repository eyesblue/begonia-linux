import struct, time, sys
f = open('/dev/input/event2', 'rb')
end = time.time() + float(sys.argv[1])
slot = 0; cur = {}; tid = {}; down = {}; maxf = 0; strokes = []
import select
while time.time() < end:
    r, _, _ = select.select([f], [], [], 0.5)
    if not r: continue
    sec, usec, t, c, v = struct.unpack('llHHi', f.read(24))
    ts = sec + usec / 1e6
    if t == 3 and c == 47: slot = v
    elif t == 3 and c == 57:
        if v == -1:
            if slot in down:
                d = down.pop(slot); p = cur.get(slot, d[1:])
                strokes.append((d[0], ts - d[0], d[1], d[2], p[0], p[1], len(down) + 1))
        else:
            tid[slot] = v; down[slot] = None
    elif t == 3 and c in (53, 54):
        x, y = cur.get(slot, (None, None))
        cur[slot] = (v, y) if c == 53 else (x, v)
    elif t == 0 and c == 0:
        for s in list(down):
            if down[s] is None and cur.get(s, (None, None))[1] is not None:
                down[s] = (ts,) + cur[s]
        maxf = max(maxf, len(down))
t0 = strokes[0][0] if strokes else 0
for s in strokes:
    print('%6.2fs dur=%.2fs (%4d,%4d)->(%4d,%4d) fingers_at_lift=%d' % (s[0] - t0, s[1], s[2], s[3], s[4], s[5], s[6]))
print('strokes', len(strokes), 'max concurrent fingers', maxf)
