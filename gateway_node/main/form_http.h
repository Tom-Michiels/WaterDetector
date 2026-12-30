#pragma once
#include "esp_http_server.h"
#include "form.h"

// Reject browser submissions from another origin. Native API clients can omit Origin.
static inline bool local_form_origin(httpd_req_t *req)
{
    size_t len = httpd_req_get_hdr_value_len(req, "Origin");
    if (!len) return true;
    char origin[160], host[152];
    return len < sizeof(origin) &&
        httpd_req_get_hdr_value_str(req, "Origin", origin, sizeof(origin)) == ESP_OK &&
        httpd_req_get_hdr_value_str(req, "Host", host, sizeof(host)) == ESP_OK &&
        !strncmp(origin, "http://", 7) && !strcmp(origin + 7, host);
}

static inline bool read_form(httpd_req_t *req, char *body, size_t size, web_form_t *form)
{
    if (!local_form_origin(req) || !req->content_len || req->content_len >= size)
        return false;
    size_t n = 0;
    while (n < req->content_len) {
        int got = httpd_req_recv(req, body + n, req->content_len - n);
        if (got <= 0) return false;
        n += got;
    }
    body[n] = 0;
    return form_parse(form, body, n);
}
