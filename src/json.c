#define _POSIX_C_SOURCE 200809L

#include "songid.h"

#include <locale.h>
#include <stdio.h>
#include <string.h>

typedef struct json_buf {
    char *data;
    size_t cap;
    size_t len;
    int overflow;
} json_buf;

static void append_bytes(json_buf *out, const char *bytes, size_t n)
{
    size_t next;

    if (out->overflow) {
        return;
    }
    next = out->len + n;
    if (next + 1 > out->cap) {
        out->overflow = 1;
        return;
    }
    memcpy(out->data + out->len, bytes, n);
    out->len = next;
    out->data[out->len] = '\0';
}

static void append_cstr(json_buf *out, const char *text)
{
    append_bytes(out, text, strlen(text));
}

static void append_json_string(json_buf *out, const char *text)
{
    const unsigned char *cursor;

    append_cstr(out, "\"");
    for (cursor = (const unsigned char *)text; *cursor != 0; cursor++) {
        unsigned char ch = *cursor;
        char hex[7];

        if (ch == '"' || ch == '\\') {
            char escaped[2];

            escaped[0] = '\\';
            escaped[1] = (char)ch;
            append_bytes(out, escaped, 2);
        } else if (ch == '\n') {
            append_cstr(out, "\\n");
        } else if (ch == '\r') {
            append_cstr(out, "\\r");
        } else if (ch == '\t') {
            append_cstr(out, "\\t");
        } else if (ch < 0x20) {
            snprintf(hex, sizeof hex, "\\u%04x", ch);
            append_cstr(out, hex);
        } else {
            char raw = (char)ch;
            append_bytes(out, &raw, 1);
        }
    }
    append_cstr(out, "\"");
}

static void append_nullable_string(json_buf *out, const char *text)
{
    if (text == NULL) {
        append_cstr(out, "null");
        return;
    }
    append_json_string(out, text);
}

static void append_number(json_buf *out, double value)
{
    char formatted[64];
    locale_t numeric = newlocale(LC_NUMERIC_MASK, "C", (locale_t)0);
    locale_t previous = uselocale(numeric == (locale_t)0 ? LC_GLOBAL_LOCALE : numeric);
    int wrote = snprintf(formatted, sizeof formatted, "%.6g", value);

    uselocale(previous);
    if (numeric != (locale_t)0) {
        freelocale(numeric);
    }
    if (wrote < 0 || (size_t)wrote >= sizeof formatted) {
        out->overflow = 1;
        return;
    }
    append_bytes(out, formatted, (size_t)wrote);
}

int songid_json_write(const songid_result *result, char *buf, size_t buflen)
{
    json_buf out;

    if (result == NULL || buf == NULL || buflen == 0) {
        return -1;
    }

    buf[0] = '\0';
    out.data = buf;
    out.cap = buflen;
    out.len = 0;
    out.overflow = 0;

    append_cstr(&out, "{\"ok\":");
    append_cstr(&out, result->ok ? "true" : "false");
    append_cstr(&out, ",\"engine\":");
    append_nullable_string(&out, result->engine);
    append_cstr(&out, ",\"score\":");
    if (result->has_score) {
        append_number(&out, result->score);
    } else {
        append_cstr(&out, "null");
    }
    append_cstr(&out, ",\"title\":");
    append_nullable_string(&out, result->title);
    append_cstr(&out, ",\"artist\":");
    append_nullable_string(&out, result->artist);
    append_cstr(&out, ",\"path\":");
    append_nullable_string(&out, result->path);
    append_cstr(&out, ",\"acoustid\":");
    append_nullable_string(&out, result->acoustid);
    append_cstr(&out, ",\"fingerprint\":");
    append_nullable_string(&out, result->fingerprint);
    append_cstr(&out, ",\"duration_sec\":");
    if (result->has_duration) {
        append_number(&out, result->duration_sec);
    } else {
        append_cstr(&out, "null");
    }
    append_cstr(&out, "}\n");

    if (out.overflow) {
        return -1;
    }
    return 0;
}
