/* aobscan — motor de pattern scan (AOB) com wildcards.
 * Padrao em texto: bytes em hex separados por espaco, com '?' ou '??' como curinga.
 *   ex: "48 8B ?? 10 FF C8"
 * Funcoes puras (sem estado/IO) para serem testadas sem alvo.
 */
#ifndef AOBSCAN_H
#define AOBSCAN_H

#include <stddef.h>
#include <stdint.h>

#define AOB_MAX 256

static inline int aob_hexval(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* parse "48 8B ?? 10" -> bytes[], mask[] (1=fixo, 0=curinga). retorna tamanho ou -1. */
static inline int aob_parse(const char* pat, uint8_t* bytes, uint8_t* mask, int maxlen) {
    int n = 0;
    const char* p = pat;
    while (*p) {
        while (*p == ' ' || *p == '\t') p++;
        if (!*p) break;
        if (n >= maxlen) return -1;
        if (*p == '?') {
            mask[n] = 0; bytes[n] = 0;
            p++;
            if (*p == '?') p++;      /* aceita '?' e '??' */
            n++;
        } else {
            int hi = aob_hexval(p[0]);
            if (hi < 0) return -1;
            int lo = aob_hexval(p[1]);
            if (lo < 0) return -1;
            bytes[n] = (uint8_t)((hi << 4) | lo);
            mask[n] = 1;
            n++;
            p += 2;
        }
    }
    return n;
}

/* procura bytes/mask em data[0..size). retorna offset da 1a ocorrencia ou -1. */
static inline long aob_scan(const uint8_t* data, size_t size,
                            const uint8_t* bytes, const uint8_t* mask, int len) {
    if (len <= 0 || (size_t)len > size) return -1;
    for (size_t i = 0; i + (size_t)len <= size; i++) {
        int ok = 1;
        for (int j = 0; j < len; j++) {
            if (mask[j] && data[i + j] != bytes[j]) { ok = 0; break; }
        }
        if (ok) return (long)i;
    }
    return -1;
}

/* conveniencia: parse + scan. retorna offset, -1 (nao achou) ou -2 (padrao invalido). */
static inline long aob_find(const uint8_t* data, size_t size, const char* pattern) {
    uint8_t b[AOB_MAX], m[AOB_MAX];
    int len = aob_parse(pattern, b, m, AOB_MAX);
    if (len < 0) return -2;
    return aob_scan(data, size, b, m, len);
}

#endif /* AOBSCAN_H */
