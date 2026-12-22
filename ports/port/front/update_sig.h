/*
 * update_sig.h  What a package's signature covers, for its checkers (the MiSTer's port/mister/update_verify.c, the
 * PC's port/pc/update_install.c) and its signer (tools/mister/release_sign.c): "cfj-mister-update" for the MiSTer's or
 * "cfj-update" for the PC's, the package's file name and the BLAKE2b-512 of its bytes, each after a newline. The name
 * holds the version, so a signature for one release can't pass for another's.
 */
#ifndef UPDATE_SIG_H
#define UPDATE_SIG_H

#include <stdio.h>
#include <string.h>

#include "monocypher.h"

#define UPDATE_SIG_MISTER "cfj-mister-update\n"
#define UPDATE_SIG_PC "cfj-update\n"
#define UPDATE_NAME_MOST 128
#define UPDATE_MSG_MOST (sizeof UPDATE_SIG_MISTER + UPDATE_NAME_MOST + 1 + 64)

/* the file's name: what follows its path's last / or \ */
static inline const char* update_base(const char* path) {
    const char* s = path + strlen(path);
    while (s > path && s[-1] != '/' && s[-1] != '\\') {
        s--;
    }
    return s;
}

/* the BLAKE2b-512 of a file's bytes; 0 when it can't be read */
static inline int update_hash(const char* path, unsigned char hash[64]) {
    unsigned char buf[16384];
    crypto_blake2b_ctx ctx;
    size_t n;
    int ok;
    FILE* f = fopen(path, "rb");
    if (f == NULL) {
        return 0;
    }
    crypto_blake2b_init(&ctx, 64);
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        crypto_blake2b_update(&ctx, buf, n);
    }
    ok = !ferror(f);
    fclose(f);
    crypto_blake2b_final(&ctx, hash);
    return ok;
}

/* the signed message for a package of this name and hash, after kind (UPDATE_SIG_*), into msg (UPDATE_MSG_MOST
   bytes): its length, 0 when the name is empty or too long */
static inline size_t update_message_of(const char* kind, const char* name, const unsigned char hash[64],
                                       unsigned char* msg) {
    size_t tag = strlen(kind), len = strlen(name);
    if (len == 0 || len > UPDATE_NAME_MOST) {
        return 0;
    }
    memcpy(msg, kind, tag);
    memcpy(msg + tag, name, len);
    msg[tag + len] = '\n';
    memcpy(msg + tag + len + 1, hash, 64);
    return tag + len + 1 + 64;
}

/* the same for the package at path; 0 when it can't be read, too */
static inline size_t update_message(const char* kind, const char* path, unsigned char* msg) {
    unsigned char hash[64];
    return update_hash(path, hash) ? update_message_of(kind, update_base(path), hash, msg) : 0;
}

/* n bytes from 2n hex digits; 0 for anything else there */
static inline int update_unhex(const char* s, unsigned char* out, size_t n) {
    size_t i;
    for (i = 0; i < 2 * n; i++) {
        char c = s[i];
        int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0) {
            return 0;
        }
        out[i / 2] = (unsigned char)(i % 2 ? out[i / 2] << 4 | v : v);
    }
    return 1;
}

#endif
