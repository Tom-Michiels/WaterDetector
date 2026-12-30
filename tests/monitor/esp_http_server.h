#pragma once
#include <stddef.h>
#include <stdint.h>
typedef int esp_err_t;
typedef struct { size_t content_len; const char *body; } httpd_req_t;
#define ESP_OK 0
#define ESP_FAIL -1
#define HTTPD_400_BAD_REQUEST 400
#define HTTPD_500_INTERNAL_SERVER_ERROR 500
int httpd_req_recv(httpd_req_t*,char*,size_t);
int httpd_resp_send_err(httpd_req_t*,int,const char*);
int httpd_resp_sendstr(httpd_req_t*,const char*);
static inline size_t httpd_req_get_hdr_value_len(httpd_req_t *req,const char *key){(void)req;(void)key;return 0;}
static inline int httpd_req_get_hdr_value_str(httpd_req_t *req,const char *key,char *buf,size_t n){(void)req;(void)key;(void)buf;(void)n;return -1;}
