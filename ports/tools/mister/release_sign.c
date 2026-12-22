/*
 * release_sign.c  The packages' release key and signatures, for port/mister/update_verify.c (cfj_verify, which
 * cfj_setup.sh --update runs before it unpacks a download) and port/pc/update_install.c (F1's UPDATE NOW).
 * docs/RELEASE.md has the steps.
 *
 *     release_sign key SECRET              a new key: its secret seed into the new file SECRET (made only when it
 *                                          isn't there, readable by its owner alone), the public half printed, for
 *                                          tools/mister/update_key.pub
 *     release_sign public SECRET           the public half of a key again
 *     release_sign sign SECRET PACKAGE...  PACKAGE.sig beside each package
 *     release_sign check PUBLIC PACKAGE... each package against its .sig and a public key (64 hex digits)
 *
 * Build (Git Bash with MSYS2's gcc, or Linux):
 *     gcc -O2 -I port/ext/monocypher -I port/front tools/mister/release_sign.c port/ext/monocypher/monocypher.c \
 *         -o release_sign          (Windows: add -lbcrypt)
 *
 * The secret stays with the maintainer: never in a repository, on GitHub or in CI.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <windows.h>
#include <bcrypt.h>
#else
#include <unistd.h>
#endif
#ifndef O_BINARY
#define O_BINARY 0
#endif

#include "monocypher.h"
#include "update_sig.h"

/* what a package's signature starts with: the MiSTer's, or the PC's */
static const char* kind_of(const char* path) {
    return strncmp(update_base(path), "cfj-mister-", 11) == 0 ? UPDATE_SIG_MISTER : UPDATE_SIG_PC;
}

static int fresh_bytes(unsigned char* p, size_t n) {
#ifdef _WIN32
    return BCryptGenRandom(NULL, p, (ULONG)n, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0;
#else
    FILE* f = fopen("/dev/urandom", "rb");
    int ok = f != NULL && fread(p, 1, n, f) == n;
    if (f != NULL) {
        fclose(f);
    }
    return ok;
#endif
}

static void write_hex(FILE* f, const unsigned char* p, size_t n) {
    size_t i;
    for (i = 0; i < n; i++) {
        fprintf(f, "%02x", p[i]);
    }
    fputc('\n', f);
}

/* the key pair from SECRET's seed (64 hex digits) */
static int load_secret(const char* path, unsigned char secret[64], unsigned char pub[32]) {
    char text[80];
    unsigned char seed[32];
    size_t n;
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        fprintf(stderr, "release_sign: %s can't be read\n", path);
        return 0;
    }
    n = fread(text, 1, sizeof text, f);
    fclose(f);
    if (n < 64 || !update_unhex(text, seed, 32)) {
        crypto_wipe(text, sizeof text);
        fprintf(stderr, "release_sign: %s isn't a key\n", path);
        return 0;
    }
    crypto_eddsa_key_pair(secret, pub, seed);
    crypto_wipe(text, sizeof text);
    crypto_wipe(seed, sizeof seed);
    return 1;
}

static int make_key(const char* path) {
    unsigned char seed[32], secret[64], pub[32];
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_BINARY, 0600);
    FILE* f = fd < 0 ? NULL : fdopen(fd, "wb");
    int ok;
    if (f == NULL) {
        fprintf(stderr, "release_sign: %s: %s\n", path, errno == EEXIST ? "there already" : "can't be made");
        return 1;
    }
    if (!fresh_bytes(seed, sizeof seed)) {
        fclose(f);
        remove(path);
        fprintf(stderr, "release_sign: no random bytes: no key made\n");
        return 1;
    }
    write_hex(f, seed, sizeof seed);
    ok = fflush(f) == 0 && !ferror(f);
    ok &= fclose(f) == 0;
    if (!ok) {
        crypto_wipe(seed, sizeof seed);
        remove(path);
        fprintf(stderr, "release_sign: %s couldn't be written: no key made\n", path);
        return 1;
    }
    crypto_eddsa_key_pair(secret, pub, seed);
    crypto_wipe(seed, sizeof seed);
    crypto_wipe(secret, sizeof secret);
    write_hex(stdout, pub, sizeof pub);
    return 0;
}

static int sign(const char* key, char** pkgs, int n) {
    unsigned char secret[64], pub[32], sig[64], msg[UPDATE_MSG_MOST];
    char out[4096];
    int i;
    if (!load_secret(key, secret, pub)) {
        return 1;
    }
    for (i = 0; i < n; i++) {
        size_t len = update_message(kind_of(pkgs[i]), pkgs[i], msg);
        FILE* f;
        if (len == 0 || (size_t)snprintf(out, sizeof out, "%s.sig", pkgs[i]) >= sizeof out) {
            fprintf(stderr, "release_sign: %s can't be read, or its name is too long\n", pkgs[i]);
            crypto_wipe(secret, sizeof secret);
            return 1;
        }
        crypto_eddsa_sign(sig, secret, msg, len);
        if ((f = fopen(out, "wb")) == NULL) {
            fprintf(stderr, "release_sign: %s can't be written\n", out);
            crypto_wipe(secret, sizeof secret);
            return 1;
        }
        write_hex(f, sig, sizeof sig);
        if (fclose(f) != 0) {
            fprintf(stderr, "release_sign: %s can't be written\n", out);
            crypto_wipe(secret, sizeof secret);
            return 1;
        }
        printf("%s\n", out);
    }
    crypto_wipe(secret, sizeof secret);
    return 0;
}

static int check(const char* pub_hex, char** pkgs, int n) {
    unsigned char pub[32], sig[64], msg[UPDATE_MSG_MOST];
    char path[4096], text[136];
    int i, bad = 0;
    if (strlen(pub_hex) != 64 || !update_unhex(pub_hex, pub, 32)) {
        fprintf(stderr, "release_sign: a public key is 64 hex digits\n");
        return 2;
    }
    for (i = 0; i < n; i++) {
        size_t len = update_message(kind_of(pkgs[i]), pkgs[i], msg), got = 0;
        FILE* f;
        snprintf(path, sizeof path, "%s.sig", pkgs[i]);
        if ((f = fopen(path, "rb")) != NULL) {
            got = fread(text, 1, sizeof text, f);
            fclose(f);
        }
        if (len != 0 && got >= 128 && update_unhex(text, sig, 64) && crypto_eddsa_check(sig, pub, msg, len) == 0) {
            printf("%s: good\n", pkgs[i]);
        } else {
            printf("%s: BAD\n", pkgs[i]);
            bad = 1;
        }
    }
    return bad;
}

int main(int argc, char** argv) {
    unsigned char secret[64], pub[32];
    if (argc == 3 && strcmp(argv[1], "key") == 0) {
        return make_key(argv[2]);
    }
    if (argc == 3 && strcmp(argv[1], "public") == 0) {
        if (!load_secret(argv[2], secret, pub)) {
            return 1;
        }
        crypto_wipe(secret, sizeof secret);
        write_hex(stdout, pub, sizeof pub);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "sign") == 0) {
        return sign(argv[2], argv + 3, argc - 3);
    }
    if (argc >= 4 && strcmp(argv[1], "check") == 0) {
        return check(argv[2], argv + 3, argc - 3);
    }
    fprintf(stderr, "usage: release_sign key SECRET | public SECRET | sign SECRET PACKAGE... | check PUBLIC PACKAGE...\n");
    return 2;
}
