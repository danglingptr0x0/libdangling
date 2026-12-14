#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <systemd/sd-bus.h>
#include <sys/wait.h>
#include <sys/utsname.h>

#include <dangling/io/path.h>
#include <dangling/io/file.h>
#include <dangling/io/dir.h>
#include <dangling/mem/secure.h>
#include <dangling/str/fmt.h>

#define LDG_SYS_UNAME_FMT "%s %s %s %s %s"
#define LDG_SYS_URL_SCHEME_HTTP "http:"
#define LDG_SYS_URL_SCHEME_HTTPS "https:"
#define LDG_SYS_URL_OPEN_CMD "xdg-open"
#define LDG_SYS_MIME_CMD "xdg-mime"
#define LDG_SYS_NOTIFY_SERVICE "org.freedesktop.Notifications"
#define LDG_SYS_NOTIFY_PATH "/org/freedesktop/Notifications"
#define LDG_SYS_NOTIFY_APP "libdangling"
#define LDG_SYS_NOTIFY_OWNER_CAP 256
#define LDG_SYS_NOTIFY_EPOCH_SHIFT 32
#define LDG_SYS_NOTIFY_HINT_CUNT 1
#define LDG_SYS_NOTIFY_EXPIRE_DEFAULT (-1)
#define LDG_SYS_SELF_EXE_LINK "/proc/self/exe"
#define LDG_SYS_APPS_DIR "applications"
#define LDG_SYS_SCHEME_MIME_PREFIX "x-scheme-handler/"
#define LDG_SYS_DESKTOP_PREFIX "ldg-"
#define LDG_SYS_DESKTOP_EXT ".desktop"
#define LDG_SYS_EXIT_OK 0
#define LDG_SYS_EXIT_EXEC_FAIL 127
#define LDG_SYS_EXIT_FORK_FAIL 126
#define LDG_SYS_PIPE_END_CUNT 2
#define LDG_SYS_PIPE_RD 0
#define LDG_SYS_PIPE_WR 1
#define LDG_SYS_WAIT_NO_FLAG 0
#define LDG_SYS_URL_SCHEME_MAX 32
#define LDG_SYS_APP_NAME_MAX 128
#define LDG_SYS_PATH_BUFF_MAX 512
#define LDG_SYS_EXEC_BUFF_MAX 1024
#define LDG_SYS_DESKTOP_BUFF_MAX 2048
#define LDG_SYS_DIR_MODE 0755
#define LDG_SYS_FILE_MODE 0644
#define LDG_SYS_ARGV_MAX 5
#define LDG_SYS_MEMINFO_PATH "/proc/meminfo"
#define LDG_SYS_MEMINFO_AVAIL_KEY "MemAvailable:"
#define LDG_SYS_MEMINFO_LN_MAX 256
#define LDG_SYS_MEMINFO_RD_MODE "r"
#define LDG_SYS_ASCII_ZERO '0'
#define LDG_SYS_CACHE_LEVEL_PATH "/sys/devices/system/cpu/cpu%u32/cache/index%u32/level"
#define LDG_SYS_CACHE_WIDTH_PATH "/sys/devices/system/cpu/cpu%u32/cache/index%u32/size"
#define LDG_SYS_CPU_PERF_LIST_PATH "/sys/devices/cpu_core/cpus"
#define LDG_SYS_CACHE_IDX_MAX 10
#define LDG_SYS_SYSFS_TEXT_MAX 64
#define LDG_SYS_CPU_CLASS_BASE 0
#define LDG_SYS_CPU_CLASS_PERF 1
#define LDG_SYS_SCALE_KIB 'K'
#define LDG_SYS_SCALE_MIB 'M'
#define LDG_SYS_LIST_RANGE_SEP '-'
#define LDG_SYS_CURSOR_STEP 1

#include <dangling/sys/info.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/str/str.h>
#include <dangling/str/fmt.h>
#include <dangling/thread/sync.h>

uint32_t ldg_sys_hostname_get(char *buff, uint64_t buff_size)
{
    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(memset(buff, 0, (uint64_t)buff_size) != buff)) { return LDG_ERR_MEM_BAD; }

    if (LDG_UNLIKELY(gethostname(buff, (uint64_t)buff_size - LDG_STR_TERM_SIZE) < 0)) { return LDG_ERR_IO_RD; }

    buff[buff_size - LDG_STR_TERM_SIZE] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_cpu_cunt_get(uint32_t *cunt)
{
    int64_t res = 0;

    if (LDG_UNLIKELY(!cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *cunt = 0;

    res = (int64_t)sysconf(_SC_NPROCESSORS_ONLN);
    if (LDG_UNLIKELY(res <= 0)) { return LDG_ERR_UNSUPPORTED; }

    *cunt = (uint32_t)res;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_page_size_get(uint64_t *size)
{
    int64_t res = 0;

    if (LDG_UNLIKELY(!size)) { return LDG_ERR_FUNC_ARG_NULL; }

    *size = 0;

    res = (int64_t)sysconf(_SC_PAGESIZE);
    if (LDG_UNLIKELY(res <= 0)) { return LDG_ERR_UNSUPPORTED; }

    *size = (uint64_t)res;

    return LDG_ERR_AOK;
}

static uint32_t sys_sysfs_text_get(const char *path, char *buff, uint64_t cap)
{
    FILE *node = 0x0;
    uint8_t got = 0;

    if (LDG_UNLIKELY(!path || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    buff[0] = LDG_STR_TERM;

    node = fopen(path, LDG_SYS_MEMINFO_RD_MODE);
    if (!node) { return LDG_ERR_IO_NOT_FOUND; }

    got = fgets(buff, (int32_t)cap, node) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(fclose(node) != 0)) { return LDG_ERR_IO_CLOSE; }

    if (got != LDG_TRUTH_TRUE) { return LDG_ERR_IO_RD; }

    return LDG_ERR_AOK;
}

static uint64_t sys_digits_take(const char *text, uint64_t *cursor)
{
    uint64_t val = 0;

    while (ldg_char_digit_is((uint8_t)text[*cursor]) == LDG_TRUTH_TRUE)
    {
        val = (val * LDG_BASE_DEC) + (uint64_t)(text[*cursor] - LDG_SYS_ASCII_ZERO);
        *cursor = *cursor + LDG_SYS_CURSOR_STEP;
    }

    return val;
}

static uint8_t sys_cpu_list_holds_is(const char *path, uint32_t cpu_idx)
{
    char text[LDG_SYS_SYSFS_TEXT_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t cursor = 0;
    uint64_t low = 0;
    uint64_t high = 0;

    if (sys_sysfs_text_get(path, text, LDG_SYS_SYSFS_TEXT_MAX) != LDG_ERR_AOK) { return LDG_TRUTH_FALSE; }

    while (text[cursor] != LDG_STR_TERM)
    {
        if (ldg_char_digit_is((uint8_t)text[cursor]) != LDG_TRUTH_TRUE)
        {
            cursor = cursor + LDG_SYS_CURSOR_STEP;
            continue;
        }

        low = sys_digits_take(text, &cursor);
        high = low;

        if (text[cursor] == LDG_SYS_LIST_RANGE_SEP)
        {
            cursor = cursor + LDG_SYS_CURSOR_STEP;
            high = sys_digits_take(text, &cursor);
        }

        if ((uint64_t)cpu_idx >= low && (uint64_t)cpu_idx <= high) { return LDG_TRUTH_TRUE; }
    }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_sys_cpu_cache_width_get(uint32_t cpu_idx, uint32_t level, uint64_t *out)
{
    char path[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char text[LDG_SYS_SYSFS_TEXT_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t path_len = 0;
    uint64_t cursor = 0;
    uint64_t found = 0;
    uint64_t width = 0;
    uint32_t idx = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(level == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    for (idx = 0; idx < LDG_SYS_CACHE_IDX_MAX; idx++)
    {
        if (ldg_str_fmt(path, LDG_SYS_PATH_BUFF_MAX, &path_len, LDG_SYS_CACHE_LEVEL_PATH, cpu_idx, idx) != LDG_ERR_AOK) { return LDG_ERR_IO_FMT; }

        if (sys_sysfs_text_get(path, text, LDG_SYS_SYSFS_TEXT_MAX) != LDG_ERR_AOK) { continue; }

        cursor = 0;
        found = sys_digits_take(text, &cursor);

        if (found != (uint64_t)level) { continue; }

        if (ldg_str_fmt(path, LDG_SYS_PATH_BUFF_MAX, &path_len, LDG_SYS_CACHE_WIDTH_PATH, cpu_idx, idx) != LDG_ERR_AOK) { return LDG_ERR_IO_FMT; }

        if (sys_sysfs_text_get(path, text, LDG_SYS_SYSFS_TEXT_MAX) != LDG_ERR_AOK) { return LDG_ERR_IO_RD; }

        cursor = 0;
        width = sys_digits_take(text, &cursor);

        if (text[cursor] == LDG_SYS_SCALE_KIB) { width = width * LDG_KIB; }
        else if (text[cursor] == LDG_SYS_SCALE_MIB) { width = width * LDG_MIB; }

        if (LDG_UNLIKELY(width == 0)) { return LDG_ERR_NOT_FOUND; }

        *out = width;

        return LDG_ERR_AOK;
    }

    return LDG_ERR_NOT_FOUND;
}

uint32_t ldg_sys_cpu_class_get(uint32_t cpu_idx, uint32_t *out)
{
    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = LDG_SYS_CPU_CLASS_BASE;

    if (sys_cpu_list_holds_is(LDG_SYS_CPU_PERF_LIST_PATH, cpu_idx) == LDG_TRUTH_TRUE) { *out = LDG_SYS_CPU_CLASS_PERF; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_mem_total_get(uint64_t *out)
{
    int64_t pages = 0;
    int64_t page_width = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    pages = (int64_t)sysconf(_SC_PHYS_PAGES);
    if (LDG_UNLIKELY(pages <= 0)) { return LDG_ERR_UNSUPPORTED; }

    page_width = (int64_t)sysconf(_SC_PAGESIZE);
    if (LDG_UNLIKELY(page_width <= 0)) { return LDG_ERR_UNSUPPORTED; }

    *out = (uint64_t)pages * (uint64_t)page_width;

    return LDG_ERR_AOK;
}

static uint32_t sys_mem_free_get(uint64_t *out)
{
    int64_t pages = 0;
    int64_t page_width = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    pages = (int64_t)sysconf(_SC_AVPHYS_PAGES);
    if (LDG_UNLIKELY(pages <= 0)) { return LDG_ERR_UNSUPPORTED; }

    page_width = (int64_t)sysconf(_SC_PAGESIZE);
    if (LDG_UNLIKELY(page_width <= 0)) { return LDG_ERR_UNSUPPORTED; }

    *out = (uint64_t)pages * (uint64_t)page_width;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_mem_avail_get(uint64_t *out)
{
    char ln[LDG_SYS_MEMINFO_LN_MAX] = LDG_ARR_ZERO_INIT;
    FILE *meminfo = 0x0;
    uint64_t kib = 0;
    uint64_t idx = 0;
    uint64_t key_len = 0;
    uint8_t matched = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (LDG_UNLIKELY(ldg_str_len_get(LDG_SYS_MEMINFO_AVAIL_KEY, LDG_SYS_MEMINFO_LN_MAX, &key_len) != LDG_ERR_AOK)) { return LDG_ERR_UNSUPPORTED; }

    meminfo = fopen(LDG_SYS_MEMINFO_PATH, LDG_SYS_MEMINFO_RD_MODE);
    if (!meminfo) { return sys_mem_free_get(out); }

    while (fgets(ln, (int32_t)LDG_SYS_MEMINFO_LN_MAX, meminfo))
    {
        matched = LDG_TRUTH_TRUE;
        for (idx = 0; idx < key_len; idx++) { if (ln[idx] != LDG_SYS_MEMINFO_AVAIL_KEY[idx]) { matched = LDG_TRUTH_FALSE; } }

        if (matched != LDG_TRUTH_TRUE) { continue; }

        for (idx = key_len; ln[idx] != LDG_STR_TERM; idx++)
        {
            if (ldg_char_digit_is((uint8_t)ln[idx]) != LDG_TRUTH_TRUE) { continue; }

            while (ldg_char_digit_is((uint8_t)ln[idx]) == LDG_TRUTH_TRUE)
            {
                kib = (kib * LDG_BASE_DEC) + (uint64_t)(ln[idx] - LDG_SYS_ASCII_ZERO);
                idx++;
            }

            break;
        }

        break;
    }

    if (LDG_UNLIKELY(fclose(meminfo) != 0)) { return LDG_ERR_IO_CLOSE; }

    if (kib == 0) { return sys_mem_free_get(out); }

    *out = kib * LDG_KIB;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_env_get(const char *name, char *buff, uint64_t buff_size)
{
    const char *val = 0x0;

    if (LDG_UNLIKELY(!name || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(memset(buff, 0, (uint64_t)buff_size) != buff)) { return LDG_ERR_MEM_BAD; }

    val = getenv(name);
    if (!val) { return LDG_ERR_NOT_FOUND; }

    return ldg_str_rbrcpy(buff, val, (uint64_t)buff_size);
}

uint32_t ldg_sys_env_set(const char *name, const char *val)
{
    if (LDG_UNLIKELY(!name)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(name[0] == LDG_STR_TERM)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (!val)
    {
        if (LDG_UNLIKELY(unsetenv(name) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(setenv(name, val, LDG_TRUTH_TRUE) != 0)) { return (errno == ENOMEM) ? LDG_ERR_ALLOC_NULL : LDG_ERR_FUNC_ARG_INVALID; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_pid_get(uint64_t *pid)
{
    if (LDG_UNLIKELY(!pid)) { return LDG_ERR_FUNC_ARG_NULL; }

    *pid = (uint64_t)getpid();

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_uname_get(char *buff, uint64_t buff_size)
{
    struct utsname name = LDG_STRUCT_ZERO_INIT;
    uint64_t len = 0;

    if (LDG_UNLIKELY(!buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    buff[0] = LDG_STR_TERM;

    if (LDG_UNLIKELY(uname(&name) != 0)) { return LDG_ERR_UNSUPPORTED; }

    return ldg_str_fmt(buff, buff_size, &len, LDG_SYS_UNAME_FMT, name.sysname, name.nodename, name.release, name.version, name.machine);
}

static uint8_t sys_url_scheme_allowed_is(const char *url)
{
    if (strncmp(url, LDG_SYS_URL_SCHEME_HTTPS, sizeof(LDG_SYS_URL_SCHEME_HTTPS) - LDG_STR_TERM_SIZE) == 0) { return LDG_TRUTH_TRUE; }

    if (strncmp(url, LDG_SYS_URL_SCHEME_HTTP, sizeof(LDG_SYS_URL_SCHEME_HTTP) - LDG_STR_TERM_SIZE) == 0) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static void sys_fd_close(int32_t fd)
{
    if (close(fd) != 0) { return; }
}

static uint32_t sys_detached_spawn(const char *const *argv)
{
    char *const *exec_argv = 0x0;
    int32_t pipe_fd[LDG_SYS_PIPE_END_CUNT] = LDG_ARR_ZERO_INIT;
    int64_t inter = 0;
    int64_t grandchild = 0;
    int64_t got = 0;
    int32_t status = 0;
    int32_t code = 0;

    if (LDG_UNLIKELY(pipe(pipe_fd) != 0)) { return LDG_ERR_IO_OPEN; }

    if (LDG_UNLIKELY(fcntl(pipe_fd[LDG_SYS_PIPE_RD], F_SETFD, FD_CLOEXEC) != 0 || fcntl(pipe_fd[LDG_SYS_PIPE_WR], F_SETFD, FD_CLOEXEC) != 0))
    {
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_WR]);
        return LDG_ERR_IO_OPEN;
    }

    inter = (int64_t)fork();
    if (LDG_UNLIKELY(inter < 0))
    {
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_WR]);
        return LDG_ERR_AGAIN;
    }

    if (inter == 0)
    {
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);

        grandchild = (int64_t)fork();
        if (grandchild < 0) { _exit(LDG_SYS_EXIT_FORK_FAIL); }

        if (grandchild == 0)
        {
            if (ldg_mem_secure_cpy(&exec_argv, &argv, sizeof(exec_argv)) != LDG_ERR_AOK) { _exit(LDG_SYS_EXIT_EXEC_FAIL); }

            execvp(argv[0], exec_argv);
            code = (int32_t)errno;

            if (write(pipe_fd[LDG_SYS_PIPE_WR], &code, sizeof(code)) < 0) { _exit(LDG_SYS_EXIT_EXEC_FAIL); }

            _exit(LDG_SYS_EXIT_EXEC_FAIL);
        }

        _exit(LDG_SYS_EXIT_OK);
    }

    sys_fd_close(pipe_fd[LDG_SYS_PIPE_WR]);

    if (LDG_UNLIKELY(waitpid((pid_t)inter, &status, LDG_SYS_WAIT_NO_FLAG) < 0))
    {
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);
        return LDG_ERR_IO_RD;
    }

    if (LDG_UNLIKELY(!WIFEXITED(status) || WEXITSTATUS(status) != LDG_SYS_EXIT_OK))
    {
        sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);
        return LDG_ERR_AGAIN;
    }

    got = (int64_t)read(pipe_fd[LDG_SYS_PIPE_RD], &code, sizeof(code));

    sys_fd_close(pipe_fd[LDG_SYS_PIPE_RD]);

    if (LDG_UNLIKELY(got > 0)) { return LDG_ERR_IO_NOT_FOUND; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_url_open(const char *url)
{
    const char *argv[LDG_SYS_ARGV_MAX] = LDG_ARR_ZERO_INIT;

    if (LDG_UNLIKELY(!url)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(url[0] == LDG_STR_TERM)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (sys_url_scheme_allowed_is(url) != LDG_TRUTH_TRUE) { return LDG_ERR_FUNC_ARG_INVALID; }

    argv[0] = LDG_SYS_URL_OPEN_CMD;
    argv[1] = url;

    return sys_detached_spawn(argv);
}

static uint8_t sys_url_scheme_valid_is(const char *scheme)
{
    uint64_t idx = 0;

    if (scheme[0] == LDG_STR_TERM) { return LDG_TRUTH_FALSE; }

    if (ldg_char_alpha_is((uint8_t)scheme[0]) != LDG_TRUTH_TRUE) { return LDG_TRUTH_FALSE; }

    for (idx = 0; scheme[idx] != LDG_STR_TERM; idx++)
    {
        if (idx >= LDG_SYS_URL_SCHEME_MAX) { return LDG_TRUTH_FALSE; }

        if (ldg_char_alnum_is((uint8_t)scheme[idx]) == LDG_TRUTH_TRUE) { continue; }

        if (scheme[idx] == '+' || scheme[idx] == '-' || scheme[idx] == '.') { continue; }

        return LDG_TRUTH_FALSE;
    }

    return LDG_TRUTH_TRUE;
}

static uint8_t sys_desktop_val_safe_is(const char *val, uint64_t max, uint8_t is_exec)
{
    uint64_t idx = 0;
    uint8_t ch = 0;

    for (idx = 0; val[idx] != LDG_STR_TERM; idx++)
    {
        if (idx >= max) { return LDG_TRUTH_FALSE; }

        ch = (uint8_t)val[idx];

        if (ch < LDG_ASCII_PRINTABLE_MIN || ch > LDG_ASCII_PRINTABLE_MAX || ch == LDG_ASCII_BSLASH) { return LDG_TRUTH_FALSE; }

        if (is_exec == LDG_TRUTH_TRUE && (ch == LDG_ASCII_QUOTE || ch == '`' || ch == '$' || ch == '%')) { return LDG_TRUTH_FALSE; }
    }

    return LDG_TRUTH_TRUE;
}

static uint32_t sys_self_exec_get(char *buff, uint64_t buff_size)
{
    int64_t len = 0;

    if (LDG_UNLIKELY(ldg_mem_secure_zero(buff, buff_size) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    len = (int64_t)readlink(LDG_SYS_SELF_EXE_LINK, buff, buff_size - LDG_STR_TERM_SIZE);
    if (LDG_UNLIKELY(len <= 0)) { return LDG_ERR_IO_RD; }

    if (LDG_UNLIKELY((uint64_t)len >= buff_size - LDG_STR_TERM_SIZE)) { return LDG_ERR_STR_TRUNC; }

    return LDG_ERR_AOK;
}

static uint32_t sys_desktop_wr(const char *path, const char *content)
{
    ldg_io_file_t *file = 0x0;
    uint64_t wr_cunt = 0;
    uint64_t len = 0;
    uint32_t ret = 0;

    len = (uint64_t)strlen(content);

    ret = ldg_io_file_open(path, LDG_IO_WR_ONLY | LDG_IO_CREATE | LDG_IO_TRUNCATE, LDG_SYS_FILE_MODE, &file);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_io_file_wr(file, content, len, &wr_cunt);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK))
    {
        ldg_io_file_close(file);
        return ret;
    }

    ret = ldg_io_file_close(file);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(wr_cunt != len)) { return LDG_ERR_IO_WR; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_url_scheme_reg(const char *scheme, const char *exec_path, const char *app_name)
{
    char exec_buff[LDG_SYS_EXEC_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char data_dir[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char apps_dir[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char desktop_name[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char desktop_path[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char mime_type[LDG_SYS_PATH_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    char content[LDG_SYS_DESKTOP_BUFF_MAX] = LDG_ARR_ZERO_INIT;
    const char *argv[LDG_SYS_ARGV_MAX] = LDG_ARR_ZERO_INIT;
    uint64_t fmt_len = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!scheme)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (sys_url_scheme_valid_is(scheme) != LDG_TRUTH_TRUE) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (exec_path != 0x0)
    {
        ret = ldg_io_path_resolve(exec_path, exec_buff, sizeof(exec_buff));
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }
    else
    {
        ret = sys_self_exec_get(exec_buff, sizeof(exec_buff));
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (sys_desktop_val_safe_is(exec_buff, LDG_SYS_EXEC_BUFF_MAX, LDG_TRUTH_TRUE) != LDG_TRUTH_TRUE) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (app_name != 0x0 && sys_desktop_val_safe_is(app_name, LDG_SYS_APP_NAME_MAX, LDG_TRUTH_FALSE) != LDG_TRUTH_TRUE) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = ldg_io_path_data_get(data_dir, sizeof(data_dir));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_io_path_join(data_dir, LDG_SYS_APPS_DIR, apps_dir, sizeof(apps_dir));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (ldg_io_path_exists_is(apps_dir) != LDG_TRUTH_TRUE)
    {
        ret = ldg_io_dir_create(apps_dir, LDG_SYS_DIR_MODE);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if (LDG_UNLIKELY(ldg_str_fmt(desktop_name, sizeof(desktop_name), &fmt_len, "%.*s%.*s%.*s", (uint32_t)sizeof(LDG_SYS_DESKTOP_PREFIX), LDG_SYS_DESKTOP_PREFIX, (uint32_t)LDG_SYS_URL_SCHEME_MAX, scheme, (uint32_t)sizeof(LDG_SYS_DESKTOP_EXT), LDG_SYS_DESKTOP_EXT) != LDG_ERR_AOK)) { return LDG_ERR_IO_FMT; }

    ret = ldg_io_path_join(apps_dir, desktop_name, desktop_path, sizeof(desktop_path));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (LDG_UNLIKELY(ldg_str_fmt(mime_type, sizeof(mime_type), &fmt_len, "%.*s%.*s", (uint32_t)sizeof(LDG_SYS_SCHEME_MIME_PREFIX), LDG_SYS_SCHEME_MIME_PREFIX, (uint32_t)LDG_SYS_URL_SCHEME_MAX, scheme) != LDG_ERR_AOK)) { return LDG_ERR_IO_FMT; }

    if (LDG_UNLIKELY(ldg_str_fmt(content, sizeof(content), &fmt_len, "[Desktop Entry]\nType=Application\nName=%.*s\nExec=\"%.*s\" %%u\nNoDisplay=true\nTerminal=false\nMimeType=%.*s;\n", (uint32_t)LDG_SYS_APP_NAME_MAX, app_name ? app_name : scheme, (uint32_t)LDG_SYS_EXEC_BUFF_MAX, exec_buff, (uint32_t)LDG_SYS_PATH_BUFF_MAX, mime_type) != LDG_ERR_AOK)) { return LDG_ERR_IO_FMT; }

    ret = sys_desktop_wr(desktop_path, content);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    argv[0] = LDG_SYS_MIME_CMD;
    argv[1] = "default";
    argv[2] = desktop_name;
    argv[3] = mime_type;

    return sys_detached_spawn(argv);
}

typedef struct ldg_sys_notify_ctx
{
    ldg_mut_t mut;
    sd_bus *bus;
    char owner[LDG_SYS_NOTIFY_OWNER_CAP];
    char icon[LDG_SYS_PATH_BUFF_MAX];
    pthread_once_t once;
    uint32_t mut_res;
    uint32_t epoch;
    uint32_t pid;
} ldg_sys_notify_ctx_t;

static ldg_sys_notify_ctx_t g_sys_notify = { .once = PTHREAD_ONCE_INIT };

static void sys_notify_mut_init_cb(void)
{
    g_sys_notify.mut_res = ldg_mut_init(&g_sys_notify.mut, LDG_TRUTH_FALSE);
}

static uint32_t sys_notify_mut_ready(void)
{
    if (LDG_UNLIKELY(pthread_once(&g_sys_notify.once, sys_notify_mut_init_cb) != 0)) { return LDG_ERR_NOT_INIT; }

    return g_sys_notify.mut_res;
}

uint32_t ldg_sys_notify_icon_set(const char *path)
{
    uint32_t ret = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!path)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = sys_notify_mut_ready();
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    res = ldg_str_rbrcpy(g_sys_notify.icon, path, LDG_SYS_PATH_BUFF_MAX);
    ret = ldg_mut_unlock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return res;
}

uint32_t ldg_sys_notify_tray_icon_set(const char *path)
{
    if (LDG_UNLIKELY(!path)) { return LDG_ERR_FUNC_ARG_NULL; }

    return LDG_ERR_UNSUPPORTED;
}

uint32_t ldg_sys_notify_tip_set(const char *tip)
{
    if (LDG_UNLIKELY(!tip)) { return LDG_ERR_FUNC_ARG_NULL; }

    return LDG_ERR_UNSUPPORTED;
}

static uint32_t sys_notify_bus_open(void)
{
    uint32_t pid = (uint32_t)getpid();

    if (g_sys_notify.bus && g_sys_notify.pid == pid && sd_bus_is_open(g_sys_notify.bus) > 0) { return LDG_ERR_AOK; }

    g_sys_notify.bus = sd_bus_unref(g_sys_notify.bus);
    g_sys_notify.owner[0] = LDG_STR_TERM;
    g_sys_notify.pid = pid;
    if (LDG_UNLIKELY(sd_bus_open_user(&g_sys_notify.bus) < 0)) { return LDG_ERR_IO_OPEN; }

    return LDG_ERR_AOK;
}

static uint32_t sys_notify_publish(uint64_t id, const char *title, const char *body, ldg_sys_notify_level_t level, uint64_t *out)
{
    sd_bus_message *reply = 0x0;
    const char *dst = id ? g_sys_notify.owner : LDG_SYS_NOTIFY_SERVICE;
    const char *sender = 0x0;
    uint32_t native = 0;
    uint32_t res = 0;
    int32_t status = 0;

    res = sys_notify_bus_open();
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (id && (!dst[0] || (id >> LDG_SYS_NOTIFY_EPOCH_SHIFT) != g_sys_notify.epoch)) { return LDG_ERR_NOT_FOUND; }

    status = sd_bus_call_method(g_sys_notify.bus, dst, LDG_SYS_NOTIFY_PATH, LDG_SYS_NOTIFY_SERVICE, "Notify", 0x0, &reply, "susssasa{sv}i", LDG_SYS_NOTIFY_APP, (uint32_t)id, g_sys_notify.icon, title, body ? body : "", 0, LDG_SYS_NOTIFY_HINT_CUNT, "urgency", "y", (uint32_t)level, LDG_SYS_NOTIFY_EXPIRE_DEFAULT);
    if (LDG_UNLIKELY(status < 0)) { return LDG_ERR_IO_WR; }

    sender = sd_bus_message_get_sender(reply);
    if (LDG_UNLIKELY(!sender || sd_bus_message_read(reply, "u", &native) <= 0 || !native)) { res = LDG_ERR_IO_RD; }
    else if (id && native != (uint32_t)id)
    {
        status = sd_bus_call_method(g_sys_notify.bus, sender, LDG_SYS_NOTIFY_PATH, LDG_SYS_NOTIFY_SERVICE, "CloseNotification", 0x0, 0x0, "u", native);
        res = status < 0 ? LDG_ERR_IO_WR : LDG_ERR_NOT_FOUND;
    }
    else if (strcmp(sender, g_sys_notify.owner) != 0)
    {
        res = ldg_str_rbrcpy(g_sys_notify.owner, sender, sizeof(g_sys_notify.owner));
        if (res == LDG_ERR_AOK) { g_sys_notify.epoch++; }
    }

    if (res == LDG_ERR_AOK) { *out = ((uint64_t)g_sys_notify.epoch << LDG_SYS_NOTIFY_EPOCH_SHIFT) | native; }

    reply = sd_bus_message_unref(reply);
    return res;
}

static uint32_t sys_notify_send(uint64_t id, const char *title, const char *body, ldg_sys_notify_level_t level, uint64_t *out)
{
    uint32_t ret = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!title)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(!title[0] || (uint32_t)level > LDG_SYS_NOTIFY_LEVEL_CRIT)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = sys_notify_mut_ready();
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    res = sys_notify_publish(id, title, body, level, out);
    ret = ldg_mut_unlock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return res;
}

uint32_t ldg_sys_notify(const char *title, const char *body, ldg_sys_notify_level_t level, uint64_t *out_id)
{
    if (LDG_UNLIKELY(!out_id)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_id = 0;
    return sys_notify_send(0, title, body, level, out_id);
}

uint32_t ldg_sys_notify_replace(uint64_t id, const char *title, const char *body, ldg_sys_notify_level_t level)
{
    uint64_t out = 0;

    if (LDG_UNLIKELY(!(uint32_t)id)) { return LDG_ERR_FUNC_ARG_INVALID; }

    return sys_notify_send(id, title, body, level, &out);
}

uint32_t ldg_sys_notify_close(uint64_t id)
{
    uint32_t ret = 0;
    uint32_t res = LDG_ERR_NOT_FOUND;

    if (LDG_UNLIKELY(!(uint32_t)id)) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = sys_notify_mut_ready();
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = ldg_mut_lock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (g_sys_notify.bus && g_sys_notify.pid == (uint32_t)getpid() && g_sys_notify.owner[0] && (id >> LDG_SYS_NOTIFY_EPOCH_SHIFT) == g_sys_notify.epoch) { res = sd_bus_call_method(g_sys_notify.bus, g_sys_notify.owner, LDG_SYS_NOTIFY_PATH, LDG_SYS_NOTIFY_SERVICE, "CloseNotification", 0x0, 0x0, "u", (uint32_t)id) < 0 ? LDG_ERR_IO_WR : LDG_ERR_AOK; }

    ret = ldg_mut_unlock(&g_sys_notify.mut);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    return res;
}

uint8_t ldg_sys_focus_is(void)
{
    return LDG_ERR_UNSUPPORTED;
}
