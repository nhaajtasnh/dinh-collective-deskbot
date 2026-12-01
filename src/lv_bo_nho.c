// Bộ nhớ của LVGL nằm trong PSRAM (2.1.1).
//
// 2.1.0 thêm hai màn app (~130 đối tượng LVGL). Với malloc thường, mấy mẩu nhỏ này rơi vào RAM
// trong, và Mbed TLS (chỉ cấp phát được ở RAM trong) không còn đủ chỗ bắt tay: bo đứng ở màn
// Wi-Fi với "GET /man-hinh/tien-ve -3" dù sóng tốt, server vẫn sống (01/12/2026 08:51). Đưa
// mọi cấp phát của LVGL sang PSRAM thì RAM trong để dành cho TLS + Wi-Fi.
#include <lvgl.h>
#include <stdlib.h>
#include "esp_heap_caps.h"

#define PS (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)

void lv_mem_init(void) {}
void lv_mem_deinit(void) {}
lv_mem_pool_t lv_mem_add_pool(void *mem, size_t bytes) { LV_UNUSED(mem); LV_UNUSED(bytes); return NULL; }
void lv_mem_remove_pool(lv_mem_pool_t pool) { LV_UNUSED(pool); }

void *lv_malloc_core(size_t size) {
  void *p = heap_caps_malloc(size, PS);
  return p ? p : malloc(size);            // PSRAM đầy (không nên xảy ra) thì lùi về malloc
}
void *lv_realloc_core(void *p, size_t new_size) {
  void *q = heap_caps_realloc(p, new_size, PS);
  return q ? q : realloc(p, new_size);
}
void lv_free_core(void *p) { heap_caps_free(p); }   // free được cả khối của malloc thường

void lv_mem_monitor_core(lv_mem_monitor_t *mon_p) { LV_UNUSED(mon_p); }
lv_result_t lv_mem_test_core(void) { return LV_RESULT_OK; }
