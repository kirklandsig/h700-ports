"""What a run looked like on the screen: timeline.py <folder> [from-to seconds of the log] [step seconds]

The folder holds trace.bin, which the program writes with RL_TRACE=<path>/trace.bin, and what it printed as log.txt. Needs numpy."""
import os, re, sys
import numpy as np

REFRESH = 16.6727   # ms
MARKS = dict(GL_SWAP=16, GL_SWAPPED=17, FLIPPED=28, GAME_RING=40, GAME_RINGED=41, GP_SLEEP=42, GP_WAKE=43, GP_PRESENT=46, GP_PRESENTED=47, GAME_IDLE=48, GAME_BUSY=49)   # src/trace.h
CPU = 64   # + the thread's number


class Trace:
    def __init__(self, folder):
        a = np.fromfile(os.path.join(folder, 'trace.bin'), dtype=[('at', '<u4'), ('kind', '<u2'), ('value', '<u2')])
        a = a[a['kind'] != 0]
        d = np.diff(a['at'].astype(np.int64))
        d = (d + 2**31) % 2**32 - 2**31
        t = np.concatenate([[0], np.cumsum(d)]) / 3000.0
        log = open(os.path.join(folder, 'log.txt'), 'rb').read().decode('latin1')
        start = re.search(r'\[\s*([\d.]+) trace ', log)
        t += 1000 * float(start[1]) if start else 0
        o = np.argsort(t, kind='stable')
        self.at, self.kind, self.value = t[o], a['kind'][o], a['value'][o]
        self.threads = [(int(m[1]), m[2]) for m in re.finditer(r'H2TRACE thread (\d+) id \d+ name (.*)', log)]

    def times(self, mark):
        return self.at[self.kind == MARKS[mark]]

    def spans(self, begin, end):
        out, start = [], None
        for j in np.nonzero((self.kind == MARKS[begin]) | (self.kind == MARKS[end]))[0]:
            if self.kind[j] == MARKS[begin]:
                start = self.at[j]
            elif start is not None:
                out.append((start, self.at[j]))
                start = None
        return np.array(out).reshape(-1, 2)

    def cpu(self, a, b):
        """ms of processor time that each thread used from a to b, the busiest first"""
        out = []
        for number, name in self.threads:
            v = self.value[(self.kind == CPU + number) & (self.at >= a) & (self.at <= b)].astype(int)
            out.append((float((np.diff(v) % 65536).sum()) * .016384, name))
        return sorted(out, reverse=True)


trace = Trace(sys.argv[1])
flips, made = trace.times('FLIPPED'), trace.times('GP_PRESENT')
draws = trace.value[trace.kind == MARKS['GP_PRESENT']]
spent = {'idle': trace.spans('GAME_IDLE', 'GAME_BUSY'), 'ring': trace.spans('GAME_RING', 'GAME_RINGED'), 'gp sleeps': trace.spans('GP_SLEEP', 'GP_WAKE'),
         'hands over': trace.spans('GP_PRESENT', 'GP_PRESENTED'), 'swap': trace.spans('GL_SWAP', 'GL_SWAPPED')}
low, high = (1000 * float(s) for s in sys.argv[2].split('-')) if len(sys.argv) > 2 else (flips[0], flips[-1])
step = 1000 * float(sys.argv[3]) if len(sys.argv) > 3 else high - low
for a in np.arange(low, high - 10, step):
    b = min(high, a + step)
    on = np.diff(flips[(flips >= a) & (flips < b)])   # how long each picture was on the screen
    n = len(on)
    if n < 3:
        continue
    refreshes = np.clip(np.rint(on / REFRESH).astype(int), 0, 9)
    d = draws[(made >= a) & (made < b)]
    covered = ' '.join(f'{name} {np.clip(np.minimum(s[:, 1], b) - np.maximum(s[:, 0], a), 0, None).sum() / n:.1f}' for name, s in spent.items())
    cpu = ' '.join(f'{name} {ms / n:.1f}' for ms, name in trace.cpu(a, b)[:8] if ms / n > .25)
    print(f'{a/1000:6.1f}-{b/1000:6.1f}s {1000 * n / on.sum():5.1f}/s ' + ' '.join(f'{i}x{x}' for i, x in enumerate(np.bincount(refreshes)) if x)
          + f' | >33.4 ms: {100 * (refreshes > 2).mean():.1f}% | draws {np.median(d) if len(d) else 0:.0f} max {d.max() if len(d) else 0} | a picture: {covered} | cpu {cpu}')
