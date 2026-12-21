"""frame_list.py A B [--show N] [--mask FILE]: two frame lists (the headless program's --frame-list FILE,
port/gpu/gpu_rec.c) compared draw by draw, whatever frames the draws came in: the draws in each, how many differ, the
frames they're in, and the first N differences (5 by default) with a draw on each side. Exits 1 when they differ. The
Z clears the back ends drop (Z lines, a pass's count) are a draw as asked in the list, and only counted here.
--mask FILE: differences known and accepted (port/tools/native_frames_mask.txt), a rule a line, # comments:
  content STATE  draws of that state (its hash, the list's eighth field) compared without what they sample;
  again N        a draw the same (bar its target, and a content state's bar its count) as one of the N before
                 it, either in a frame with a draw of a content state, left out on both sides."""
import difflib
import sys


def read(path):
    draws, frames = [], []
    frame, dropped = -1, 0
    with open(path, encoding="ascii") as f:
        for line in f:
            if line.startswith("F "):
                frame = int(line.split()[1])
            elif line.startswith("D "):
                draws.append(line[2:].rstrip("\n"))
                frames.append(frame)
            elif line.startswith("Z "):
                dropped += int(line.split()[1])
    return draws, frames, dropped


def read_mask(path):
    content, again = set(), 0
    with open(path, encoding="ascii") as f:
        for line in f:
            w = line.split("#", 1)[0].split()
            if not w:
                continue
            if w[0] == "content" and len(w) == 2:
                content.add(w[1].upper())
            elif w[0] == "again" and len(w) == 2:
                again = int(w[1])
            else:
                raise SystemExit(f"{path}: no such rule: {line.strip()}")
    return content, again


def masked(draws, content):
    """the draws, those of the states in content without their last field"""
    out = []
    for d in draws:
        f = d.split()
        out.append(" ".join(f[:-1]) if len(f) == 11 and f[7] in content else d)
    return out


def drop_again(draws, frames, content, n):
    """the draws less those the same (bar the target, the first field) as one of the n before, where either is in a
    frame with a draw of content's states"""
    marked = {frames[i] for i, d in enumerate(draws) if len(d.split()) == 10 and d.split()[7] in content}
    # (a content state's draw by its fields bar the count: drawn twice in a row, it joins one draw)
    rests = [d.split()[1:9] if len(d.split()) == 10 and d.split()[7] in content else d.split()[1:] for d in draws]
    keep = [i for i in range(len(draws))
            if not any(rests[k] == rests[i] and (frames[i] in marked or frames[k] in marked)
                       for k in range(max(0, i - n), i))]
    return [draws[i] for i in keep], [frames[i] for i in keep]


def vsync(frames, i0, i1):
    if i0 < i1:
        return frames[i0]
    return frames[i0 - 1] if 0 < i0 <= len(frames) else "-"


def main():
    args = sys.argv[1:]
    show = 5
    content, again = set(), 0
    if "--show" in args:
        k = args.index("--show")
        show = int(args[k + 1])
        del args[k:k + 2]
    if "--mask" in args:
        k = args.index("--mask")
        content, again = read_mask(args[k + 1])
        del args[k:k + 2]
    if len(args) != 2:
        print(__doc__)
        return 2
    (a, fa, za), (b, fb, zb) = read(args[0]), read(args[1])
    a, b = masked(a, content), masked(b, content)
    left = ""
    if again:
        na, nb = len(a), len(b)
        a, fa = drop_again(a, fa, content, again)
        b, fb = drop_again(b, fb, content, again)
        left = f", {na - len(a)} and {nb - len(b)} left out as drawn again"
    m = difflib.SequenceMatcher(None, a, b, autojunk=False)
    same = 0
    hunks = []
    frames_a, frames_b = set(), set()
    for op, i0, i1, j0, j1 in m.get_opcodes():
        if op == "equal":
            same += i1 - i0
            continue
        hunks.append((op, i0, i1, j0, j1))
        frames_a.update(fa[i0:i1])
        frames_b.update(fb[j0:j1])
    print(f"draws: {len(a)} and {len(b)}, {same} the same; {len(hunks)} differences"
          + left
          + (f" (Z clears the back ends dropped: {za} and {zb})" if za or zb else ""))
    if not hunks:
        return 0
    print(f"frames with differences: {len(frames_a)} in A, {len(frames_b)} in B; first in A "
          f"{min(frames_a) if frames_a else '-'}, in B {min(frames_b) if frames_b else '-'}")
    print("fields: target depth key sx0 sy0 sx1 sy1 state textured n content")
    for op, i0, i1, j0, j1 in hunks[:show]:
        print(f"-- {op}: A {i0}-{i1} (vsync {vsync(fa, i0, i1)}), B {j0}-{j1} (vsync {vsync(fb, j0, j1)})")
        for i in range(i0, min(i1, i0 + 3)):
            print("  A", a[i])
        for j in range(j0, min(j1, j0 + 3)):
            print("  B", b[j])
    return 1


if __name__ == "__main__":
    sys.exit(main())
