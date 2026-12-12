#include <dangling/core/err.h>
#include <dangling/proto/kb.h>

static uint8_t kb_mod_mask_get(uint8_t key_id)
{
    switch (key_id)
    {
        case LDG_PROTO_KB_KEY_LEFT_SHIFT:
            return LDG_PROTO_KB_MOD_LEFT_SHIFT;
        case LDG_PROTO_KB_KEY_RIGHT_SHIFT:
            return LDG_PROTO_KB_MOD_RIGHT_SHIFT;
        case LDG_PROTO_KB_KEY_LEFT_CTRL:
            return LDG_PROTO_KB_MOD_LEFT_CTRL;
        case LDG_PROTO_KB_KEY_RIGHT_CTRL:
            return LDG_PROTO_KB_MOD_RIGHT_CTRL;
        case LDG_PROTO_KB_KEY_LEFT_ALT:
            return LDG_PROTO_KB_MOD_LEFT_ALT;
        case LDG_PROTO_KB_KEY_RIGHT_ALT:
            return LDG_PROTO_KB_MOD_RIGHT_ALT;
        default:
            return 0;
    }
}

static uint8_t kb_key_valid_is(uint8_t key_id)
{
    return key_id >= LDG_PROTO_KB_KEY_ESCAPE && key_id <= LDG_PROTO_KB_KEY_KEYPAD_DECIMAL;
}

static uint8_t kb_event_valid_is(uint8_t key_id, uint8_t state)
{
    uint8_t mod = 0;

    if (kb_key_valid_is(key_id) != LDG_TRUTH_TRUE || (state & LDG_PROTO_KB_RESERVED)) { return LDG_TRUTH_FALSE; }

    mod = kb_mod_mask_get(key_id);
    if (!mod) { return LDG_TRUTH_TRUE; }

    if (state & LDG_PROTO_KB_PRESS) { return (state & mod) != 0; }

    return (state & mod) == 0;
}

uint32_t ldg_proto_kb_key_state_set(ldg_proto_kb_state_t *state, uint8_t key_id, uint8_t down_is, ldg_proto_kb_event_t *out)
{
    uint8_t idx = 0;
    uint8_t mask = 0;
    uint8_t mod = 0;
    uint8_t *held = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    out->key_id = 0;
    out->state = 0;
    if (LDG_UNLIKELY(!state)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(kb_key_valid_is(key_id) != LDG_TRUTH_TRUE || down_is > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    idx = (uint8_t)(key_id - LDG_PROTO_KB_KEY_ESCAPE);
    held = &state->held[idx / LDG_BYTE_BITS];
    mask = (uint8_t)LDG_BIT(idx % LDG_BYTE_BITS);
    if (((*held & mask) != 0) == down_is) { return LDG_ERR_AGAIN; }

    mod = kb_mod_mask_get(key_id);
    if (down_is)
    {
        *held |= mask;
        state->mods |= mod;
    }
    else
    {
        *held &= (uint8_t) ~mask;
        state->mods &= (uint8_t) ~mod;
    }

    out->key_id = key_id;
    out->state = state->mods;
    if (down_is) { out->state |= LDG_PROTO_KB_PRESS; }

    return LDG_ERR_AOK;
}

uint32_t ldg_proto_kb_event_encode(const ldg_proto_kb_event_t *event, uint8_t out[LDG_PROTO_KB_EVENT_SIZE])
{
    if (LDG_UNLIKELY(!event || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(kb_event_valid_is(event->key_id, event->state) != LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    out[0] = event->key_id;
    out[1] = event->state;
    return LDG_ERR_AOK;
}

uint32_t ldg_proto_kb_event_decode(const uint8_t src[LDG_PROTO_KB_EVENT_SIZE], ldg_proto_kb_event_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (src && kb_event_valid_is(src[0], src[1]) == LDG_TRUTH_TRUE)
    {
        out->key_id = src[0];
        out->state = src[1];
        return LDG_ERR_AOK;
    }

    out->key_id = 0;
    out->state = 0;
    if (LDG_UNLIKELY(!src)) { return LDG_ERR_FUNC_ARG_NULL; }

    return LDG_ERR_IO_FMT;
}

uint32_t ldg_proto_kb_stream_decode(ldg_proto_kb_stream_t *stream, const uint8_t *src, uint64_t len, uint8_t final_is, ldg_proto_kb_event_t *out, uint64_t *out_used)
{
    uint8_t record[LDG_PROTO_KB_EVENT_SIZE] = LDG_ARR_ZERO_INIT;

    if (LDG_UNLIKELY(!out || !out_used)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_used = 0;
    out->key_id = 0;
    out->state = 0;
    if (LDG_UNLIKELY(!stream || (!src && len))) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(final_is > LDG_TRUTH_TRUE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (!stream->pending_is && len)
    {
        stream->key_id = src[0];
        stream->pending_is = LDG_TRUTH_TRUE;
        *out_used = 1;
    }

    if (*out_used < len)
    {
        record[0] = stream->key_id;
        record[1] = src[*out_used];
        ++*out_used;
        stream->pending_is = LDG_TRUTH_FALSE;
        return ldg_proto_kb_event_decode(record, out);
    }

    if (!final_is) { return LDG_ERR_AGAIN; }

    if (!stream->pending_is) { return LDG_ERR_EOF; }

    stream->pending_is = LDG_TRUTH_FALSE;
    return LDG_ERR_IO_FMT;
}
