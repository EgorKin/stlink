#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <stlink.h>
#include <chipid.h>
#include <common_flash.h>
#include <read_write.h>
#include <usb.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

typedef struct {
    uint32_t chip_id;
    uint32_t core_id;
    uint32_t flash_base;
    uint32_t flash_size;
    uint32_t sram_size;
    char dev_type[64];
} stlink_dev_info_t;

EXPORT void wrap_init_chipids(void) {
    init_chipids(NULL);
}

EXPORT stlink_t* wrap_open_usb(void) {
    return stlink_open_usb(0, 1, NULL, 0);
}

EXPORT void wrap_close(stlink_t *sl) {
    if (sl) {
        stlink_exit_debug_mode(sl);
        stlink_close(sl);
    }
}

EXPORT void wrap_get_dev_info(stlink_t *sl, stlink_dev_info_t *info) {
    if (!sl || !info) return;
    info->chip_id    = sl->chip_id;
    info->core_id    = sl->core_id;
    info->flash_base = sl->flash_base;
    info->flash_size = (uint32_t)sl->flash_size;
    info->sram_size  = (uint32_t)sl->sram_size;

    const struct stlink_chipid_params *params = stlink_chipid_get_params(sl->chip_id);
    if (params && params->dev_type) {
        strncpy(info->dev_type, params->dev_type, sizeof(info->dev_type) - 1);
        info->dev_type[sizeof(info->dev_type) - 1] = '\0';
    } else {
        info->dev_type[0] = '\0';
    }
}

EXPORT int32_t wrap_read_flash_chunk(stlink_t *sl, uint32_t addr, uint8_t *dst, uint16_t len) {
    if (stlink_read_mem32(sl, addr, len) < 0 || sl->q_len < 0) {
        return -1;
    }
    memcpy(dst, sl->q_buf, len);
    return 0;
}

EXPORT int32_t wrap_write_flash(stlink_t *sl, uint8_t *data, uint32_t size, uint32_t addr) {
    int32_t res = stlink_mwrite_flash(sl, data, size, addr, SECTION_ERASE);
	if (res == 0) {
        stlink_exit_debug_mode(sl);
        stlink_reset(sl, RESET_AUTO);
        stlink_enter_swd_mode(sl);
    }
    return res;
}

EXPORT int32_t wrap_erase_mass(stlink_t *sl) {
    int32_t res = stlink_erase_flash_mass(sl);
	if (res == 0) {
        stlink_exit_debug_mode(sl);
        stlink_reset(sl, RESET_AUTO);
        stlink_enter_swd_mode(sl);
    }
    return res;
}

EXPORT void wrap_reset(stlink_t *sl) {
    stlink_exit_debug_mode(sl);
    stlink_reset(sl, RESET_AUTO);
    stlink_enter_swd_mode(sl);
}

EXPORT int32_t wrap_parse_ihex(const char *path, uint8_t **out_mem, uint32_t *out_size, uint32_t *out_begin) {
    return stlink_parse_ihex(path, 0, out_mem, out_size, out_begin);
}

EXPORT void wrap_free_mem(void *ptr) {
    free(ptr);
}
