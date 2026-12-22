"""build_id.py OUT DIR: the tree's commit (git describe, "-dirty" with changes) as CFJ_BUILD_ID in OUT, for the logs;
CFJ_BUILD_ID from the environment when it's set; "unknown" where there's no git. OUT is written only when it changes."""
import os
import subprocess
import sys


def main():
    out, tree = sys.argv[1], sys.argv[2]
    build = os.environ.get("CFJ_BUILD_ID", "")
    try:
        r = subprocess.run(["git", "-C", tree, "describe", "--always", "--dirty", "--abbrev=7"],
                           capture_output=True, text=True, timeout=30)
        build = build or (r.stdout.strip() if r.returncode == 0 else "")
    except (OSError, subprocess.SubprocessError):
        pass
    build = build or "unknown"
    text = '/* build_id.h  by port/tools/build_id.py */\n#define CFJ_BUILD_ID "%s"\n' % build.replace('"', "")
    try:
        with open(out) as f:
            if f.read() == text:
                return
    except OSError:
        pass
    with open(out, "w") as f:
        f.write(text)


main()
