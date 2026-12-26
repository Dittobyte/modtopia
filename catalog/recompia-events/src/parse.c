/* Recompia Events: strict JSON parser for index.json and event files.
   No host calls, no heap allocation, never reads past n bytes: input comes from the network.
   Checks "format" first (after validating the whole document is strict JSON) so future formats return EV_NEWER cleanly.
   MIT. */
#include "events.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define EV_MAX_DEPTH 32
#define EV_MAX_NAME 95

typedef struct {
    const unsigned char *s;
    size_t n, pos;
    char *why;
    size_t why_n;
    int failed;
} Jp;

static int fail(Jp *p, const char *fmt, ...) {
    if (!p->failed) {
        p->failed = 1;
        if (p->why && p->why_n) {
            va_list ap;
            va_start(ap, fmt);
            vsnprintf(p->why, p->why_n, fmt, ap);
            va_end(ap);
        }
    }
    return 0;
}

static int is_cont(unsigned char c) { return (c & 0xc0u) == 0x80u; }

/* Strict RFC 3629 UTF-8 over the full input: rejects overlong forms, UTF-16 surrogates, code points above U+10FFFF and BOM. */
static int check_utf8_all(Jp *p) {
    if (p->n >= 3 && p->s[0] == 0xef && p->s[1] == 0xbb && p->s[2] == 0xbf) return fail(p, "UTF-8 BOM is not allowed");
    size_t i = 0;
    while (i < p->n) {
        unsigned char c = p->s[i];
        if (c < 0x80) { i += 1; continue; }
        if (c >= 0xc2 && c <= 0xdf) {
            if (i + 1 >= p->n || !is_cont(p->s[i + 1])) return fail(p, "invalid UTF-8");
            i += 2;
        } else if (c == 0xe0) {
            if (i + 2 >= p->n || p->s[i + 1] < 0xa0 || p->s[i + 1] > 0xbf || !is_cont(p->s[i + 2])) return fail(p, "invalid UTF-8");
            i += 3;
        } else if ((c >= 0xe1 && c <= 0xec) || (c >= 0xee && c <= 0xef)) {
            if (i + 2 >= p->n || !is_cont(p->s[i + 1]) || !is_cont(p->s[i + 2])) return fail(p, "invalid UTF-8");
            i += 3;
        } else if (c == 0xed) {
            if (i + 2 >= p->n || p->s[i + 1] < 0x80 || p->s[i + 1] > 0x9f || !is_cont(p->s[i + 2])) return fail(p, "invalid UTF-8");
            i += 3;
        } else if (c == 0xf0) {
            if (i + 3 >= p->n || p->s[i + 1] < 0x90 || p->s[i + 1] > 0xbf || !is_cont(p->s[i + 2]) || !is_cont(p->s[i + 3]))
                return fail(p, "invalid UTF-8");
            i += 4;
        } else if (c >= 0xf1 && c <= 0xf3) {
            if (i + 3 >= p->n || !is_cont(p->s[i + 1]) || !is_cont(p->s[i + 2]) || !is_cont(p->s[i + 3]))
                return fail(p, "invalid UTF-8");
            i += 4;
        } else if (c == 0xf4) {
            if (i + 3 >= p->n || p->s[i + 1] < 0x80 || p->s[i + 1] > 0x8f || !is_cont(p->s[i + 2]) || !is_cont(p->s[i + 3]))
                return fail(p, "invalid UTF-8");
            i += 4;
        } else {
            return fail(p, "invalid UTF-8");
        }
    }
    return 1;
}

static void skip_ws(Jp *p) {
    while (p->pos < p->n) {
        unsigned char c = p->s[p->pos];
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') p->pos++;
        else break;
    }
}

static int hex_val(unsigned char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int read_hex4(Jp *p, uint32_t *out) {
    if (p->n - p->pos < 4) return fail(p, "truncated \\u escape");
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) {
        int h = hex_val(p->s[p->pos + (size_t)i]);
        if (h < 0) return fail(p, "invalid \\u escape");
        v = (v << 4) | (uint32_t)h;
    }
    p->pos += 4;
    *out = v;
    return 1;
}

static int emit_byte(Jp *p, char *out, size_t cap, size_t *len, int *trunc, unsigned char b) {
    if (!out) return 1;
    if (*len + 1 >= cap) {
        if (trunc) { *trunc = 1; return 1; }
        return fail(p, "string too long");
    }
    out[(*len)++] = (char)b;
    return 1;
}

static int emit_utf8(Jp *p, char *out, size_t cap, size_t *len, int *trunc, uint32_t cp) {
    unsigned char buf[4];
    size_t m = 0;
    if (cp <= 0x7fu) { buf[0] = (unsigned char)cp; m = 1; }
    else if (cp <= 0x7ffu) { buf[0] = (unsigned char)(0xc0u | (cp >> 6)); buf[1] = (unsigned char)(0x80u | (cp & 0x3fu)); m = 2; }
    else if (cp <= 0xffffu) {
        buf[0] = (unsigned char)(0xe0u | (cp >> 12));
        buf[1] = (unsigned char)(0x80u | ((cp >> 6) & 0x3fu));
        buf[2] = (unsigned char)(0x80u | (cp & 0x3fu));
        m = 3;
    } else {
        buf[0] = (unsigned char)(0xf0u | (cp >> 18));
        buf[1] = (unsigned char)(0x80u | ((cp >> 12) & 0x3fu));
        buf[2] = (unsigned char)(0x80u | ((cp >> 6) & 0x3fu));
        buf[3] = (unsigned char)(0x80u | (cp & 0x3fu));
        m = 4;
    }
    for (size_t i = 0; i < m; i++)
        if (!emit_byte(p, out, cap, len, trunc, buf[i])) return 0;
    return 1;
}

/* Parses a JSON string. When out == NULL, validates escapes and surrogates without storing.
   When trunc != NULL, strings longer than cap - 1 set *trunc = 1 instead of failing (used for unknown object keys).
   When no_ctrl != 0, rejects all Unicode Cc control characters (U+0000..U+001F, U+007F..U+009F). */
static int read_str(Jp *p, char *out, size_t cap, size_t *out_len, int no_ctrl, int *trunc) {
    size_t len = 0;
    if (trunc) *trunc = 0;
    if (p->pos >= p->n || p->s[p->pos] != '"') return fail(p, "expected string");
    p->pos++;
    while (p->pos < p->n) {
        unsigned char c = p->s[p->pos++];
        if (c == '"') {
            if (out && cap) out[len] = '\0';
            if (out_len) *out_len = len;
            return 1;
        }
        if (c < 0x20) return fail(p, "unescaped control character in string");
        if (c == '\\') {
            if (p->pos >= p->n) return fail(p, "truncated escape");
            unsigned char e = p->s[p->pos++];
            uint32_t cp = 0;
            switch (e) {
                case '"':  cp = '"'; break;
                case '\\': cp = '\\'; break;
                case '/':  cp = '/'; break;
                case 'b':  cp = 0x08; break;
                case 'f':  cp = 0x0c; break;
                case 'n':  cp = 0x0a; break;
                case 'r':  cp = 0x0d; break;
                case 't':  cp = 0x09; break;
                case 'u': {
                    uint32_t u1 = 0;
                    if (!read_hex4(p, &u1)) return 0;
                    if (u1 >= 0xd800u && u1 <= 0xdbffu) {
                        uint32_t u2 = 0;
                        if (p->n - p->pos < 2 || p->s[p->pos] != '\\' || p->s[p->pos + 1] != 'u')
                            return fail(p, "lone high surrogate");
                        p->pos += 2;
                        if (!read_hex4(p, &u2)) return 0;
                        if (u2 < 0xdc00u || u2 > 0xdfffu) return fail(p, "invalid low surrogate");
                        cp = 0x10000u + ((u1 - 0xd800u) << 10) + (u2 - 0xdc00u);
                    } else if (u1 >= 0xdc00u && u1 <= 0xdfffu) {
                        return fail(p, "lone low surrogate");
                    } else {
                        cp = u1;
                    }
                    break;
                }
                default: return fail(p, "invalid string escape");
            }
            if (no_ctrl && (cp < 0x20u || (cp >= 0x7fu && cp <= 0x9fu))) return fail(p, "control character in text");
            if (!emit_utf8(p, out, cap, &len, trunc, cp)) return 0;
        } else {
            if (no_ctrl) {
                if (c == 0x7f) return fail(p, "control character in text");
                if (c == 0xc2 && p->pos < p->n && p->s[p->pos] >= 0x80 && p->s[p->pos] <= 0x9f)
                    return fail(p, "control character in text");
            }
            if (!emit_byte(p, out, cap, &len, trunc, c)) return 0;
        }
    }
    return fail(p, "unterminated string");
}

/* Strict RFC 8259 number scanner (used for unknown fields in skip_value). */
static int skip_number(Jp *p) {
    if (p->pos < p->n && p->s[p->pos] == '-') p->pos++;
    if (p->pos >= p->n) return fail(p, "invalid number");
    if (p->s[p->pos] == '0') {
        p->pos++;
        if (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') return fail(p, "leading zero in number");
    } else if (p->s[p->pos] >= '1' && p->s[p->pos] <= '9') {
        while (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') p->pos++;
    } else {
        return fail(p, "invalid number");
    }
    if (p->pos < p->n && p->s[p->pos] == '.') {
        p->pos++;
        if (p->pos >= p->n || p->s[p->pos] < '0' || p->s[p->pos] > '9') return fail(p, "invalid fraction");
        while (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') p->pos++;
    }
    if (p->pos < p->n && (p->s[p->pos] == 'e' || p->s[p->pos] == 'E')) {
        p->pos++;
        if (p->pos < p->n && (p->s[p->pos] == '+' || p->s[p->pos] == '-')) p->pos++;
        if (p->pos >= p->n || p->s[p->pos] < '0' || p->s[p->pos] > '9') return fail(p, "invalid exponent");
        while (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') p->pos++;
    }
    return 1;
}

/* Strict integer parser (no fractions or exponents, no leading zeros, no overflow). */
static int read_int32(Jp *p, int32_t *out) {
    int neg = 0;
    if (p->pos < p->n && p->s[p->pos] == '-') { neg = 1; p->pos++; }
    if (p->pos >= p->n || p->s[p->pos] < '0' || p->s[p->pos] > '9') return fail(p, "expected integer");
    uint64_t v = 0;
    if (p->s[p->pos] == '0') {
        p->pos++;
        if (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') return fail(p, "leading zero in integer");
    } else {
        while (p->pos < p->n && p->s[p->pos] >= '0' && p->s[p->pos] <= '9') {
            v = v * 10u + (uint64_t)(p->s[p->pos++] - '0');
            if (v > 2147483648ULL) return fail(p, "integer out of range");
        }
    }
    if (p->pos < p->n && (p->s[p->pos] == '.' || p->s[p->pos] == 'e' || p->s[p->pos] == 'E'))
        return fail(p, "expected integer, not float");
    if (neg) {
        if (v > 2147483648ULL) return fail(p, "integer out of range");
        *out = (v == 2147483648ULL) ? (-2147483647 - 1) : -(int32_t)v;
    } else {
        if (v > 2147483647ULL) return fail(p, "integer out of range");
        *out = (int32_t)v;
    }
    return 1;
}

static int match_lit(Jp *p, const char *lit, size_t len) {
    if (p->n - p->pos < len || memcmp(p->s + p->pos, lit, len) != 0) return fail(p, "invalid JSON token");
    p->pos += len;
    return 1;
}

/* Iterative JSON value validator/skipper: zero recursion, hard EV_MAX_DEPTH limit. */
static int skip_value(Jp *p, int base_depth) {
    unsigned char stk[EV_MAX_DEPTH];
    int top = 0, want_value = 1;
    for (;;) {
        skip_ws(p);
        if (want_value) {
            if (p->pos >= p->n) return fail(p, "unexpected end of JSON");
            unsigned char c = p->s[p->pos];
            if (c == '{') {
                if (base_depth + top >= EV_MAX_DEPTH) return fail(p, "JSON nesting too deep");
                stk[top++] = '{';
                p->pos++;
                skip_ws(p);
                if (p->pos < p->n && p->s[p->pos] == '}') { p->pos++; top--; want_value = 0; }
                else {
                    if (!read_str(p, NULL, 0, NULL, 0, NULL)) return 0;
                    skip_ws(p);
                    if (p->pos >= p->n || p->s[p->pos] != ':') return fail(p, "expected ':'");
                    p->pos++;
                    want_value = 1;
                }
            } else if (c == '[') {
                if (base_depth + top >= EV_MAX_DEPTH) return fail(p, "JSON nesting too deep");
                stk[top++] = '[';
                p->pos++;
                skip_ws(p);
                if (p->pos < p->n && p->s[p->pos] == ']') { p->pos++; top--; want_value = 0; }
                else want_value = 1;
            } else if (c == '"') {
                if (!read_str(p, NULL, 0, NULL, 0, NULL)) return 0;
                want_value = 0;
            } else if (c == 't') {
                if (!match_lit(p, "true", 4)) return 0;
                want_value = 0;
            } else if (c == 'f') {
                if (!match_lit(p, "false", 5)) return 0;
                want_value = 0;
            } else if (c == 'n') {
                if (!match_lit(p, "null", 4)) return 0;
                want_value = 0;
            } else if (c == '-' || (c >= '0' && c <= '9')) {
                if (!skip_number(p)) return 0;
                want_value = 0;
            } else {
                return fail(p, "unexpected token in JSON");
            }
        } else {
            if (top == 0) return 1;
            if (p->pos >= p->n) return fail(p, "unexpected end of JSON");
            unsigned char c = p->s[p->pos];
            if (stk[top - 1] == '[') {
                if (c == ']') { p->pos++; top--; }
                else if (c == ',') { p->pos++; want_value = 1; }
                else return fail(p, "expected ',' or ']'");
            } else {
                if (c == '}') { p->pos++; top--; }
                else if (c == ',') {
                    p->pos++;
                    skip_ws(p);
                    if (!read_str(p, NULL, 0, NULL, 0, NULL)) return 0;
                    skip_ws(p);
                    if (p->pos >= p->n || p->s[p->pos] != ':') return fail(p, "expected ':'");
                    p->pos++;
                    want_value = 1;
                } else {
                    return fail(p, "expected ',' or '}'");
                }
            }
        }
    }
}

static int key_is(const char *key, size_t klen, int trunc, const char *lit) {
    size_t n = strlen(lit);
    return !trunc && klen == n && memcmp(key, lit, n) == 0;
}

/* Pass 1: validates UTF-8, whole-document JSON grammar, nesting depth, and top-level "format".
   Returns EV_OK (format <= EV_FORMAT, stored in *format), EV_NEWER (format > EV_FORMAT), or EV_BAD. */
static int prescan_format(const char *json, size_t n, int32_t *format, char *why, size_t why_n) {
    Jp p = {(const unsigned char *)json, n, 0, why, why_n, 0};
    if (!json || n == 0) { fail(&p, "empty input"); return EV_BAD; }
    if (n > EV_MAX_FILE) { fail(&p, "file exceeds maximum size"); return EV_BAD; }
    if (!check_utf8_all(&p)) return EV_BAD;
    skip_ws(&p);
    if (p.pos >= p.n || p.s[p.pos] != '{') { fail(&p, "expected top-level object"); return EV_BAD; }
    p.pos++;
    skip_ws(&p);

    int seen_format = 0;
    int32_t fmt = 0;
    if (p.pos < p.n && p.s[p.pos] == '}') {
        p.pos++;
    } else {
        for (;;) {
            char key[32];
            size_t klen = 0;
            int trunc = 0;
            skip_ws(&p);
            if (!read_str(&p, key, sizeof key, &klen, 0, &trunc)) return EV_BAD;
            skip_ws(&p);
            if (p.pos >= p.n || p.s[p.pos] != ':') { fail(&p, "expected ':'"); return EV_BAD; }
            p.pos++;
            skip_ws(&p);
            if (key_is(key, klen, trunc, "format")) {
                if (seen_format) { fail(&p, "duplicate key: format"); return EV_BAD; }
                seen_format = 1;
                if (!read_int32(&p, &fmt)) return EV_BAD;
                if (fmt < 1) { fail(&p, "format must be >= 1"); return EV_BAD; }
            } else {
                if (!skip_value(&p, 1)) return EV_BAD;
            }
            skip_ws(&p);
            if (p.pos >= p.n) { fail(&p, "unterminated object"); return EV_BAD; }
            if (p.s[p.pos] == '}') { p.pos++; break; }
            if (p.s[p.pos] != ',') { fail(&p, "expected ',' or '}'"); return EV_BAD; }
            p.pos++;
        }
    }
    skip_ws(&p);
    if (p.pos != p.n) { fail(&p, "trailing data after JSON"); return EV_BAD; }
    if (!seen_format) { fail(&p, "missing format"); return EV_BAD; }
    if (fmt > EV_FORMAT) {
        fail(&p, "format %d is newer than supported (%d)", (int)fmt, EV_FORMAT);
        return EV_NEWER;
    }
    *format = fmt;
    return EV_OK;
}

static int valid_id(const char *s, size_t len) {
    if (len < 1 || len > 47) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return 0;
    }
    return 1;
}

static int valid_filename(const char *s, size_t len) {
    return len >= 6 && len <= 52 && memcmp(s + len - 5, ".json", 5) == 0 && valid_id(s, len - 5);
}

static int valid_code(const char *s, size_t len) {
    if (len < 1 || len > EV_MAX_CODE) return 0;
    for (size_t i = 0; i < len; i++)
        if (!((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9'))) return 0;
    return 1;
}

static int has_non_space(const char *s, size_t len) {
    for (size_t i = 0; i < len; i++)
        if (s[i] != ' ') return 1;
    return 0;
}

static int parse_date(const char *s, size_t len, int32_t *out) {
    static const int dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (len != 10 || s[4] != '-' || s[7] != '-') return 0;
    static const int idx[8] = {0, 1, 2, 3, 5, 6, 8, 9};
    for (int i = 0; i < 8; i++)
        if (s[idx[i]] < '0' || s[idx[i]] > '9') return 0;
    int y = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
    int m = (s[5] - '0') * 10 + (s[6] - '0');
    int d = (s[8] - '0') * 10 + (s[9] - '0');
    if (y < 1 || y > 9999 || m < 1 || m > 12) return 0;
    int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
    int maxd = dim[m - 1] + (m == 2 && leap ? 1 : 0);
    if (d < 1 || d > maxd) return 0;
    *out = (int32_t)(y * 10000 + m * 100 + d);
    return 1;
}

int ev_parse_index(const char *json, size_t n, EvIndex *out, char *why, size_t why_n) {
    if (why && why_n) why[0] = '\0';
    if (!out) {
        Jp p = {NULL, 0, 0, why, why_n, 0};
        fail(&p, "null output");
        return EV_BAD;
    }
    memset(out, 0, sizeof *out);

    int32_t format = 0;
    int pre = prescan_format(json, n, &format, why, why_n);
    if (pre != EV_OK) return pre;

    Jp p = {(const unsigned char *)json, n, 0, why, why_n, 0};
    EvIndex tmp;
    memset(&tmp, 0, sizeof tmp);

    skip_ws(&p);
    p.pos++; /* '{' already validated */
    int seen_events = 0;
    for (;;) {
        char key[32];
        size_t klen = 0;
        int trunc = 0;
        skip_ws(&p);
        if (p.s[p.pos] == '}') { p.pos++; break; }
        if (!read_str(&p, key, sizeof key, &klen, 0, &trunc)) return EV_BAD;
        skip_ws(&p);
        p.pos++; /* ':' */
        skip_ws(&p);
        if (key_is(key, klen, trunc, "events")) {
            if (seen_events) { fail(&p, "duplicate key: events"); return EV_BAD; }
            seen_events = 1;
            if (p.pos >= p.n || p.s[p.pos] != '[') { fail(&p, "events must be an array"); return EV_BAD; }
            p.pos++;
            skip_ws(&p);
            if (p.pos < p.n && p.s[p.pos] == ']') {
                p.pos++;
            } else {
                for (;;) {
                    skip_ws(&p);
                    if (tmp.n >= EV_MAX_EVENTS) { fail(&p, "too many events in index"); return EV_BAD; }
                    char fname[sizeof tmp.file[0]];
                    size_t flen = 0;
                    if (!read_str(&p, fname, sizeof fname, &flen, 1, NULL)) return EV_BAD;
                    if (!valid_filename(fname, flen)) { fail(&p, "invalid event filename"); return EV_BAD; }
                    for (int i = 0; i < tmp.n; i++)
                        if (strcmp(tmp.file[i], fname) == 0) { fail(&p, "duplicate event in index"); return EV_BAD; }
                    memcpy(tmp.file[tmp.n++], fname, flen + 1);
                    skip_ws(&p);
                    if (p.s[p.pos] == ']') { p.pos++; break; }
                    p.pos++; /* ',' */
                }
            }
        } else {
            if (!skip_value(&p, 1)) return EV_BAD;
        }
        skip_ws(&p);
        if (p.s[p.pos] == '}') { p.pos++; break; }
        p.pos++; /* ',' */
    }
    if (!seen_events) { fail(&p, "missing events"); return EV_BAD; }
    *out = tmp;
    return EV_OK;
}

static int parse_gift(Jp *p, EvGift *g) {
    skip_ws(p);
    if (p->pos >= p->n || p->s[p->pos] != '{') return fail(p, "gift must be an object");
    p->pos++;
    skip_ws(p);
    int seen_item = 0, seen_count = 0, seen_name = 0;
    int32_t item = 0, count = 0;
    if (p->pos < p->n && p->s[p->pos] == '}') {
        p->pos++;
    } else {
        for (;;) {
            char key[32];
            size_t klen = 0;
            int trunc = 0;
            skip_ws(p);
            if (!read_str(p, key, sizeof key, &klen, 0, &trunc)) return 0;
            skip_ws(p);
            p->pos++; /* ':' */
            skip_ws(p);
            if (key_is(key, klen, trunc, "item")) {
                if (seen_item) return fail(p, "duplicate key in gift: item");
                seen_item = 1;
                if (!read_int32(p, &item)) return 0;
                if (item < 1 || item > EV_MAX_ITEM) return fail(p, "gift item out of range");
            } else if (key_is(key, klen, trunc, "count")) {
                if (seen_count) return fail(p, "duplicate key in gift: count");
                seen_count = 1;
                if (!read_int32(p, &count)) return 0;
                if (count < 1 || count > EV_MAX_COUNT) return fail(p, "gift count out of range");
            } else if (key_is(key, klen, trunc, "name")) {
                if (seen_name) return fail(p, "duplicate key in gift: name");
                seen_name = 1;
                char name[EV_MAX_NAME + 1];
                size_t nlen = 0;
                if (!read_str(p, name, sizeof name, &nlen, 1, NULL)) return 0;
                if (nlen == 0 || !has_non_space(name, nlen)) return fail(p, "gift name is empty");
            } else {
                if (!skip_value(p, 3)) return 0;
            }
            skip_ws(p);
            if (p->s[p->pos] == '}') { p->pos++; break; }
            p->pos++; /* ',' */
        }
    }
    if (!seen_item) return fail(p, "gift missing item");
    if (!seen_count) return fail(p, "gift missing count");
    g->item = (uint16_t)item;
    g->count = (uint8_t)count;
    return 1;
}

int ev_parse_event(const char *json, size_t n, const char *file, Event *out, char *why, size_t why_n) {
    if (why && why_n) why[0] = '\0';
    if (!out) {
        Jp p = {NULL, 0, 0, why, why_n, 0};
        fail(&p, "null output");
        return EV_BAD;
    }
    memset(out, 0, sizeof *out);

    int32_t format = 0;
    int pre = prescan_format(json, n, &format, why, why_n);
    if (pre != EV_OK) return pre;

    Jp p = {(const unsigned char *)json, n, 0, why, why_n, 0};
    if (!file || !valid_filename(file, strlen(file))) { fail(&p, "invalid filename"); return EV_BAD; }

    Event tmp;
    memset(&tmp, 0, sizeof tmp);

    enum {
        F_ID = 1 << 0, F_TITLE = 1 << 1, F_TEXT = 1 << 2,
        F_STARTS = 1 << 3, F_ENDS = 1 << 4, F_GIFTS = 1 << 5, F_NUMBER = 1 << 6,
        F_CODE = 1 << 7, F_QUIET = 1 << 8
    };
    unsigned seen = 0;

    skip_ws(&p);
    p.pos++; /* '{' */
    for (;;) {
        char key[32];
        size_t klen = 0;
        int trunc = 0;
        skip_ws(&p);
        if (p.s[p.pos] == '}') { p.pos++; break; }
        if (!read_str(&p, key, sizeof key, &klen, 0, &trunc)) return EV_BAD;
        skip_ws(&p);
        p.pos++; /* ':' */
        skip_ws(&p);

        if (key_is(key, klen, trunc, "id")) {
            if (seen & F_ID) { fail(&p, "duplicate key: id"); return EV_BAD; }
            seen |= F_ID;
            size_t len = 0;
            if (!read_str(&p, tmp.id, sizeof tmp.id, &len, 1, NULL)) return EV_BAD;
            if (!valid_id(tmp.id, len)) { fail(&p, "invalid id"); return EV_BAD; }
        } else if (key_is(key, klen, trunc, "number")) {
            if (seen & F_NUMBER) { fail(&p, "duplicate key: number"); return EV_BAD; }
            seen |= F_NUMBER;
            int32_t number = 0;
            if (!read_int32(&p, &number)) return EV_BAD;
            if (number < EV_MIN_NUMBER || number > EV_MAX_NUMBER) { fail(&p, "number out of range"); return EV_BAD; }
            tmp.number = (uint16_t)number;
        } else if (key_is(key, klen, trunc, "title")) {
            if (seen & F_TITLE) { fail(&p, "duplicate key: title"); return EV_BAD; }
            seen |= F_TITLE;
            size_t len = 0;
            if (!read_str(&p, tmp.title, sizeof tmp.title, &len, 1, NULL)) return EV_BAD;
            if (len == 0 || !has_non_space(tmp.title, len)) { fail(&p, "empty title"); return EV_BAD; }
            if (strpbrk(tmp.title, "<>")) { fail(&p, "title has < or >"); return EV_BAD; }   /* the game reads commands there */
        } else if (key_is(key, klen, trunc, "text")) {
            if (seen & F_TEXT) { fail(&p, "duplicate key: text"); return EV_BAD; }
            seen |= F_TEXT;
            size_t len = 0;
            if (!read_str(&p, tmp.text, sizeof tmp.text, &len, 1, NULL)) return EV_BAD;
            if (len == 0 || !has_non_space(tmp.text, len)) { fail(&p, "empty text"); return EV_BAD; }
        } else if (key_is(key, klen, trunc, "code")) {
            if (seen & F_CODE) { fail(&p, "duplicate key: code"); return EV_BAD; }
            seen |= F_CODE;
            size_t len = 0;
            if (!read_str(&p, tmp.code, sizeof tmp.code, &len, 1, NULL)) return EV_BAD;
            if (!valid_code(tmp.code, len)) { fail(&p, "invalid code"); return EV_BAD; }
        } else if (key_is(key, klen, trunc, "quiet")) {
            if (seen & F_QUIET) { fail(&p, "duplicate key: quiet"); return EV_BAD; }
            seen |= F_QUIET;
            int yes = p.pos < p.n && p.s[p.pos] == 't';
            if (!match_lit(&p, yes ? "true" : "false", yes ? 4 : 5)) return EV_BAD;
            tmp.quiet = (uint8_t)yes;
        } else if (key_is(key, klen, trunc, "starts")) {
            if (seen & F_STARTS) { fail(&p, "duplicate key: starts"); return EV_BAD; }
            seen |= F_STARTS;
            char ds[16];
            size_t len = 0;
            if (!read_str(&p, ds, sizeof ds, &len, 1, NULL)) return EV_BAD;
            if (!parse_date(ds, len, &tmp.starts)) { fail(&p, "invalid starts date"); return EV_BAD; }
        } else if (key_is(key, klen, trunc, "ends")) {
            if (seen & F_ENDS) { fail(&p, "duplicate key: ends"); return EV_BAD; }
            seen |= F_ENDS;
            char ds[16];
            size_t len = 0;
            if (!read_str(&p, ds, sizeof ds, &len, 1, NULL)) return EV_BAD;
            if (!parse_date(ds, len, &tmp.ends)) { fail(&p, "invalid ends date"); return EV_BAD; }
        } else if (key_is(key, klen, trunc, "gifts")) {
            if (seen & F_GIFTS) { fail(&p, "duplicate key: gifts"); return EV_BAD; }
            seen |= F_GIFTS;
            if (p.pos >= p.n || p.s[p.pos] != '[') { fail(&p, "gifts must be an array"); return EV_BAD; }
            p.pos++;
            skip_ws(&p);
            if (p.pos < p.n && p.s[p.pos] == ']') { fail(&p, "gifts cannot be empty"); return EV_BAD; }
            for (;;) {
                if (tmp.ngifts >= EV_MAX_GIFTS) { fail(&p, "too many gifts"); return EV_BAD; }
                if (!parse_gift(&p, &tmp.gifts[tmp.ngifts++])) return EV_BAD;
                skip_ws(&p);
                if (p.s[p.pos] == ']') { p.pos++; break; }
                p.pos++; /* ',' */
            }
        } else {
            if (!skip_value(&p, 1)) return EV_BAD;
        }
        skip_ws(&p);
        if (p.s[p.pos] == '}') { p.pos++; break; }
        p.pos++; /* ',' */
    }

    if (!(seen & F_ID)) { fail(&p, "missing id"); return EV_BAD; }
    if (!(seen & F_NUMBER)) { fail(&p, "missing number"); return EV_BAD; }
    if (!(seen & F_TITLE)) { fail(&p, "missing title"); return EV_BAD; }
    if (!(seen & F_TEXT)) { fail(&p, "missing text"); return EV_BAD; }
    if (!(seen & F_STARTS)) { fail(&p, "missing starts"); return EV_BAD; }
    if (!(seen & F_ENDS)) { fail(&p, "missing ends"); return EV_BAD; }
    if (!(seen & F_GIFTS)) { fail(&p, "missing gifts"); return EV_BAD; }

    size_t id_len = strlen(tmp.id);
    if (strlen(file) != id_len + 5 || memcmp(file, tmp.id, id_len) != 0 || strcmp(file + id_len, ".json") != 0) {
        fail(&p, "id does not match filename");
        return EV_BAD;
    }
    /* a version that knows only format 1 would list such a gift under Get via Internet, or tell every player about it */
    if (format < 2 && (seen & (F_CODE | F_QUIET))) { fail(&p, "code and quiet need format 2"); return EV_BAD; }
    if (seen & F_CODE) tmp.quiet = 1;
    if (tmp.ends < tmp.starts) { fail(&p, "ends is before starts"); return EV_BAD; }

    *out = tmp;
    return EV_OK;
}
