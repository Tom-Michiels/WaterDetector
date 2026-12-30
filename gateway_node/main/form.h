#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// The browser sends literal field names and URL-encoded values. Split fields
// before decoding them so that an encoded '&' stays inside its value.
typedef struct {
    char *key;
    char *value;
} form_field_t;

typedef struct {
    size_t count;
    form_field_t items[16];
} web_form_t;

static inline int form_hex(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

static inline const char *form_value(const web_form_t *form, const char *key)
{
    for (size_t i = 0; i < form->count; i++)
        if (!strcmp(form->items[i].key, key)) return form->items[i].value;
    return NULL;
}

static inline bool form_parse(web_form_t *form, char *body, size_t length)
{
    form->count = 0;
    if (!length || strlen(body) != length) return false;
    for (char *key = body; key; ) {
        char *next = strchr(key, '&');
        if (next) *next++ = 0;
        char *value = strchr(key, '=');
        if (!value || value == key || form->count >= sizeof(form->items)/sizeof(form->items[0]))
            return false;
        *value++ = 0;
        if (strspn(key, "abcdefghijklmnopqrstuvwxyz_0123456789") != strlen(key) ||
            form_value(form, key)) return false;
        char *out = value;
        for (char *p = value; *p; ++p) {
            unsigned char c = (unsigned char)*p;
            if (c == '+') c = ' ';
            else if (c == '%') {
                if (!p[1] || !p[2]) return false;
                int a = form_hex(p[1]), b = form_hex(p[2]);
                if (a < 0 || b < 0) return false;
                c = (unsigned char)(a * 16 + b);
                p += 2;
            }
            if (c < 32 || c == 127) return false;
            *out++ = (char)c;
        }
        *out = 0;
        form->items[form->count++] = (form_field_t){key, value};
        key = next;
    }
    return true;
}

static inline bool form_uint(const char *text, uint32_t limit, uint32_t *value)
{
    if (!text || !*text) return false;
    uint32_t n = 0;
    for (; *text; text++) {
        if (*text < '0' || *text > '9') return false;
        unsigned digit = *text - '0';
        if (digit > limit || n > (limit - digit) / 10) return false;
        n = n * 10 + digit;
    }
    *value = n;
    return true;
}
