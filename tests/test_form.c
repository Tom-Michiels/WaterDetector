#include "../gateway_node/main/form.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    char body[] = "ssid=Test+wifi&password=A%26B%2Bc%3D%25&sender=&rise_enabled=0";
    web_form_t form;
    assert(form_parse(&form, body, strlen(body)));
    assert(form.count == 4 && !strcmp(form_value(&form, "ssid"), "Test wifi"));
    assert(!strcmp(form_value(&form, "password"), "A&B+c=%"));
    assert(!strcmp(form_value(&form, "sender"), ""));
    assert(!form_value(&form, "word"));
    uint32_t n = 1;
    assert(form_uint(form_value(&form, "rise_enabled"), 1, &n) && !n);
    assert(form_uint("65535", 65535, &n) && n == 65535);
    assert(!form_uint("65536", 65535, &n));
    assert(!form_uint("42949672960", UINT32_MAX, &n));
    assert(!form_uint("2", 1, &n));
    assert(!form_uint("", 10, &n));
    const char *invalid[] = {"", "a=%", "a=%GG", "a=%00", "a=%0A", "a=1&a=2", "a=1&", "a", "=1"};
    for (unsigned i=0; i<sizeof(invalid)/sizeof(invalid[0]); ++i) {
        char buf[64];
        strcpy(buf, invalid[i]);
        assert(!form_parse(&form, buf, strlen(buf)));
    }
    puts("Volledige formuliervelden, codering, lengtes en getalgrenzen OK");
}
