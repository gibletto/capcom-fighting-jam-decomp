#!/usr/bin/env python3
"""update_gate.py WORK [PACKAGE]: cfj_setup.sh's installs and --update against a test release key, in update_gate.sh's
container (the port at /port, read-only). Each case runs the installer on a card folder of its own making and checks
what it did: good packages go in and keep the player's files; packages with names they may not write, links,
special files, a wrong signature, an older version or an HTTP step on the way are refused, with nothing on the card
changed and nothing written outside it. Everything runs twice: with the system's GNU tools, and with BusyBox's.
With PACKAGE (a real cfj-mister-VERSION.tar.gz in WORK), that package too: installed from beside the script, signed
with the test key and installed by --update, refused by the release key's cfj_verify, and uninstalled, the player's
files kept throughout. Its own cfj_verify is the MiSTer's (ARM), so x86 builds stand in for it here.
"""
import gzip
import hashlib
import http.server
import io
import os
import re
import shutil
import ssl
import subprocess
import sys
import tarfile
import threading

PORT = '/port'
SETUP = PORT + '/tools/mister/cfj_setup.sh'
HTTPS = 'https://127.0.0.1:8443'
HTTP = 'http://127.0.0.1:8080'
PLAYER = {  # the player's files on the card, never to be replaced or removed
    'games/cfj/cfj.cfg': b'version = us\n',
    'games/cfj/env.txt': b'PND_CPU_MHZ=800\n',
    'games/cfj/cfj_memcard1.ps2': b'card' * 64,
    'games/cfj/cfj_backup.bin': b'backup' * 16,
    'games/cfj/us/SLUS_209.50': b'disc',
    'games/cfj/arcade/fghtjam.zip': b'zip',
}

work = os.path.abspath(sys.argv[1])
results = []


def run(cmd, **kw):
    return subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **kw)


def must(cmd, **kw):
    r = run(cmd, **kw)
    if r.returncode != 0:
        sys.exit('update_gate: %s failed:\n%s' % (' '.join(cmd), r.stdout))
    return r.stdout


def report(name, ok, why=''):
    results.append(ok)
    print('%s: %s%s' % (name, 'pass' if ok else 'FAIL', '' if ok else ' (%s)' % why), flush=True)


# ---- the tools: the signer, and cfj_verify with the test key, with another key, with none and with the release
# key (tools/mister/update_key.pub's, when it has one) ----


def release_key():
    keys = [l.strip() for l in open(PORT + '/tools/mister/update_key.pub') if re.fullmatch(r'[0-9a-f]{64}', l.strip())]
    return keys[0] if len(keys) == 1 else None


def build_tools():
    t = work + '/tools'
    os.makedirs(t, exist_ok=True)
    mc = PORT + '/port/ext/monocypher'
    inc = ['-I', mc, '-I', PORT + '/port/mister']
    must(['gcc', '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror'] + inc +
         [PORT + '/tools/mister/release_sign.c', mc + '/monocypher.c', '-o', t + '/release_sign'])
    keys = {}
    for k in ('test', 'other'):
        if os.path.exists(t + '/' + k + '.key'):
            os.remove(t + '/' + k + '.key')
        keys[k] = must([t + '/release_sign', 'key', t + '/' + k + '.key']).strip()
        assert must([t + '/release_sign', 'public', t + '/' + k + '.key']).strip() == keys[k]
    builds = [('cfj_verify', keys['test']), ('cfj_verify_other', keys['other']), ('cfj_verify_none', None)]
    if release_key() is not None:
        builds.append(('cfj_verify_release', release_key()))
    for name, key in builds:
        d = ['-DCFJ_UPDATE_KEY="%s"' % key] if key else []
        must(['gcc', '-std=gnu11', '-O2', '-Wall', '-Wextra', '-Werror'] + inc + d +
             [PORT + '/port/mister/update_verify.c', mc + '/monocypher.c', '-o', t + '/' + name])
    return t


def sign(tools, pkg, key='test'):
    must([tools + '/release_sign', 'sign', tools + '/' + key + '.key', pkg])


# ---- packages: package.sh's, from a stand-in build; and crafted ones ----

def make_package(tools, version, out, verify='cfj_verify'):
    b = work + '/build-' + version
    shutil.rmtree(b, ignore_errors=True)
    os.makedirs(b + '/licenses')
    for p in ('arcade', 'us', 'jp', 'eu'):
        with open(b + '/cfj_mister_' + p, 'w') as f:
            f.write('#!/bin/sh\necho %s %s\n' % (p, version))
    shutil.copy(tools + '/' + verify, b + '/cfj_verify')
    for n in ('LICENSE.txt', 'licenses/monocypher.md'):
        with open(b + '/' + n, 'w') as f:
            f.write('licence\n')
    with open(b + '/MiSTer_CFJ', 'w') as f:
        f.write('wrapper %s\n' % version)
    os.makedirs(out, exist_ok=True)
    must(['sh', PORT + '/tools/mister/package.sh', version, b, out], env=dict(os.environ, WRAPPER=b + '/MiSTer_CFJ'))
    return out + '/cfj-mister-%s.tar.gz' % version


def entries(pkg):
    """a package's members as (name, type, data, link) in order, a program's name with a * after it"""
    out = []
    with tarfile.open(pkg, 'r:gz') as t:
        for m in t.getmembers():
            data = t.extractfile(m).read() if m.isfile() else b''
            out.append((m.name + ('*' if m.isfile() and m.mode & 0o100 else ''), m.type, data, m.linkname))
    return out


def write_tar(path, members):
    buf = io.BytesIO()
    with tarfile.open(fileobj=buf, mode='w', format=tarfile.GNU_FORMAT) as t:
        for name, kind, data, link in members:
            run = name.endswith('*')
            i = tarfile.TarInfo(name[:-1] if run else name)
            i.type = kind
            i.mode = 0o755 if kind == tarfile.DIRTYPE or run else 0o644
            i.linkname = link
            if kind in (tarfile.REGTYPE, tarfile.AREGTYPE):
                i.size = len(data)
                t.addfile(i, io.BytesIO(data))
            else:
                t.addfile(i)
    with open(path, 'wb') as f:
        f.write(gzip.compress(buf.getvalue(), mtime=0))


def manifest_line(path, data):
    return hashlib.sha256(data).hexdigest().encode() + b'  ' + path + b'\n'


def with_manifest_extra(good, path, line=None, data=b'x\n'):
    """the good package with MANIFEST listing one more file under path (its line as given, if given), the file
    itself in the tar at a harmless name: so that the MANIFEST's check is what refuses it"""
    ms = entries(good)
    out = []
    for name, kind, d, link in ms:
        if name == './games/cfj/MANIFEST':
            d = d + (line if line is not None else manifest_line(path, data))
        out.append((name, kind, d, link))
    out.append(('./games/cfj/extra.txt', tarfile.REGTYPE, data, ''))
    return out


# ---- the servers: HTTPS (the test CA's certificate) and HTTP, the same files ----

class Files(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *a, **kw):
        super().__init__(*a, directory=work + '/srv', **kw)

    def log_message(self, *a):
        pass

    def do_GET(self):
        for pre, to in (('/redir/', HTTP + '/dl/'), ('/hop/', HTTPS + '/dl/')):
            if self.path.startswith(pre):
                self.send_response(302)
                self.send_header('Location', to + self.path[len(pre):])
                self.send_header('Content-Length', '0')
                self.end_headers()
                return
        super().do_GET()


def serve():
    ca = work + '/ca'
    os.makedirs(ca, exist_ok=True)
    if not os.path.exists(ca + '/cert.pem'):
        must(['openssl', 'req', '-x509', '-newkey', 'ec', '-pkeyopt', 'ec_paramgen_curve:prime256v1', '-nodes',
              '-keyout', ca + '/key.pem', '-out', ca + '/cert.pem', '-days', '2', '-subj', '/CN=127.0.0.1',
              '-addext', 'subjectAltName=IP:127.0.0.1'])
    shutil.copy(ca + '/cert.pem', '/usr/local/share/ca-certificates/cfj-gate.crt')
    must(['update-ca-certificates'])
    s = http.server.ThreadingHTTPServer(('127.0.0.1', 8443), Files)
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.load_cert_chain(ca + '/cert.pem', ca + '/key.pem')
    s.socket = ctx.wrap_socket(s.socket, server_side=True)
    p = http.server.ThreadingHTTPServer(('127.0.0.1', 8080), Files)
    for x in (s, p):
        threading.Thread(target=x.serve_forever, daemon=True).start()


def release(name, url):
    """srv/NAME.json: a newest release in GitHub's form, its one package at url"""
    with open(work + '/srv/' + name + '.json', 'w') as f:
        f.write('{"tag_name":"x","assets":[{"name":"%s","browser_download_url":"%s"}]}\n' % (url.rsplit('/', 1)[1], url))
    return HTTPS + '/' + name + '.json'


# ---- the card ----

def snapshot(fat):
    """each file's bytes below fat but the logs', and a folder's mark"""
    out = {}
    for root, dirs, files in os.walk(fat):
        rel = os.path.relpath(root, fat)
        if rel.startswith('games/cfj/logs'):
            continue
        out[rel + '/'] = None
        for n in files:
            p = os.path.join(root, n)
            out[os.path.relpath(p, fat)] = os.readlink(p) if os.path.islink(p) else open(p, 'rb').read()
    return out


def outside():
    """what's in WORK/outside, the folder beside the card that nothing may write"""
    return sorted(os.listdir(work + '/outside')) + sorted(os.listdir('/tmp/cfj-gate-abs'))


def new_card(tag):
    fat = work + '/fat-' + tag
    shutil.rmtree(fat, ignore_errors=True)
    for d in ('pinedra/lib', 'pinedra/config', 'games/cfj/us', 'games/cfj/arcade', 'Scripts'):
        os.makedirs(fat + '/' + d)
    for n, b in (('pinedra/lib/libGL.so.1', b'gl'), ('pinedra/config/Pinedra Collection.rbf', b'rbf'),
                 ('pinedra/VERSIONS', b'release 20261207\ncore 0.12.0\ndriver 0.4.1\n'),
                 ('MiSTer.ini', b'[MiSTer]\nvideo_mode=8\n')):
        with open(fat + '/' + n, 'wb') as f:
            f.write(b)
    return fat


def setup(fat, args, path_env, latest=None, script=None):
    env = dict(os.environ, CFJ_FAT=fat, PATH=path_env)
    env.pop('CFJ_LATEST', None)
    if latest:
        env['CFJ_LATEST'] = latest
    return run(['bash', script or fat + '/Scripts/cfj_setup.sh'] + args, env=env, timeout=300)


def refused(name, fat, args, path_env, latest=None, script=None, want=None):
    before, out0 = snapshot(fat), outside()
    r = setup(fat, args, path_env, latest, script)
    after, out1 = snapshot(fat), outside()
    why = []
    if r.returncode == 0:
        why.append('exit 0')
    if 'Nothing was changed.' not in r.stdout:
        why.append('no refusal')
    if want and want not in r.stdout:
        why.append('not "%s"' % want)
    if before != after:
        changed = sorted(k for k in set(before) | set(after) if before.get(k) != after.get(k))
        why.append('card changed: %s' % ', '.join(changed[:4]))
    if out0 != out1:
        why.append('written outside: %s' % ', '.join(sorted(set(out1) - set(out0))))
    report(name, not why, '; '.join(why) + ' | ' + r.stdout.strip().replace('\n', ' / ')[-300:])


def installed(name, fat, args, path_env, version, latest=None, script=None):
    player0 = {p: open(fat + '/' + p, 'rb').read() for p in PLAYER if os.path.exists(fat + '/' + p)}
    r = setup(fat, args, path_env, latest, script)
    why = []
    if r.returncode != 0:
        why.append('exit %d' % r.returncode)
    v = open(fat + '/games/cfj/VERSION').read().strip() if os.path.exists(fat + '/games/cfj/VERSION') else None
    if v != version:
        why.append('VERSION %s' % v)
    for p, b in player0.items():
        if not os.path.exists(fat + '/' + p) or open(fat + '/' + p, 'rb').read() != b:
            why.append('%s changed' % p)
    us = fat + '/games/cfj/bin/cfj_mister_us'
    if not os.path.exists(us) or open(us).read() != '#!/bin/sh\necho us %s\n' % version:
        why.append('bin/cfj_mister_us not the new one')
    report(name, not why, '; '.join(why) + ' | ' + r.stdout.strip().replace('\n', ' / ')[-300:])


# ---- the cases ----

def cases(tag, path_env, tools, pk):
    fat = new_card(tag)
    srv = work + '/srv'

    # a first install from a package beside the script, then the player's files on the card
    installed(tag + ' install 1.0.0', fat, [pk['1.0.0']], path_env, '1.0.0', script=SETUP)
    for p, b in PLAYER.items():
        os.makedirs(os.path.dirname(fat + '/' + p), exist_ok=True)
        with open(fat + '/' + p, 'wb') as f:
            f.write(b)

    # local packages with names they may not write: each refused whole, the card as it was
    good = pk['1.0.0']
    bad = work + '/bad.tar.gz'
    for label, path in (('climbs out', b'../outside/evil'), ('from /', b'/tmp/cfj-gate-abs/evil'),
                        ('climbs from games/cfj', b'games/cfj/../../outside/evil'),
                        ('./ inside', b'games/cfj/./bin/evil'), ('trailing dot', b'games/cfj/bin/cfj_mister_us.'),
                        ('trailing space', b'games/cfj/bin/evil '), ('leading space', b'games/cfj/ evil'),
                        ('not ASCII', 'games/cfj/caf\u00e9.txt'.encode()), ('hidden', b'games/cfj/.update/evil'),
                        ('the settings', b'games/cfj/cfj.cfg'), ('the settings, other case', b'games/cfj/CFJ.CFG'),
                        ('env.txt', b'games/cfj/env.txt'), ('the card', b'games/cfj/cfj_memcard1.ps2'),
                        ('the backup', b'games/cfj/cfj_backup.bin'), ('a log', b'games/cfj/logs/install.log'),
                        ('the disc folder', b'games/cfj/us/SLUS_209.50'), ('the arcade data', b'games/cfj/Arcade/x'),
                        ('another game', b'games/other/evil'), ('another script', b'Scripts/evil.sh'),
                        ('another menu entry', b'_Other/Evil.mgl'), ('the menu core', b'menu.rbf'),
                        ('MiSTer itself', b'MiSTer'), ('the MANIFEST', b'games/cfj/MANIFEST'),
                        ('a backslash', b'games/cfj/a\\b'), ('a double slash', b'games/cfj//evil'),
                        ('a line end', b'games/cfj/evil\n../outside/evil2')):
        write_tar(bad, with_manifest_extra(good, path))
        refused('%s manifest: %s' % (tag, label), fat, [bad], path_env, want='may not write')
    for label, line in (('one space', b'%s games/cfj/evil\n' % (b'0' * 64)),
                        ('no hash', b'games/cfj/evil\n'), ('a CR', manifest_line(b'games/cfj/evil', b'x\n')[:-1] + b'\r\n')):
        write_tar(bad, with_manifest_extra(good, b'games/cfj/evil', line=line))
        refused('%s manifest: %s' % (tag, label), fat, [bad], path_env, want='may not write')

    # tar members that are links, special files or names that leave the folder
    for label, extra in (('symlink', [('./games/cfj/bin/link', tarfile.SYMTYPE, b'', '/tmp/cfj-gate-abs'),
                                      ('./games/cfj/bin/link/evil', tarfile.REGTYPE, b'x', '')]),
                         ('symlink out', [('./games', tarfile.SYMTYPE, b'', '../outside')]),
                         ('hard link', [('./games/cfj/bin/hard', tarfile.LNKTYPE, b'', '/etc/passwd')]),
                         ('fifo', [('./games/cfj/bin/fifo', tarfile.FIFOTYPE, b'', '')]),
                         ('char device', [('./games/cfj/bin/dev', tarfile.CHRTYPE, b'', '')]),
                         ('.. member', [('../outside/evil', tarfile.REGTYPE, b'x', '')]),
                         ('absolute member', [('/tmp/cfj-gate-abs/evil', tarfile.REGTYPE, b'x', '')]),
                         ('line end in a name', [('./games/cfj/a\n../../outside/evil', tarfile.REGTYPE, b'x', '')])):
        ms = entries(good)
        # first in the tar, so a tar that wrote it would have done so before any check could stop it
        write_tar(bad, ms[:1] + extra + ms[1:])
        refused('%s tar: %s' % (tag, label), fat, [bad], path_env, want="isn't this game's")
    write_tar(bad, [m for m in entries(good) if m[0] != './games/cfj/MANIFEST'])
    refused('%s tar: no MANIFEST' % tag, fat, [bad], path_env)
    damaged = [(n, k, (d + b'!' if n == './games/cfj/bin/cfj_mister_us*' else d), l) for n, k, d, l in entries(good)]
    write_tar(bad, damaged)
    refused('%s tar: a file damaged' % tag, fat, [bad], path_env)

    # --update: the newest release fetched from the test server
    def put(pkg, name=None, sig=True, sig_from=None):
        name = name or os.path.basename(pkg)
        shutil.copy(pkg, srv + '/dl/' + name)
        if os.path.exists(srv + '/dl/' + name + '.sig'):
            os.remove(srv + '/dl/' + name + '.sig')
        if sig:
            shutil.copy((sig_from or pkg) + '.sig', srv + '/dl/' + name + '.sig')
        return name

    put(pk['1.1.0'])
    installed(tag + ' update to 1.1.0', fat, ['--update'], path_env, '1.1.0',
              latest=release('good', HTTPS + '/dl/cfj-mister-1.1.0.tar.gz'))
    r = setup(fat, ['--update'], path_env, release('good', HTTPS + '/dl/cfj-mister-1.1.0.tar.gz'))
    report(tag + ' update: the same version', r.returncode == 0 and 'is the newest release' in r.stdout, r.stdout[-200:])
    put(pk['1.0.0'])
    refused(tag + ' update: an older version', fat, ['--update'], path_env,
            release('older', HTTPS + '/dl/cfj-mister-1.0.0.tar.gz'), want='older than')
    put(pk['1.2.0'], sig=False)
    with open(srv + '/dl/cfj-mister-1.2.0.tar.gz.sig', 'w') as f:
        s = open(pk['1.2.0'] + '.sig').read()
        f.write(('0' if s[0] != '0' else '1') + s[1:])
    refused(tag + ' update: a signature changed', fat, ['--update'], path_env,
            release('r12', HTTPS + '/dl/cfj-mister-1.2.0.tar.gz'), want='signature is wrong')
    put(pk['1.2.0'], sig_from=pk['1.2.0-other'])
    refused(tag + ' update: another key', fat, ['--update'], path_env,
            release('r12', HTTPS + '/dl/cfj-mister-1.2.0.tar.gz'), want='signature is wrong')
    put(pk['1.1.0'], name='cfj-mister-1.3.0.tar.gz')
    refused(tag + ' update: a release renamed', fat, ['--update'], path_env,
            release('r13', HTTPS + '/dl/cfj-mister-1.3.0.tar.gz'), want='signature is wrong')
    put(pk['1.2.0'], sig=False)
    refused(tag + ' update: no signature', fat, ['--update'], path_env,
            release('r12', HTTPS + '/dl/cfj-mister-1.2.0.tar.gz'), want='download failed')
    put(pk['1.2.0'])
    refused(tag + ' update: a redirect to HTTP', fat, ['--update'], path_env,
            release('redir', HTTPS + '/redir/cfj-mister-1.2.0.tar.gz'), want='download failed')
    refused(tag + ' update: the releases over HTTP', fat, ['--update'], path_env, HTTP + '/r12.json',
            want='releases could not be read')
    refused(tag + ' update: a package over HTTP', fat, ['--update'], path_env,
            release('plain', HTTP + '/dl/cfj-mister-1.2.0.tar.gz'), want='no MiSTer package')
    put(pk['1.4.0-climbs'])
    refused(tag + ' update: signed, but climbs out', fat, ['--update'], path_env,
            release('r14', HTTPS + '/dl/cfj-mister-1.4.0.tar.gz'), want='may not write')
    swaps = [('cfj_verify_none', 'no key built in', 'releases'), (None, 'no cfj_verify', 'releases')]
    if os.path.exists(tools + '/cfj_verify_release'):
        swaps.append(('cfj_verify_release', 'the release key, a test-signed package', 'signature is wrong'))
    for verify, label, want in swaps:
        keep = fat + '/games/cfj/bin/cfj_verify'
        shutil.copy(keep, work + '/verify.keep')
        if verify:
            shutil.copy(tools + '/' + verify, keep)
        else:
            os.remove(keep)
        refused(tag + ' update: ' + label, fat, ['--update'], path_env,
                release('r12', HTTPS + '/dl/cfj-mister-1.2.0.tar.gz'), want=want)
        shutil.copy(work + '/verify.keep', keep)
    installed(tag + ' update to 1.2.0 (an HTTPS redirect)', fat, ['--update'], path_env, '1.2.0',
              latest=release('hop', HTTPS + '/hop/cfj-mister-1.2.0.tar.gz'))

    # uninstall: the game's files gone, the player's kept
    r = setup(fat, ['--uninstall'], path_env)
    gone = not os.path.exists(fat + '/games/cfj/bin/cfj_mister_us') and not os.path.exists(fat + '/MiSTer_CFJ')
    kept = all(open(fat + '/' + p, 'rb').read() == b for p, b in PLAYER.items())
    report(tag + ' uninstall', r.returncode == 0 and gone and kept, 'gone %s kept %s: %s' % (gone, kept, r.stdout[-200:]))


def real_cases(tag, path_env, tools, real):
    """a real package: its version from its name, its files from its MANIFEST"""
    version = re.fullmatch(r'cfj-mister-(.+)\.tar\.gz', os.path.basename(real)).group(1)
    name = os.path.basename(real)
    fat = new_card(tag + '-real')
    srv = work + '/srv'

    def check(label, args, latest=None, script=None):
        player0 = {p: open(fat + '/' + p, 'rb').read() for p in PLAYER if os.path.exists(fat + '/' + p)}
        r = setup(fat, args, path_env, latest, script)
        why = [] if r.returncode == 0 else ['exit %d' % r.returncode]
        v = open(fat + '/games/cfj/VERSION').read().strip() if os.path.exists(fat + '/games/cfj/VERSION') else None
        if v != version:
            why.append('VERSION %s' % v)
        listed = [l.split('  ', 1)[1] for l in open(fat + '/games/cfj/MANIFEST').read().splitlines()] \
            if os.path.exists(fat + '/games/cfj/MANIFEST') else []
        missing = [p for p in listed if not os.path.isfile(fat + '/' + p)]
        if not listed or missing:
            why.append('MANIFEST %d files, missing %s' % (len(listed), ', '.join(missing[:3])))
        for p, b in player0.items():
            if not os.path.exists(fat + '/' + p) or open(fat + '/' + p, 'rb').read() != b:
                why.append('%s changed' % p)
        report(label, not why, '; '.join(why) + ' | ' + r.stdout.strip().replace('\n', ' / ')[-300:])

    check('%s real: install %s' % (tag, version), [real], script=SETUP)
    for p, b in PLAYER.items():
        os.makedirs(os.path.dirname(fat + '/' + p), exist_ok=True)
        with open(fat + '/' + p, 'wb') as f:
            f.write(b)
    check('%s real: install again over the player\'s files' % tag, [real])
    # --update, the package signed with the test key: the installed cfj_verify is ARM, the test key's x86 stands in
    shutil.copy(real, srv + '/dl/' + name)
    shutil.copy(real + '.sig', srv + '/dl/' + name + '.sig')
    verify = fat + '/games/cfj/bin/cfj_verify'
    shutil.copy(verify, work + '/real-verify.keep')
    shutil.copy(tools + '/cfj_verify', verify)
    check('%s real: --update --force, test-signed' % tag, ['--update', '--force'], release('real', HTTPS + '/dl/' + name))
    if os.path.exists(tools + '/cfj_verify_release'):
        shutil.copy(tools + '/cfj_verify_release', verify)
        refused('%s real: --update --force, test-signed, the release key' % tag, fat, ['--update', '--force'], path_env,
                release('real', HTTPS + '/dl/' + name), want='signature is wrong')
    r = setup(fat, ['--uninstall'], path_env)
    gone = not os.path.exists(fat + '/games/cfj/bin/cfj_mister_us') and not os.path.exists(fat + '/MiSTer_CFJ')
    kept = all(open(fat + '/' + p, 'rb').read() == b for p, b in PLAYER.items())
    report('%s real: uninstall' % tag, r.returncode == 0 and gone and kept, 'gone %s kept %s: %s' % (gone, kept, r.stdout[-200:]))


def busybox_path():
    bb = work + '/bb'
    shutil.rmtree(bb, ignore_errors=True)
    os.makedirs(bb)
    have = must(['busybox', '--list']).split()
    for n in ('tar', 'sed', 'grep', 'awk', 'cut', 'find', 'head', 'tail', 'tr', 'wc', 'sort', 'sha256sum', 'mkdir',
              'rm', 'mv', 'cp', 'chmod', 'df', 'du', 'date', 'timeout', 'ls', 'dirname', 'basename', 'cat', 'sync',
              'rmdir', 'seq', 'sleep', 'gzip', 'pidof', 'cmp'):
        if n in have:
            os.symlink('/bin/busybox', bb + '/' + n)
    return bb + ':' + os.environ['PATH']


def main():
    for d in ('srv/dl', 'outside', 'pk'):
        os.makedirs(work + '/' + d, exist_ok=True)
    os.makedirs('/tmp/cfj-gate-abs', exist_ok=True)
    tools = build_tools()
    pk = {}
    for v in ('1.0.0', '1.1.0', '1.2.0'):
        pk[v] = make_package(tools, v, work + '/pk')
        sign(tools, pk[v])
    other = work + '/pk/other/cfj-mister-1.2.0.tar.gz'
    os.makedirs(os.path.dirname(other), exist_ok=True)
    shutil.copy(pk['1.2.0'], other)
    sign(tools, other, 'other')
    pk['1.2.0-other'] = other
    # a release signed with the right key whose MANIFEST climbs out
    climbs = work + '/pk/cfj-mister-1.4.0.tar.gz'
    write_tar(climbs, with_manifest_extra(make_package(tools, '1.4.0', work + '/pk/src'), b'../outside/evil'))
    sign(tools, climbs)
    pk['1.4.0-climbs'] = climbs
    # the release key's cfj_verify, as the packages carry it: it takes nothing signed with the test key
    if release_key() is None:
        print('no release key in tools/mister/update_key.pub: its checks left out', flush=True)
    else:
        verify = tools + '/cfj_verify_release'
        r = subprocess.run([verify, '--key'], capture_output=True)
        report('release key: built in', r.returncode == 0, 'exit %d' % r.returncode)
        r = subprocess.run([verify, pk['1.2.0'], pk['1.2.0'] + '.sig'], capture_output=True)
        report('release key: a test-signed package refused', r.returncode == 1, 'exit %d' % r.returncode)
    serve()
    cases('gnu', os.environ['PATH'], tools, pk)
    if len(sys.argv) > 2:
        real = os.path.abspath(sys.argv[2])
        sign(tools, real)
        real_cases('gnu', os.environ['PATH'], tools, real)
    bb = busybox_path()
    cases('busybox', bb, tools, pk)
    if len(sys.argv) > 2:
        real_cases('busybox', bb, tools, real)
    bad = results.count(False)
    print('update gate: %d cases, %s' % (len(results), 'all pass' if bad == 0 else '%d FAIL' % bad))
    sys.exit(1 if bad else 0)


main()
