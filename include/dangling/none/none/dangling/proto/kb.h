#ifndef LDG_PROTO_KB_H
#define LDG_PROTO_KB_H

#include <stdint.h>

#include <dangling/core/bits.h>
#include <dangling/core/macros.h>

#define LDG_PROTO_KB_KEY_ESCAPE 0x01U
#define LDG_PROTO_KB_KEY_F1 0x02U
#define LDG_PROTO_KB_KEY_F2 0x03U
#define LDG_PROTO_KB_KEY_F3 0x04U
#define LDG_PROTO_KB_KEY_F4 0x05U
#define LDG_PROTO_KB_KEY_F5 0x06U
#define LDG_PROTO_KB_KEY_F6 0x07U
#define LDG_PROTO_KB_KEY_F7 0x08U
#define LDG_PROTO_KB_KEY_F8 0x09U
#define LDG_PROTO_KB_KEY_F9 0x0AU
#define LDG_PROTO_KB_KEY_F10 0x0BU
#define LDG_PROTO_KB_KEY_F11 0x0CU
#define LDG_PROTO_KB_KEY_F12 0x0DU
#define LDG_PROTO_KB_KEY_PRINT_SCREEN 0x0EU
#define LDG_PROTO_KB_KEY_SCROLL_LOCK 0x0FU
#define LDG_PROTO_KB_KEY_PAUSE 0x10U

#define LDG_PROTO_KB_KEY_GRAVE 0x11U
#define LDG_PROTO_KB_KEY_1 0x12U
#define LDG_PROTO_KB_KEY_2 0x13U
#define LDG_PROTO_KB_KEY_3 0x14U
#define LDG_PROTO_KB_KEY_4 0x15U
#define LDG_PROTO_KB_KEY_5 0x16U
#define LDG_PROTO_KB_KEY_6 0x17U
#define LDG_PROTO_KB_KEY_7 0x18U
#define LDG_PROTO_KB_KEY_8 0x19U
#define LDG_PROTO_KB_KEY_9 0x1AU
#define LDG_PROTO_KB_KEY_0 0x1BU
#define LDG_PROTO_KB_KEY_MINUS 0x1CU
#define LDG_PROTO_KB_KEY_EQUALS 0x1DU
#define LDG_PROTO_KB_KEY_BACKSPACE 0x1EU

#define LDG_PROTO_KB_KEY_TAB 0x1FU
#define LDG_PROTO_KB_KEY_Q 0x20U
#define LDG_PROTO_KB_KEY_W 0x21U
#define LDG_PROTO_KB_KEY_E 0x22U
#define LDG_PROTO_KB_KEY_R 0x23U
#define LDG_PROTO_KB_KEY_T 0x24U
#define LDG_PROTO_KB_KEY_Y 0x25U
#define LDG_PROTO_KB_KEY_U 0x26U
#define LDG_PROTO_KB_KEY_I 0x27U
#define LDG_PROTO_KB_KEY_O 0x28U
#define LDG_PROTO_KB_KEY_P 0x29U
#define LDG_PROTO_KB_KEY_LEFT_BRACKET 0x2AU
#define LDG_PROTO_KB_KEY_RIGHT_BRACKET 0x2BU
#define LDG_PROTO_KB_KEY_BACKSLASH 0x2CU

#define LDG_PROTO_KB_KEY_CAPS_LOCK 0x2DU
#define LDG_PROTO_KB_KEY_A 0x2EU
#define LDG_PROTO_KB_KEY_S 0x2FU
#define LDG_PROTO_KB_KEY_D 0x30U
#define LDG_PROTO_KB_KEY_F 0x31U
#define LDG_PROTO_KB_KEY_G 0x32U
#define LDG_PROTO_KB_KEY_H 0x33U
#define LDG_PROTO_KB_KEY_J 0x34U
#define LDG_PROTO_KB_KEY_K 0x35U
#define LDG_PROTO_KB_KEY_L 0x36U
#define LDG_PROTO_KB_KEY_SEMICOLON 0x37U
#define LDG_PROTO_KB_KEY_APOSTROPHE 0x38U
#define LDG_PROTO_KB_KEY_ENTER 0x39U

#define LDG_PROTO_KB_KEY_LEFT_SHIFT 0x3AU
#define LDG_PROTO_KB_KEY_Z 0x3BU
#define LDG_PROTO_KB_KEY_X 0x3CU
#define LDG_PROTO_KB_KEY_C 0x3DU
#define LDG_PROTO_KB_KEY_V 0x3EU
#define LDG_PROTO_KB_KEY_B 0x3FU
#define LDG_PROTO_KB_KEY_N 0x40U
#define LDG_PROTO_KB_KEY_M 0x41U
#define LDG_PROTO_KB_KEY_COMMA 0x42U
#define LDG_PROTO_KB_KEY_PERIOD 0x43U
#define LDG_PROTO_KB_KEY_SLASH 0x44U
#define LDG_PROTO_KB_KEY_RIGHT_SHIFT 0x45U

#define LDG_PROTO_KB_KEY_LEFT_CTRL 0x46U
#define LDG_PROTO_KB_KEY_LEFT_ALT 0x47U
#define LDG_PROTO_KB_KEY_SPACE 0x48U
#define LDG_PROTO_KB_KEY_RIGHT_ALT 0x49U
#define LDG_PROTO_KB_KEY_RIGHT_CTRL 0x4AU

#define LDG_PROTO_KB_KEY_INSERT 0x4BU
#define LDG_PROTO_KB_KEY_HOME 0x4CU
#define LDG_PROTO_KB_KEY_PAGE_UP 0x4DU
#define LDG_PROTO_KB_KEY_DELETE 0x4EU
#define LDG_PROTO_KB_KEY_END 0x4FU
#define LDG_PROTO_KB_KEY_PAGE_DOWN 0x50U
#define LDG_PROTO_KB_KEY_UP 0x51U
#define LDG_PROTO_KB_KEY_LEFT 0x52U
#define LDG_PROTO_KB_KEY_DOWN 0x53U
#define LDG_PROTO_KB_KEY_RIGHT 0x54U

#define LDG_PROTO_KB_KEY_NUM_LOCK 0x55U
#define LDG_PROTO_KB_KEY_KEYPAD_DIVIDE 0x56U
#define LDG_PROTO_KB_KEY_KEYPAD_MULTIPLY 0x57U
#define LDG_PROTO_KB_KEY_KEYPAD_MINUS 0x58U
#define LDG_PROTO_KB_KEY_KEYPAD_7 0x59U
#define LDG_PROTO_KB_KEY_KEYPAD_8 0x5AU
#define LDG_PROTO_KB_KEY_KEYPAD_9 0x5BU
#define LDG_PROTO_KB_KEY_KEYPAD_PLUS 0x5CU
#define LDG_PROTO_KB_KEY_KEYPAD_4 0x5DU
#define LDG_PROTO_KB_KEY_KEYPAD_5 0x5EU
#define LDG_PROTO_KB_KEY_KEYPAD_6 0x5FU
#define LDG_PROTO_KB_KEY_KEYPAD_1 0x60U
#define LDG_PROTO_KB_KEY_KEYPAD_2 0x61U
#define LDG_PROTO_KB_KEY_KEYPAD_3 0x62U
#define LDG_PROTO_KB_KEY_KEYPAD_ENTER 0x63U
#define LDG_PROTO_KB_KEY_KEYPAD_0 0x64U
#define LDG_PROTO_KB_KEY_KEYPAD_DECIMAL 0x65U

#define LDG_PROTO_KB_MOD_LEFT_SHIFT 0x01U
#define LDG_PROTO_KB_MOD_RIGHT_SHIFT 0x02U
#define LDG_PROTO_KB_MOD_LEFT_CTRL 0x04U
#define LDG_PROTO_KB_MOD_RIGHT_CTRL 0x08U
#define LDG_PROTO_KB_MOD_LEFT_ALT 0x10U
#define LDG_PROTO_KB_MOD_RIGHT_ALT 0x20U
#define LDG_PROTO_KB_MOD_MASK 0x3FU
#define LDG_PROTO_KB_RESERVED 0x40U
#define LDG_PROTO_KB_PRESS 0x80U
#define LDG_PROTO_KB_EVENT_SIZE 2U

typedef struct ldg_proto_kb_event
{
    uint8_t key_id;
    uint8_t state;
} ldg_proto_kb_event_t;

typedef struct ldg_proto_kb_state
{
    uint8_t held[(LDG_PROTO_KB_KEY_KEYPAD_DECIMAL + LDG_BYTE_BITS - 1U) / LDG_BYTE_BITS];
    uint8_t mods;
} ldg_proto_kb_state_t;

typedef struct ldg_proto_kb_stream
{
    uint8_t key_id;
    uint8_t pending_is;
} ldg_proto_kb_stream_t;

LDG_EXPORT uint32_t ldg_proto_kb_key_state_set(ldg_proto_kb_state_t *state, uint8_t key_id, uint8_t down_is, ldg_proto_kb_event_t *out);
LDG_EXPORT uint32_t ldg_proto_kb_event_encode(const ldg_proto_kb_event_t *event, uint8_t out[LDG_PROTO_KB_EVENT_SIZE]);
LDG_EXPORT uint32_t ldg_proto_kb_event_decode(const uint8_t src[LDG_PROTO_KB_EVENT_SIZE], ldg_proto_kb_event_t *out);
LDG_EXPORT uint32_t ldg_proto_kb_stream_decode(ldg_proto_kb_stream_t *stream, const uint8_t *src, uint64_t len, uint8_t final_is, ldg_proto_kb_event_t *out, uint64_t *out_used);

#endif
