typedef int nvs_handle_t;
#define ESP_ERR_NVS_NOT_FOUND 404
#define NVS_READONLY 0
#define NVS_READWRITE 1
int nvs_open(const char*,int,int*);
int nvs_get_blob(int,const char*,void*,size_t*);
int nvs_set_blob(int,const char*,const void*,size_t);
int nvs_commit(int);
void nvs_close(int);
int nvs_get_u8(int h,const char *k,uint8_t *v);
int nvs_set_u8(int h,const char *k,uint8_t v);
