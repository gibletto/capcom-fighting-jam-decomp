/*
 * update_verify.c  cfj_verify: a downloaded MiSTer package checked against the release key built in, before
 * tools/mister/cfj_setup.sh --update unpacks it.
 *
 *     cfj_verify PACKAGE SIGNATURE
 *     cfj_verify --key                 only whether this build has a key
 *
 * SIGNATURE: a file of 128 hex digits (an Ed25519 signature, update_sig.h's message), a line end after them at most.
 * Exit status: 0 good (--key: there is one); 1 a bad or damaged signature; 2 a file that can't be read; 3 no key in
 * this build.
 *
 * The key: CFJ_UPDATE_KEY, 64 hex digits, from tools/mister/update_key.pub at the build (CMakeLists.txt). A build
 * without one checks nothing and says so, and the updater then only points at the releases page.
 */
#include <stdio.h>
#include <string.h>

#include "monocypher.h"
#include "update_sig.h"

#ifndef CFJ_UPDATE_KEY
#define CFJ_UPDATE_KEY ""
#endif

/* the signature file: 128 hex digits, then nothing but a line end */
static int read_sig(const char* path, unsigned char sig[64]) {
    char text[136];
    size_t n;
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    n = fread(text, 1, sizeof text, f);
    fclose(f);
    if (n == sizeof text) {
        return 0;   /* longer than a signature and its line end */
    }
    while (n > 128 && (text[n - 1] == '\n' || text[n - 1] == '\r')) {
        n--;
    }
    return n == 128 && update_unhex(text, sig, 64);
}

int main(int argc, char** argv) {
    static const char key_hex[] = CFJ_UPDATE_KEY;
    unsigned char key[32], sig[64], msg[UPDATE_MSG_MOST];
    size_t len;
    int has_key = strlen(key_hex) == 64 && update_unhex(key_hex, key, 32);
    if (argc == 2 && strcmp(argv[1], "--key") == 0) {
        return has_key ? 0 : 3;
    }
    if (argc != 3) {
        fprintf(stderr, "usage: cfj_verify PACKAGE SIGNATURE | --key\n");
        return 2;
    }
    if (!has_key) {
        printf("cfj_verify: this build has no release key\n");
        return 3;
    }
    if ((len = update_message(UPDATE_SIG_MISTER, argv[1], msg)) == 0) {
        printf("cfj_verify: %s can't be read\n", argv[1]);
        return 2;
    }
    if (!read_sig(argv[2], sig) || crypto_eddsa_check(sig, key, msg, len) != 0) {
        printf("cfj_verify: %s: BAD signature\n", update_base(argv[1]));
        return 1;
    }
    printf("cfj_verify: %s: signed by the release key\n", update_base(argv[1]));
    return 0;
}
