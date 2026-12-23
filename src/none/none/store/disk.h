#ifndef LDG_STORE_DISK_H
#define LDG_STORE_DISK_H

#include <dangling/io/file.h>
#include <dangling/io/path.h>

#define LDG_STORE_DISK_SPARSE 0x80U
#define LDG_STORE_DISK_CRC_SEED 0U

uint32_t ldg_store_disk_open(const char *path, uint32_t flags, ldg_io_file_t *out);
uint32_t ldg_store_disk_close(ldg_io_file_t *file);
uint32_t ldg_store_disk_lock_open(const char *path, ldg_io_file_t *out);
uint32_t ldg_store_disk_lock(const char *path, const char *dir, ldg_io_file_t *out);
uint32_t ldg_store_disk_rd(ldg_io_file_t *file, void *dst, uint64_t len);
uint32_t ldg_store_disk_wr(ldg_io_file_t *file, const void *src, uint64_t len);
uint32_t ldg_store_disk_path_get(const char *path, char *out);
uint32_t ldg_store_disk_dir_create(const char *dir, char *buff);
uint32_t ldg_store_disk_dir_sync(const char *dir);
uint32_t ldg_store_disk_dir_each(const char *dir, void *buff, uint32_t cap, uint32_t (*cb)(void *user, const char *name), void *user);
uint32_t ldg_store_disk_blk_ck(const char *dir, uint32_t stride, char *buff);
uint32_t ldg_store_disk_prefix_reclaim(ldg_io_file_t *file, uint64_t end);
uint32_t ldg_store_disk_replace(const char *temp, const char *path);
uint32_t ldg_store_disk_publish(const char *temp, const char *path, const char *dir, uint8_t *uncertain);
uint8_t ldg_store_disk_crc_hw_is(void);
uint32_t ldg_store_disk_crc_get(uint8_t hw, uint32_t crc, const void *data, uint64_t len, uint32_t *out);
uint32_t ldg_store_disk_crc_nibble_get(uint32_t crc, const void *data, uint64_t len, uint32_t *out);
uint32_t ldg_store_disk_crc_hw(uint32_t crc, const uint8_t *data, uint64_t len);

#endif
