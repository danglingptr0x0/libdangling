#include <nmmintrin.h>
#include <string.h>

#include "../../../none/none/store/disk.h"

uint32_t ldg_store_disk_crc_sse42(uint32_t crc, const uint8_t *data, uint64_t len)
{
    uint64_t word = 0;
    uint64_t acc = ~crc;

    while (len >= sizeof(word))
    {
        memcpy(&word, data, sizeof(word));
        acc = _mm_crc32_u64(acc, word);
        data += sizeof(word);
        len -= sizeof(word);
    }
    crc = (uint32_t)acc;
    while (len)
    {
        crc = _mm_crc32_u8(crc, *data++);
        len--;
    }
    return ~crc;
}
