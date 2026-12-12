#ifndef LDG_SYS_MEDIA_PROPS_H
#define LDG_SYS_MEDIA_PROPS_H

#include <dangling/core/bits.h>
#include <dangling/sys/info.h>

struct sd_bus_message;

#define LDG_SYS_MEDIA_CAN_PLAY LDG_BIT(0)
#define LDG_SYS_MEDIA_CAN_PAUSE LDG_BIT(1)
#define LDG_SYS_MEDIA_CAN_NEXT LDG_BIT(2)
#define LDG_SYS_MEDIA_CAN_PREV LDG_BIT(3)
#define LDG_SYS_MEDIA_CAN_ALL (LDG_SYS_MEDIA_CAN_PLAY | LDG_SYS_MEDIA_CAN_PAUSE | LDG_SYS_MEDIA_CAN_NEXT | LDG_SYS_MEDIA_CAN_PREV)

uint32_t ldg_sys_media_props_rd(struct sd_bus_message *reply, ldg_sys_media_info_t *out, uint8_t *can);
uint8_t ldg_sys_media_root_browser_is(struct sd_bus_message *reply, const char *instance);

#endif
