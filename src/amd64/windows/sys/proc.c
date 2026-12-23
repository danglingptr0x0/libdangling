#include <stddef.h>
#include <string.h>
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>

#define LDG_SYS_PROC_SNAP_NO_PID 0
#define LDG_SYS_PROC_CASE_SHIFT 32
#define LDG_SYS_PROC_UPPER_LOW 'A'
#define LDG_SYS_PROC_UPPER_HIGH 'Z'

#define LDG_SYS_PROC_CMD_MAX 8192
#define LDG_SYS_PROC_PATH_MAX 1024
#define LDG_SYS_PROC_MB_NO_FLAG 0
#define LDG_SYS_PROC_MB_NULL_TERM (-1)
#define LDG_SYS_PROC_PIPE_NO_SIZE 0
#define LDG_SYS_PROC_QUOTE_CHAR '"'
#define LDG_SYS_PROC_ESCAPE_CHAR '\\'
#define LDG_SYS_PROC_SPACE_CHAR ' '
#define LDG_SYS_PROC_TAB_CHAR '\t'
#define LDG_SYS_PROC_KILL_CODE 137
#define LDG_SYS_PROC_STEP 1
#define LDG_SYS_PROC_CREATE_NO_FLAG 0
#define LDG_SYS_PROC_BATCH_EXT_LEN 4
#define LDG_SYS_PROC_BATCH_EXT_BAT ".bat"
#define LDG_SYS_PROC_BATCH_EXT_CMD ".cmd"
#define LDG_SYS_PROC_BATCH_META "\"%&|<>^!\r\n"
#define LDG_SYS_PROC_DOT_CHAR '.'
#define LDG_SYS_PROC_EXEC_EXT ".exe"
#define LDG_SYS_PROC_IMG_NAME_WIN32 0
#define LDG_SYS_PROC_NT_LIB L"ntdll.dll"
#define LDG_SYS_PROC_QUERY_SYM "NtQueryInformationProcess"
#define LDG_SYS_PROC_WOW_PEB_PARAM 0x10
#define LDG_SYS_PROC_WOW_PARAM_CWD 0x24
#define LDG_SYS_PROC_AMD64_PARAM_CWD 0x38
#define LDG_SYS_PROC_CWD_CHUNK 128
#define LDG_SYS_PROC_CWD_TAIL_CUNT 2

#include <dangling/sys/proc.h>
#include <dangling/mem/cpy.h>
#include <dangling/mem/secure.h>
#include <dangling/mem/vmem.h>
#include <dangling/core/err.h>
#include <dangling/core/macros.h>
#include <dangling/str/str.h>

static uint8_t proc_quote_needed_is(const char *arg)
{
    uint64_t idx = 0;

    if (arg[0] == LDG_STR_TERM) { return LDG_TRUTH_TRUE; }

    for (idx = 0; arg[idx] != LDG_STR_TERM; idx++)
    {
        if (arg[idx] == LDG_SYS_PROC_SPACE_CHAR) { return LDG_TRUTH_TRUE; }

        if (arg[idx] == LDG_SYS_PROC_TAB_CHAR) { return LDG_TRUTH_TRUE; }

        if (arg[idx] == LDG_SYS_PROC_QUOTE_CHAR) { return LDG_TRUTH_TRUE; }
    }

    return LDG_TRUTH_FALSE;
}

static uint32_t proc_argument_append(char *cmd, uint64_t cap, uint64_t *pos, const char *arg)
{
    uint64_t idx = 0;
    uint64_t slash = 0;
    uint64_t run = 0;

    if (proc_quote_needed_is(arg) == LDG_TRUTH_FALSE)
    {
        for (idx = 0; arg[idx] != LDG_STR_TERM; idx++)
        {
            if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

            cmd[*pos] = arg[idx];
            *pos += LDG_SYS_PROC_STEP;
        }

        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

    cmd[*pos] = LDG_SYS_PROC_QUOTE_CHAR;
    *pos += LDG_SYS_PROC_STEP;

    for (idx = 0; arg[idx] != LDG_STR_TERM; idx++)
    {
        if (arg[idx] == LDG_SYS_PROC_ESCAPE_CHAR)
        {
            run = 0;
            while (arg[idx] == LDG_SYS_PROC_ESCAPE_CHAR)
            {
                run += LDG_SYS_PROC_STEP;
                idx += LDG_SYS_PROC_STEP;
            }

            if (arg[idx] == LDG_STR_TERM) { run *= 2; }
            else if (arg[idx] == LDG_SYS_PROC_QUOTE_CHAR) { run = (run * 2) + LDG_SYS_PROC_STEP; }

            for (slash = 0; slash < run; slash++)
            {
                if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

                cmd[*pos] = LDG_SYS_PROC_ESCAPE_CHAR;
                *pos += LDG_SYS_PROC_STEP;
            }

            if (arg[idx] == LDG_STR_TERM) { break; }

            if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

            cmd[*pos] = arg[idx];
            *pos += LDG_SYS_PROC_STEP;
            continue;
        }

        if (arg[idx] == LDG_SYS_PROC_QUOTE_CHAR)
        {
            if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

            cmd[*pos] = LDG_SYS_PROC_ESCAPE_CHAR;
            *pos += LDG_SYS_PROC_STEP;
        }

        if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

        cmd[*pos] = arg[idx];
        *pos += LDG_SYS_PROC_STEP;
    }

    if (LDG_UNLIKELY(*pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

    cmd[*pos] = LDG_SYS_PROC_QUOTE_CHAR;
    *pos += LDG_SYS_PROC_STEP;

    return LDG_ERR_AOK;
}

static uint8_t proc_ext_match_is(const char *ext, const char *want)
{
    uint64_t idx = 0;
    char ch = 0;

    for (idx = 0; idx < LDG_SYS_PROC_BATCH_EXT_LEN; idx++)
    {
        ch = ext[idx];

        if (ch >= LDG_SYS_PROC_UPPER_LOW && ch <= LDG_SYS_PROC_UPPER_HIGH) { ch = (char)(ch + LDG_SYS_PROC_CASE_SHIFT); }

        if (ch != want[idx]) { return LDG_TRUTH_FALSE; }
    }

    return LDG_TRUTH_TRUE;
}

static uint8_t proc_batch_is(const char *path)
{
    uint64_t len = 0;

    len = (uint64_t)strlen(path);

    while (len > 0 && (path[len - LDG_SYS_PROC_STEP] == LDG_SYS_PROC_DOT_CHAR || path[len - LDG_SYS_PROC_STEP] == LDG_SYS_PROC_SPACE_CHAR)) { len -= LDG_SYS_PROC_STEP; }

    if (len < LDG_SYS_PROC_BATCH_EXT_LEN) { return LDG_TRUTH_FALSE; }

    if (proc_ext_match_is(path + len - LDG_SYS_PROC_BATCH_EXT_LEN, LDG_SYS_PROC_BATCH_EXT_BAT) == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }

    return proc_ext_match_is(path + len - LDG_SYS_PROC_BATCH_EXT_LEN, LDG_SYS_PROC_BATCH_EXT_CMD);
}

static uint8_t proc_batch_argv_safe_is(const char *const *argv)
{
    uint64_t idx = 0;

    for (idx = 0; idx < LDG_SYS_PROC_ARGUMENT_MAX && argv[idx] != 0x0; idx++) { if (strpbrk(argv[idx], LDG_SYS_PROC_BATCH_META) != 0x0) { return LDG_TRUTH_FALSE; } }

    return LDG_TRUTH_TRUE;
}

static uint32_t proc_cmd_build(const char *const *argv, char *cmd, uint64_t cap)
{
    uint64_t pos = 0;
    uint64_t idx = 0;
    uint32_t ret = 0;

    cmd[0] = LDG_STR_TERM;

    for (idx = 0; argv[idx] != 0x0; idx++)
    {
        if (LDG_UNLIKELY(idx >= LDG_SYS_PROC_ARGUMENT_MAX)) { return LDG_ERR_OVERFLOW; }

        if (idx > 0)
        {
            if (LDG_UNLIKELY(pos + LDG_STR_TERM_SIZE >= cap)) { return LDG_ERR_OVERFLOW; }

            cmd[pos] = LDG_SYS_PROC_SPACE_CHAR;
            pos += LDG_SYS_PROC_STEP;
        }

        ret = proc_argument_append(cmd, cap, &pos, argv[idx]);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    cmd[pos] = LDG_STR_TERM;

    return LDG_ERR_AOK;
}

static uint32_t proc_handle_close(uint64_t *slot)
{
    if (*slot == LDG_SYS_PROC_HANDLE_NONE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(!CloseHandle((HANDLE)(uintptr_t)*slot)))
    {
        *slot = LDG_SYS_PROC_HANDLE_NONE;
        return LDG_ERR_IO_CLOSE;
    }

    *slot = LDG_SYS_PROC_HANDLE_NONE;

    return LDG_ERR_AOK;
}

static uint32_t proc_pipe_rd(HANDLE pipe, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got)
{
    DWORD avail = 0;
    DWORD got = 0;

    *out_got = 0;

    if (!PeekNamedPipe(pipe, 0x0, LDG_SYS_PROC_PIPE_NO_SIZE, 0x0, &avail, 0x0))
    {
        if (GetLastError() == ERROR_BROKEN_PIPE) { return LDG_ERR_EOF; }

        return LDG_ERR_IO_RD;
    }

    if (avail == 0) { return LDG_ERR_WOULD_BLOCK; }

    if ((uint64_t)avail > cap) { avail = (DWORD)cap; }

    if (!ReadFile(pipe, buff, avail, &got, 0x0))
    {
        if (GetLastError() == ERROR_BROKEN_PIPE) { return LDG_ERR_EOF; }

        return LDG_ERR_IO_RD;
    }

    if (got == 0) { return LDG_ERR_EOF; }

    *out_got = (uint64_t)got;

    return LDG_ERR_AOK;
}

static uint32_t proc_state_refresh(ldg_sys_proc_t *proc)
{
    DWORD code = 0;

    if (proc->alive != LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(!GetExitCodeProcess((HANDLE)(uintptr_t)proc->handle, &code))) { return LDG_ERR_NOT_FOUND; }

    if (code == STILL_ACTIVE) { return LDG_ERR_AOK; }

    proc->alive = LDG_TRUTH_FALSE;
    proc->exit_code = (uint32_t)code;

    return LDG_ERR_AOK;
}

static uint32_t proc_wide_convert(const char *src, WCHAR *out, int32_t cap)
{
    if (LDG_UNLIKELY(MultiByteToWideChar(CP_UTF8, LDG_SYS_PROC_MB_NO_FLAG, src, LDG_SYS_PROC_MB_NULL_TERM, out, cap) <= 0)) { return LDG_ERR_MEM_STR_TRUNC; }

    return LDG_ERR_AOK;
}

static uint32_t proc_inherit_spawn(WCHAR *path, WCHAR *cmd, WCHAR *cwd, ldg_sys_proc_t *out)
{
    STARTUPINFOW start = LDG_STRUCT_ZERO_INIT;
    PROCESS_INFORMATION info = LDG_STRUCT_ZERO_INIT;

    start.cb = sizeof(STARTUPINFOW);

    if (LDG_UNLIKELY(!CreateProcessW(path, cmd, 0x0, 0x0, FALSE, LDG_SYS_PROC_CREATE_NO_FLAG, 0x0, cwd, &start, &info))) { return LDG_ERR_IO_NOT_FOUND; }

    CloseHandle(info.hThread);

    out->handle = (uint64_t)(uintptr_t)info.hProcess;
    out->pid = (uint32_t)info.dwProcessId;
    out->alive = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_spawn(const char *path, const char *const *argv, const char *cwd, uint32_t flags, ldg_sys_proc_t *out)
{
    SECURITY_ATTRIBUTES sec = LDG_STRUCT_ZERO_INIT;
    STARTUPINFOW start = LDG_STRUCT_ZERO_INIT;
    PROCESS_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    char cmd[LDG_SYS_PROC_CMD_MAX] = LDG_ARR_ZERO_INIT;
    WCHAR wide_cmd[LDG_SYS_PROC_CMD_MAX] = LDG_ARR_ZERO_INIT;
    WCHAR wide_path[LDG_SYS_PROC_PATH_MAX] = LDG_ARR_ZERO_INIT;
    WCHAR wide_cwd[LDG_SYS_PROC_PATH_MAX] = LDG_ARR_ZERO_INIT;
    HANDLE in_rd = INVALID_HANDLE_VALUE;
    HANDLE in_wr = INVALID_HANDLE_VALUE;
    HANDLE out_rd = INVALID_HANDLE_VALUE;
    HANDLE out_wr = INVALID_HANDLE_VALUE;
    HANDLE err_rd = INVALID_HANDLE_VALUE;
    HANDLE err_wr = INVALID_HANDLE_VALUE;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!path || !argv || !out)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = ldg_mem_secure_zero(out, sizeof(ldg_sys_proc_t));
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    out->handle = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_in = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_out = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_err = LDG_SYS_PROC_HANDLE_NONE;
    out->exit_code = UINT32_MAX;

    if (LDG_UNLIKELY((flags & ~LDG_SYS_PROC_SPAWN_STDIO_INHERIT) != 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (proc_batch_is(path) == LDG_TRUTH_TRUE && proc_batch_argv_safe_is(argv) != LDG_TRUTH_TRUE) { return LDG_ERR_FUNC_ARG_INVALID; }

    ret = proc_cmd_build(argv, cmd, LDG_SYS_PROC_CMD_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = proc_wide_convert(path, wide_path, LDG_SYS_PROC_PATH_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    ret = proc_wide_convert(cmd, wide_cmd, LDG_SYS_PROC_CMD_MAX);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (cwd != 0x0)
    {
        ret = proc_wide_convert(cwd, wide_cwd, LDG_SYS_PROC_PATH_MAX);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    if ((flags & LDG_SYS_PROC_SPAWN_STDIO_INHERIT) != 0) { return proc_inherit_spawn(wide_path, wide_cmd, (cwd != 0x0) ? wide_cwd : 0x0, out); }

    sec.nLength = sizeof(SECURITY_ATTRIBUTES);
    sec.bInheritHandle = TRUE;
    sec.lpSecurityDescriptor = 0x0;

    if (LDG_UNLIKELY(!CreatePipe(&in_rd, &in_wr, &sec, LDG_SYS_PROC_PIPE_NO_SIZE))) { return LDG_ERR_IO_OPEN; }

    if (LDG_UNLIKELY(!CreatePipe(&out_rd, &out_wr, &sec, LDG_SYS_PROC_PIPE_NO_SIZE)))
    {
        CloseHandle(in_rd);
        CloseHandle(in_wr);
        return LDG_ERR_IO_OPEN;
    }

    if (LDG_UNLIKELY(!CreatePipe(&err_rd, &err_wr, &sec, LDG_SYS_PROC_PIPE_NO_SIZE)))
    {
        CloseHandle(in_rd);
        CloseHandle(in_wr);
        CloseHandle(out_rd);
        CloseHandle(out_wr);
        return LDG_ERR_IO_OPEN;
    }

    SetHandleInformation(in_wr, HANDLE_FLAG_INHERIT, LDG_SYS_PROC_PIPE_NO_SIZE);
    SetHandleInformation(out_rd, HANDLE_FLAG_INHERIT, LDG_SYS_PROC_PIPE_NO_SIZE);
    SetHandleInformation(err_rd, HANDLE_FLAG_INHERIT, LDG_SYS_PROC_PIPE_NO_SIZE);

    start.cb = sizeof(STARTUPINFOW);
    start.dwFlags = STARTF_USESTDHANDLES;
    start.hStdInput = in_rd;
    start.hStdOutput = out_wr;
    start.hStdError = err_wr;

    if (LDG_UNLIKELY(!CreateProcessW(wide_path, wide_cmd, 0x0, 0x0, TRUE, CREATE_NO_WINDOW, 0x0, (cwd != 0x0) ? wide_cwd : 0x0, &start, &info)))
    {
        CloseHandle(in_rd);
        CloseHandle(in_wr);
        CloseHandle(out_rd);
        CloseHandle(out_wr);
        CloseHandle(err_rd);
        CloseHandle(err_wr);
        return LDG_ERR_IO_NOT_FOUND;
    }

    CloseHandle(in_rd);
    CloseHandle(out_wr);
    CloseHandle(err_wr);
    CloseHandle(info.hThread);

    out->handle = (uint64_t)(uintptr_t)info.hProcess;
    out->pid = (uint32_t)info.dwProcessId;
    out->pipe_in = (uint64_t)(uintptr_t)in_wr;
    out->pipe_out = (uint64_t)(uintptr_t)out_rd;
    out->pipe_err = (uint64_t)(uintptr_t)err_rd;
    out->alive = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_stdin_wr(ldg_sys_proc_t *proc, const ldg_byte_t *buff, uint64_t len, uint64_t *out_sent)
{
    DWORD sent = 0;

    if (LDG_UNLIKELY(!proc || !buff || !out_sent)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_sent = 0;

    if (LDG_UNLIKELY(proc->pipe_in == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    if (len == 0) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(len > UINT32_MAX)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (!WriteFile((HANDLE)(uintptr_t)proc->pipe_in, buff, (DWORD)len, &sent, 0x0))
    {
        if (GetLastError() == ERROR_BROKEN_PIPE) { return LDG_ERR_CLOSED; }

        return LDG_ERR_IO_WR;
    }

    *out_sent = (uint64_t)sent;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_stdout_rd(ldg_sys_proc_t *proc, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got)
{
    if (LDG_UNLIKELY(!proc || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(proc->pipe_out == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    return proc_pipe_rd((HANDLE)(uintptr_t)proc->pipe_out, buff, cap, out_got);
}

uint32_t ldg_sys_proc_stderr_rd(ldg_sys_proc_t *proc, ldg_byte_t *buff, uint64_t cap, uint64_t *out_got)
{
    if (LDG_UNLIKELY(!proc || !buff || !out_got)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_got = 0;

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(proc->pipe_err == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_CLOSED; }

    return proc_pipe_rd((HANDLE)(uintptr_t)proc->pipe_err, buff, cap, out_got);
}

uint32_t ldg_sys_proc_exit_code_get(ldg_sys_proc_t *proc, uint32_t *out_code)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!proc || !out_code)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_code = UINT32_MAX;

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    ret = proc_state_refresh(proc);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (proc->alive == LDG_TRUTH_TRUE) { return LDG_ERR_AGAIN; }

    *out_code = proc->exit_code;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_wait(ldg_sys_proc_t *proc, uint64_t timeout, uint32_t *out_code)
{
    DWORD wait_ms = INFINITE;
    DWORD res = 0;
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!proc || !out_code)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_code = UINT32_MAX;

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (timeout != LDG_SYS_PROC_WAIT_INFINITE) { wait_ms = (timeout >= (uint64_t)INFINITE) ? (INFINITE - LDG_SYS_PROC_STEP) : (DWORD)timeout; }

    if (proc->alive == LDG_TRUTH_TRUE)
    {
        res = WaitForSingleObject((HANDLE)(uintptr_t)proc->handle, wait_ms);
        if (res == WAIT_TIMEOUT) { return LDG_ERR_TIMEOUT; }

        if (LDG_UNLIKELY(res != WAIT_OBJECT_0)) { return LDG_ERR_INVALID; }

        ret = proc_state_refresh(proc);
        if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }
    }

    *out_code = proc->exit_code;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_kill(ldg_sys_proc_t *proc)
{
    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (proc->alive != LDG_TRUTH_TRUE) { return LDG_ERR_AOK; }

    if (LDG_UNLIKELY(!TerminateProcess((HANDLE)(uintptr_t)proc->handle, LDG_SYS_PROC_KILL_CODE)))
    {
        if (GetLastError() == ERROR_ACCESS_DENIED) { return LDG_ERR_AOK; }

        return LDG_ERR_DENIED;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_close(ldg_sys_proc_t *proc)
{
    uint32_t ret = 0;
    uint32_t first = LDG_ERR_AOK;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    ret = proc_handle_close(&proc->pipe_in);
    if (ret != LDG_ERR_AOK) { first = ret; }

    ret = proc_handle_close(&proc->pipe_out);
    if (ret != LDG_ERR_AOK && first == LDG_ERR_AOK) { first = ret; }

    ret = proc_handle_close(&proc->pipe_err);
    if (ret != LDG_ERR_AOK && first == LDG_ERR_AOK) { first = ret; }

    ret = proc_handle_close(&proc->handle);
    if (ret != LDG_ERR_AOK && first == LDG_ERR_AOK) { first = ret; }

    proc->alive = LDG_TRUTH_FALSE;

    return first;
}

static char proc_lower_get(char raw)
{
    char res = raw;

    if (raw >= LDG_SYS_PROC_UPPER_LOW && raw <= LDG_SYS_PROC_UPPER_HIGH) { res = (char)(raw + LDG_SYS_PROC_CASE_SHIFT); }

    return res;
}

static uint8_t proc_name_match_is(const char *lhs, const char *rhs)
{
    uint64_t idx = 0;

    while (lhs[idx] != LDG_STR_TERM && rhs[idx] != LDG_STR_TERM)
    {
        if (proc_lower_get(lhs[idx]) != proc_lower_get(rhs[idx])) { return LDG_TRUTH_FALSE; }

        idx++;
    }

    return (lhs[idx] == LDG_STR_TERM && rhs[idx] == LDG_STR_TERM) ? LDG_TRUTH_TRUE : LDG_TRUTH_FALSE;
}

uint32_t ldg_sys_proc_path_find(const char *name, char *buff, uint64_t buff_size)
{
    DWORD cap = 0;
    DWORD len = 0;

    if (LDG_UNLIKELY(!name || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    buff[0] = LDG_STR_TERM;

    if (LDG_UNLIKELY(name[0] == LDG_STR_TERM)) { return LDG_ERR_FUNC_ARG_INVALID; }

    cap = (buff_size < (uint64_t)MAXDWORD) ? (DWORD)buff_size : MAXDWORD;

    len = SearchPathA(0x0, name, LDG_SYS_PROC_EXEC_EXT, cap, buff, 0x0);
    if (len == 0) { return LDG_ERR_NOT_FOUND; }

    if (LDG_UNLIKELY(len >= cap))
    {
        buff[0] = LDG_STR_TERM;
        return LDG_ERR_STR_TRUNC;
    }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_list(ldg_sys_proc_info_t *out, uint64_t cap, uint64_t *out_cunt)
{
    PROCESSENTRY32W entry = LDG_STRUCT_ZERO_INIT;
    HANDLE snap = INVALID_HANDLE_VALUE;
    uint64_t found = 0;

    if (LDG_UNLIKELY(!out || !out_cunt)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out_cunt = 0;

    if (LDG_UNLIKELY(cap == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, LDG_SYS_PROC_SNAP_NO_PID);
    if (LDG_UNLIKELY(snap == INVALID_HANDLE_VALUE)) { return LDG_ERR_DENIED; }

    entry.dwSize = sizeof(PROCESSENTRY32W);

    if (!Process32FirstW(snap, &entry))
    {
        if (LDG_UNLIKELY(!CloseHandle(snap))) { return LDG_ERR_IO_CLOSE; }

        return LDG_ERR_NOT_FOUND;
    }

    while (found < cap)
    {
        out[found].pid = LDG_SYS_PROC_PID_NONE;
        out[found].parent_pid = LDG_SYS_PROC_PID_NONE;
        out[found].name[0] = LDG_STR_TERM;

        if (WideCharToMultiByte(CP_UTF8, LDG_SYS_PROC_MB_NO_FLAG, entry.szExeFile, LDG_SYS_PROC_MB_NULL_TERM, out[found].name, LDG_SYS_PROC_NAME_MAX, 0x0, 0x0) > 0)
        {
            out[found].pid = (uint32_t)entry.th32ProcessID;
            out[found].parent_pid = (uint32_t)entry.th32ParentProcessID;
            found++;
        }

        if (!Process32NextW(snap, &entry)) { break; }
    }

    if (LDG_UNLIKELY(!CloseHandle(snap))) { return LDG_ERR_IO_CLOSE; }

    *out_cunt = found;

    return LDG_ERR_AOK;
}

uint8_t ldg_sys_proc_name_running_is(const char *name)
{
    PROCESSENTRY32W entry = LDG_STRUCT_ZERO_INIT;
    HANDLE snap = INVALID_HANDLE_VALUE;
    char txt[LDG_SYS_PROC_NAME_MAX] = LDG_ARR_ZERO_INIT;
    uint8_t res = LDG_TRUTH_FALSE;

    if (LDG_UNLIKELY(!name)) { return LDG_ERR_FUNC_ARG_NULL; }

    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, LDG_SYS_PROC_SNAP_NO_PID);
    if (LDG_UNLIKELY(snap == INVALID_HANDLE_VALUE)) { return LDG_ERR_DENIED; }

    entry.dwSize = sizeof(PROCESSENTRY32W);

    if (!Process32FirstW(snap, &entry))
    {
        if (LDG_UNLIKELY(!CloseHandle(snap))) { return LDG_ERR_IO_CLOSE; }

        return LDG_TRUTH_FALSE;
    }

    while (res != LDG_TRUTH_TRUE)
    {
        if (WideCharToMultiByte(CP_UTF8, LDG_SYS_PROC_MB_NO_FLAG, entry.szExeFile, LDG_SYS_PROC_MB_NULL_TERM, txt, LDG_SYS_PROC_NAME_MAX, 0x0, 0x0) > 0) { if (proc_name_match_is(txt, name) == LDG_TRUTH_TRUE) { res = LDG_TRUTH_TRUE; } }

        if (!Process32NextW(snap, &entry)) { break; }
    }

    if (LDG_UNLIKELY(!CloseHandle(snap))) { return LDG_ERR_IO_CLOSE; }

    return res;
}

uint8_t ldg_sys_proc_alive_is(ldg_sys_proc_t *proc)
{
    uint32_t ret = 0;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (proc->handle == LDG_SYS_PROC_HANDLE_NONE) { return LDG_TRUTH_FALSE; }

    if (proc->alive != LDG_TRUTH_TRUE) { return LDG_TRUTH_FALSE; }

    ret = proc_state_refresh(proc);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return LDG_ERR_NOT_FOUND; }

    if (proc->alive == LDG_TRUTH_TRUE) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

static uint32_t proc_class_get(ldg_sys_proc_priority_t lvl, DWORD *out)
{
    if (lvl == LDG_SYS_PROC_PRIORITY_IDLE)
    {
        *out = IDLE_PRIORITY_CLASS;
        return LDG_ERR_AOK;
    }

    if (lvl == LDG_SYS_PROC_PRIORITY_LOW)
    {
        *out = BELOW_NORMAL_PRIORITY_CLASS;
        return LDG_ERR_AOK;
    }

    if (lvl == LDG_SYS_PROC_PRIORITY_NORMAL)
    {
        *out = NORMAL_PRIORITY_CLASS;
        return LDG_ERR_AOK;
    }

    if (lvl == LDG_SYS_PROC_PRIORITY_HIGH)
    {
        *out = HIGH_PRIORITY_CLASS;
        return LDG_ERR_AOK;
    }

    if (lvl == LDG_SYS_PROC_PRIORITY_REALTIME)
    {
        *out = REALTIME_PRIORITY_CLASS;
        return LDG_ERR_AOK;
    }

    return LDG_ERR_FUNC_ARG_INVALID;
}

static ldg_sys_proc_priority_t proc_priority_classify(DWORD cls)
{
    if (cls == IDLE_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_IDLE; }

    if (cls == BELOW_NORMAL_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_LOW; }

    if (cls == NORMAL_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_NORMAL; }

    if (cls == ABOVE_NORMAL_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_HIGH; }

    if (cls == HIGH_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_HIGH; }

    if (cls == REALTIME_PRIORITY_CLASS) { return LDG_SYS_PROC_PRIORITY_REALTIME; }

    return LDG_SYS_PROC_PRIORITY_NONE;
}

uint32_t ldg_sys_proc_self_priority_set(ldg_sys_proc_priority_t lvl)
{
    DWORD cls = 0;
    uint32_t ret = 0;

    ret = proc_class_get(lvl, &cls);
    if (LDG_UNLIKELY(ret != LDG_ERR_AOK)) { return ret; }

    if (SetPriorityClass(GetCurrentProcess(), cls) == FALSE) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_self_priority_get(ldg_sys_proc_priority_t *out)
{
    DWORD cls = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = LDG_SYS_PROC_PRIORITY_NONE;

    cls = GetPriorityClass(GetCurrentProcess());
    if (LDG_UNLIKELY(cls == 0)) { return LDG_ERR_DENIED; }

    *out = proc_priority_classify(cls);

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_self_affinity_set(uint64_t mask)
{
    if (LDG_UNLIKELY(mask == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (SetProcessAffinityMask(GetCurrentProcess(), (DWORD_PTR)mask) == FALSE) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_self_affinity_get(uint64_t *out)
{
    DWORD_PTR proc_mask = 0;
    DWORD_PTR sys_mask = 0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    *out = 0;

    if (GetProcessAffinityMask(GetCurrentProcess(), &proc_mask, &sys_mask) == FALSE) { return LDG_ERR_DENIED; }

    *out = (uint64_t)proc_mask;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_open(uint32_t pid, ldg_sys_proc_t *out)
{
    HANDLE handle = 0x0;

    if (LDG_UNLIKELY(!out)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(ldg_mem_secure_zero(out, sizeof(ldg_sys_proc_t)) != LDG_ERR_AOK)) { return LDG_ERR_MEM_BAD; }

    out->handle = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_in = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_out = LDG_SYS_PROC_HANDLE_NONE;
    out->pipe_err = LDG_SYS_PROC_HANDLE_NONE;

    if (LDG_UNLIKELY(pid == 0 || pid == LDG_SYS_PROC_PID_NONE)) { return LDG_ERR_FUNC_ARG_INVALID; }

    handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE, FALSE, (DWORD)pid);
    if (!handle) { return (GetLastError() == ERROR_INVALID_PARAMETER) ? LDG_ERR_NOT_FOUND : LDG_ERR_DENIED; }

    out->handle = (uint64_t)(uintptr_t)handle;
    out->pid = pid;
    out->alive = LDG_TRUTH_TRUE;
    out->attached = LDG_TRUTH_TRUE;

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_img_path_get(const ldg_sys_proc_t *proc, char *buff, uint64_t buff_size)
{
    DWORD len = 0;

    if (LDG_UNLIKELY(!proc || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0 || buff_size > (uint64_t)MAXDWORD)) { return LDG_ERR_FUNC_ARG_INVALID; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    len = (DWORD)buff_size;

    if (!QueryFullProcessImageNameA((HANDLE)(uintptr_t)proc->handle, LDG_SYS_PROC_IMG_NAME_WIN32, buff, &len)) { return (GetLastError() == ERROR_INSUFFICIENT_BUFFER) ? LDG_ERR_STR_TRUNC : LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

typedef NTSTATUS (NTAPI *proc_query_cb_t)(HANDLE, PROCESSINFOCLASS, PVOID, ULONG, PULONG);

typedef struct proc_cwd_wow
{
    uint16_t len;
    uint16_t cap;
    uint32_t addr;
} proc_cwd_wow_t;

static uint32_t proc_cwd_desc_get(const ldg_sys_proc_t *proc, UNICODE_STRING *out)
{
    PROCESS_BASIC_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    proc_cwd_wow_t cwd = LDG_STRUCT_ZERO_INIT;
    proc_query_cb_t query = 0x0;
    HMODULE lib = GetModuleHandleW(LDG_SYS_PROC_NT_LIB);
    FARPROC sym = 0x0;
    HANDLE handle = (HANDLE)(uintptr_t)proc->handle;
    uintptr_t wow = 0;
    uint64_t param = 0;
    uint64_t got = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!lib)) { return LDG_ERR_UNSUPPORTED; }

    sym = GetProcAddress(lib, LDG_SYS_PROC_QUERY_SYM);
    if (LDG_UNLIKELY(!sym)) { return LDG_ERR_UNSUPPORTED; }

    res = ldg_mem_cpy(&query, &sym, sizeof(query));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(query(handle, ProcessWow64Information, &wow, sizeof(wow), 0x0) < 0)) { return LDG_ERR_DENIED; }

    if (wow)
    {
        res = ldg_mem_vmem_rd(proc, wow + LDG_SYS_PROC_WOW_PEB_PARAM, &param, sizeof(uint32_t), &got);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(got != sizeof(uint32_t) || !param)) { return LDG_ERR_IO_RD; }

        res = ldg_mem_vmem_rd(proc, param + LDG_SYS_PROC_WOW_PARAM_CWD, &cwd, sizeof(cwd), &got);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(got != sizeof(cwd))) { return LDG_ERR_IO_RD; }

        out->Length = cwd.len;
        out->MaximumLength = cwd.cap;
        out->Buffer = (WCHAR *)(uintptr_t)cwd.addr;
        return LDG_ERR_AOK;
    }

    if (LDG_UNLIKELY(query(handle, ProcessBasicInformation, &info, sizeof(info), 0x0) < 0)) { return LDG_ERR_DENIED; }

    res = ldg_mem_vmem_rd(proc, (uintptr_t)info.PebBaseAddress + offsetof(PEB, ProcessParameters), &param, sizeof(param), &got);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(got != sizeof(param) || !param)) { return LDG_ERR_IO_RD; }

    res = ldg_mem_vmem_rd(proc, param + LDG_SYS_PROC_AMD64_PARAM_CWD, out, sizeof(*out), &got);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    return got == sizeof(*out) ? LDG_ERR_AOK : LDG_ERR_IO_RD;
}

static uint32_t proc_cwd_utf8_get(const ldg_sys_proc_t *proc, const UNICODE_STRING *cwd, char *buff, uint64_t cap)
{
    WCHAR wide[LDG_SYS_PROC_CWD_CHUNK] = LDG_ARR_ZERO_INIT;
    WCHAR tail[LDG_SYS_PROC_CWD_TAIL_CUNT] = LDG_ARR_ZERO_INIT;
    uint64_t off = 0;
    uint64_t len = 0;
    uint64_t got = 0;
    uint32_t bytes = cwd->Length;
    uint32_t want = 0;
    uint32_t res = 0;
    int32_t written = 0;

    if (LDG_UNLIKELY(!cwd->Buffer || !cwd->Length || cwd->Length > cwd->MaximumLength || cwd->Length % sizeof(WCHAR))) { return LDG_ERR_IO_RD; }

    if (bytes >= sizeof(tail))
    {
        res = ldg_mem_vmem_rd(proc, (uintptr_t)cwd->Buffer + bytes - sizeof(tail), tail, sizeof(tail), &got);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(got != sizeof(tail))) { return LDG_ERR_IO_RD; }

        if (tail[0] != L':' && tail[LDG_SYS_PROC_CWD_TAIL_CUNT - 1] == L'\\') { bytes -= sizeof(WCHAR); }
    }

    while (off < bytes)
    {
        want = (uint32_t)((bytes - off) / sizeof(WCHAR));
        if (want > LDG_SYS_PROC_CWD_CHUNK) { want = LDG_SYS_PROC_CWD_CHUNK; }

        res = ldg_mem_vmem_rd(proc, (uintptr_t)cwd->Buffer + off, wide, want * sizeof(WCHAR), &got);
        if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

        if (LDG_UNLIKELY(got != want * sizeof(WCHAR))) { return LDG_ERR_IO_RD; }

        if (off + got < bytes && IS_HIGH_SURROGATE(wide[want - LDG_STR_TERM_SIZE])) { want--; }

        if (LDG_UNLIKELY(cap - len <= LDG_STR_TERM_SIZE)) { return LDG_ERR_STR_TRUNC; }

        written = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, wide, (int32_t)want, buff + len, (int32_t)(cap - len - LDG_STR_TERM_SIZE), 0x0, 0x0);
        if (LDG_UNLIKELY(!written)) { return GetLastError() == ERROR_INSUFFICIENT_BUFFER ? LDG_ERR_STR_TRUNC : LDG_ERR_STR_INVALID; }

        off += want * sizeof(WCHAR);
        len += (uint32_t)written;
    }
    buff[len] = LDG_STR_TERM;
    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_cwd_get(const ldg_sys_proc_t *proc, char *buff, uint64_t buff_size)
{
    UNICODE_STRING cwd = LDG_STRUCT_ZERO_INIT;
    DWORD state = 0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!proc || !buff)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(buff_size == 0)) { return LDG_ERR_FUNC_ARG_INVALID; }

    buff[0] = LDG_STR_TERM;
    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE || !proc->handle)) { return LDG_ERR_NOT_INIT; }

    state = WaitForSingleObject((HANDLE)(uintptr_t)proc->handle, 0);
    if (state == WAIT_OBJECT_0) { return LDG_ERR_NOT_FOUND; }

    if (LDG_UNLIKELY(state != WAIT_TIMEOUT)) { return LDG_ERR_DENIED; }

    res = proc_cwd_desc_get(proc, &cwd);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = proc_cwd_utf8_get(proc, &cwd, buff, buff_size > INT32_MAX ? INT32_MAX : buff_size);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { buff[0] = LDG_STR_TERM; }

    return res;
}

#define LDG_SYS_PROC_WAIT_POLL 0
#define LDG_SYS_PROC_OBJ_QUERY_SYM "NtQueryObject"
#define LDG_SYS_PROC_SUSPEND_SYM "NtSuspendProcess"
#define LDG_SYS_PROC_RESUME_SYM "NtResumeProcess"

typedef NTSTATUS (NTAPI *proc_obj_query_cb_t)(HANDLE, OBJECT_INFORMATION_CLASS, PVOID, ULONG, PULONG);
typedef NTSTATUS (NTAPI *proc_suspend_cb_t)(HANDLE);

static uint32_t proc_lib_sym_get(const char *name, FARPROC *out)
{
    HMODULE lib = GetModuleHandleW(LDG_SYS_PROC_NT_LIB);

    *out = 0x0;
    if (LDG_UNLIKELY(!lib)) { return LDG_ERR_UNSUPPORTED; }

    *out = GetProcAddress(lib, name);
    if (LDG_UNLIKELY(!*out)) { return LDG_ERR_UNSUPPORTED; }

    return LDG_ERR_AOK;
}

static uint32_t proc_suspend_sym_invoke(const ldg_sys_proc_t *proc, const char *name)
{
    proc_suspend_cb_t suspend = 0x0;
    FARPROC sym = 0x0;
    HANDLE handle = (HANDLE)(uintptr_t)proc->handle;
    DWORD state = 0;
    uint32_t res = 0;

    state = WaitForSingleObject(handle, LDG_SYS_PROC_WAIT_POLL);
    if (state == WAIT_OBJECT_0) { return LDG_ERR_NOT_FOUND; }

    if (LDG_UNLIKELY(state != WAIT_TIMEOUT)) { return LDG_ERR_DENIED; }

    res = proc_lib_sym_get(name, &sym);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    res = ldg_mem_cpy(&suspend, &sym, sizeof(suspend));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (LDG_UNLIKELY(suspend(handle) < 0)) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_perm_req(ldg_sys_proc_t *proc, uint32_t perm)
{
    HANDLE handle = 0x0;
    uint64_t slot = 0;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(perm != LDG_SYS_PROC_PERM_SUSPEND)) { return LDG_ERR_FUNC_ARG_INVALID; }

    handle = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION | PROCESS_QUERY_INFORMATION | PROCESS_TERMINATE | SYNCHRONIZE | PROCESS_SUSPEND_RESUME, FALSE, (DWORD)proc->pid);
    if (!handle)
    {
        if (GetLastError() == ERROR_INVALID_PARAMETER) { return LDG_ERR_NOT_FOUND; }

        return LDG_ERR_DENIED;
    }

    slot = proc->handle;
    proc->handle = (uint64_t)(uintptr_t)handle;

    return proc_handle_close(&slot);
}

uint8_t ldg_sys_proc_perm_has(const ldg_sys_proc_t *proc, uint32_t perm)
{
    PUBLIC_OBJECT_BASIC_INFORMATION info = LDG_STRUCT_ZERO_INIT;
    proc_obj_query_cb_t query = 0x0;
    FARPROC sym = 0x0;
    uint32_t res = 0;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(perm != LDG_SYS_PROC_PERM_SUSPEND)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = proc_lib_sym_get(LDG_SYS_PROC_OBJ_QUERY_SYM, &sym);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return (uint8_t)res; }

    res = ldg_mem_cpy(&query, &sym, sizeof(query));
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return (uint8_t)res; }

    if (LDG_UNLIKELY(query((HANDLE)(uintptr_t)proc->handle, ObjectBasicInformation, &info, sizeof(info), 0x0) < 0)) { return LDG_ERR_DENIED; }

    if (info.GrantedAccess & PROCESS_SUSPEND_RESUME) { return LDG_TRUTH_TRUE; }

    return LDG_TRUTH_FALSE;
}

uint32_t ldg_sys_proc_suspend(ldg_sys_proc_t *proc)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(proc->suspended)) { return LDG_ERR_BUSY; }

    res = proc_suspend_sym_invoke(proc, LDG_SYS_PROC_SUSPEND_SYM);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    if (proc->pid != (uint32_t)GetCurrentProcessId()) { proc->suspended = LDG_TRUTH_TRUE; }

    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_resume(ldg_sys_proc_t *proc)
{
    uint32_t res = 0;

    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(!proc->suspended)) { return LDG_ERR_FUNC_ARG_INVALID; }

    res = proc_suspend_sym_invoke(proc, LDG_SYS_PROC_RESUME_SYM);
    if (LDG_UNLIKELY(res != LDG_ERR_AOK)) { return res; }

    proc->suspended = LDG_TRUTH_FALSE;
    return LDG_ERR_AOK;
}

uint32_t ldg_sys_proc_term(ldg_sys_proc_t *proc, uint32_t exit_code)
{
    if (LDG_UNLIKELY(!proc)) { return LDG_ERR_FUNC_ARG_NULL; }

    if (LDG_UNLIKELY(proc->handle == LDG_SYS_PROC_HANDLE_NONE)) { return LDG_ERR_NOT_INIT; }

    if (LDG_UNLIKELY(!TerminateProcess((HANDLE)(uintptr_t)proc->handle, (UINT)exit_code))) { return LDG_ERR_DENIED; }

    return LDG_ERR_AOK;
}
