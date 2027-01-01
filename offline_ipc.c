// Link the Blood preset editor on hosts without the Linux daemon.
#include <stdint.h>
#include <stddef.h>
int32_t hc_ipc_fire(int32_t slot, const uint8_t *ptr, size_t len) {
    (void)slot; (void)ptr; (void)len;
    return -1;
}
int32_t hc_ipc_latest_status(uint8_t *out, size_t cap) {
    (void)out; (void)cap;
    return 0;
}
