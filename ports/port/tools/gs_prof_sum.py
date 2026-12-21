"""gs_prof_sum.py EXACT NATIVE [--window NAME:LO-HI]...: two --gs-prof files' frame times side by side.

For each window of vsyncs (by default the US route's select, 1300-1800, and its fight, 2050-2600), the mean,
median and 95th percentile of frame_us, and the means of the time columns: parse (the DMA walk, VIF and GIF
decode), draw, gpu, vu1, trx, unpack. Prints a table; tools/speed_gate.sh runs it."""
import argparse
import statistics
import sys

TIMES = ('parse_us', 'draw_us', 'gpu_us', 'vu1_us', 'trx_us', 'unpack_us')


def load(path):
    """the file's rows by vsync, each a dict by column name"""
    names, rows = None, {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#'):
                continue
            fields = line.split()
            if names is None:
                names = fields
                continue
            if len(fields) != len(names):
                continue
            row = dict(zip(names, (float(x) for x in fields)))
            rows[int(row['vsync'])] = row
    if names is None:
        sys.exit(f'{path}: no header')
    return rows


def window(text):
    name, _, span = text.partition(':')
    lo, _, hi = span.partition('-')
    try:
        return name, int(lo), int(hi)
    except ValueError:
        raise argparse.ArgumentTypeError(f'{text}: NAME:LO-HI')


def summary(rows, lo, hi):
    frames = [rows[v] for v in range(lo, hi) if v in rows]
    if not frames:
        return None
    times = sorted(r['frame_us'] for r in frames)
    out = {'n': len(frames), 'mean': statistics.mean(times), 'median': statistics.median(times),
           'p95': times[min(len(times) - 1, int(len(times) * 0.95))]}
    for c in TIMES:
        out[c] = statistics.mean(r.get(c, 0.0) for r in frames)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('exact')
    ap.add_argument('native')
    ap.add_argument('--window', type=window, action='append')
    args = ap.parse_args()
    windows = args.window or [('select', 1300, 1800), ('fight', 2050, 2600)]
    sides = (('exact', load(args.exact)), ('native', load(args.native)))
    print(f"{'window':8} {'side':6} {'frames':>6} {'mean':>7} {'median':>7} {'p95':>7}  "
          + ' '.join(f'{c[:-3]:>6}' for c in TIMES) + '   (us a frame)')
    for name, lo, hi in windows:
        got = {}
        for side, rows in sides:
            s = summary(rows, lo, hi)
            got[side] = s
            if s is None:
                print(f'{name:8} {side:6} no frames in {lo}-{hi}')
                continue
            print(f"{name:8} {side:6} {s['n']:6} {s['mean']:7.0f} {s['median']:7.0f} {s['p95']:7.0f}  "
                  + ' '.join(f'{s[c]:6.0f}' for c in TIMES))
        if got['exact'] and got['native']:
            print(f"{name:8} native/exact mean {got['native']['mean'] / got['exact']['mean']:.2f}")


if __name__ == '__main__':
    main()
