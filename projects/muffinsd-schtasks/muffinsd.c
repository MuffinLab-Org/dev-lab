/* muffinsd.c - Windows scheduled shutdown via Task Scheduler (C version)
 *
 * Same behaviour as the Python prototype in ../muffinsd-schtasks/muffinsd.py:
 *   - schedule a shutdown at "30" / "30m" / "1h30m" / "23:00"
 *   - query the plan back from schtasks
 *   - cancel it
 *
 * UI language: Chinese when the Windows UI language is Chinese, English otherwise.
 *
 * Build: gcc -std=c99 -O2 -o muffinsd.exe muffinsd.c
 * Build a harmless test binary: gcc -DSELFTEST -o muffinsd_test.exe muffinsd.c
 * Force English for testing:    gcc -DFORCE_ENGLISH -o muffinsd_en.exe muffinsd.c
 */

#define _CRT_SECURE_NO_WARNINGS

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>

#define MAX_MINUTES 1440

/* status codes */
#define ST_OK        0
#define ST_NOTHING   1
#define ST_ERROR     2
#define ST_ACTIVE    3
#define ST_INACTIVE  4

#ifdef SELFTEST
#define TASK_NAME_W  L"muffinsd_selftest_task"
#define ACTION_EXE   "cmd"
#define ACTION_ARGS  "/c exit"
#else
#define TASK_NAME_W  L"muffinsd_shutdown"
#define ACTION_EXE   "shutdown"
#define ACTION_ARGS  "/s /f /t 0"
#endif

/* XML is written as UTF-16LE; the template is pure ASCII on purpose. */
static const char *TASK_XML =
    "<?xml version=\"1.0\" encoding=\"UTF-16\"?>\n"
    "<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">\n"
    "  <RegistrationInfo>\n"
    "    <Description>muffinsd scheduled shutdown</Description>\n"
    "  </RegistrationInfo>\n"
    "  <Triggers>\n"
    "    <TimeTrigger>\n"
    "      <StartBoundary>%04d-%02d-%02dT%02d:%02d:%02d</StartBoundary>\n"
    "      <Enabled>true</Enabled>\n"
    "    </TimeTrigger>\n"
    "  </Triggers>\n"
    "  <Principals>\n"
    "    <Principal id=\"Author\">\n"
    "      <LogonType>InteractiveToken</LogonType>\n"
    "      <RunLevel>LeastPrivilege</RunLevel>\n"
    "    </Principal>\n"
    "  </Principals>\n"
    "  <Settings>\n"
    "    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>\n"
    "    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>\n"
    "    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>\n"
    "    <AllowHardTerminate>true</AllowHardTerminate>\n"
    "    <StartWhenAvailable>false</StartWhenAvailable>\n"
    "    <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>\n"
    "    <AllowStartOnDemand>true</AllowStartOnDemand>\n"
    "    <Enabled>true</Enabled>\n"
    "    <Hidden>false</Hidden>\n"
    "    <RunOnlyIfIdle>false</RunOnlyIfIdle>\n"
    "    <WakeToRun>false</WakeToRun>\n"
    "    <ExecutionTimeLimit>PT5M</ExecutionTimeLimit>\n"
    "    <Priority>7</Priority>\n"
    "  </Settings>\n"
    "  <Actions Context=\"Author\">\n"
    "    <Exec>\n"
    "      <Command>%s</Command>\n"
    "      <Arguments>%s</Arguments>\n"
    "    </Exec>\n"
    "  </Actions>\n"
    "</Task>\n";

static const char *HELP_ZH =
    "用法:\n"
    "  muffinsd 30        30 分钟后关机\n"
    "  muffinsd 30s       30 秒后关机\n"
    "  muffinsd 1h30m     1 小时 30 分钟后关机\n"
    "  muffinsd 23:00     今天 23:00 关机（已过则明天）\n"
    "  muffinsd cancel    取消已计划的关机\n"
    "  muffinsd           查看当前状态\n"
    "  muffinsd -h        显示本帮助\n";

static const char *HELP_EN =
    "Usage:\n"
    "  muffinsd 30        shut down after 30 minutes\n"
    "  muffinsd 30s       shut down after 30 seconds\n"
    "  muffinsd 1h30m     shut down after 1 hour 30 minutes\n"
    "  muffinsd 23:00     shut down at 23:00 (tomorrow if already passed)\n"
    "  muffinsd cancel    cancel the scheduled shutdown\n"
    "  muffinsd           show current status\n"
    "  muffinsd -h        show this help\n";

/* ===== language layer ===== */

static int g_chinese = 0;

static int detect_chinese(void)
{
#ifdef FORCE_ENGLISH
    return 0;
#else
    LANGID id = GetUserDefaultUILanguage();
    return (id & 0x03FF) == 0x04; /* LANG_CHINESE */
#endif
}

static const char *tr(const char *zh, const char *en)
{
    return g_chinese ? zh : en;
}

/* ===== system call layer ===== */

static void make_temp_path(wchar_t *buf, size_t size, const wchar_t *name)
{
    wchar_t dir[MAX_PATH];
    DWORD len;

    len = GetTempPathW(MAX_PATH, dir);
    if (len == 0 || len >= MAX_PATH) {
        dir[0] = L'\0';
    }

    _snwprintf(buf, size - 1, L"%s%s", dir, name);
    buf[size - 1] = L'\0';
}

/* Run schtasks with the given arguments. Output goes to a temp file and is
 * copied into "out". Returns 1 when the process ran, 0 when it did not start. */
static int run_schtasks(const wchar_t *args, char *out, DWORD out_size,
                        DWORD *exit_code)
{
    wchar_t exe[2048];
    wchar_t cmd[2048];
    wchar_t out_path[MAX_PATH];
    wchar_t pid_part[64];
    HANDLE file;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD waited;
    DWORD size;
    DWORD read_bytes;
    HANDLE read_file;

    out[0] = 0;
    *exit_code = 1;

    _snwprintf(pid_part, 64, L"muffinsd_out_%lu.txt",
               (unsigned long)GetCurrentProcessId());
    make_temp_path(out_path, MAX_PATH, pid_part);

    file = CreateFileW(out_path, GENERIC_READ | GENERIC_WRITE,
                       FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                       CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return 0;
    }
    SetHandleInformation(file, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);

    _snwprintf(exe, 2048, L"schtasks.exe %s", args);
    exe[2047] = L'\0';
    memcpy(cmd, exe, sizeof(cmd));

    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = file;
    si.hStdError = file;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessW(NULL, cmd, NULL, NULL, TRUE, CREATE_NO_WINDOW,
                        NULL, NULL, &si, &pi)) {
        CloseHandle(file);
        DeleteFileW(out_path);
        return 0;
    }

    waited = WaitForSingleObject(pi.hProcess, 30000);
    if (waited == WAIT_TIMEOUT) {
        TerminateProcess(pi.hProcess, 1);
        WaitForSingleObject(pi.hProcess, 5000);
    }

    GetExitCodeProcess(pi.hProcess, exit_code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    CloseHandle(file);

    read_file = CreateFileW(out_path, GENERIC_READ, FILE_SHARE_READ, NULL,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (read_file != INVALID_HANDLE_VALUE) {
        size = GetFileSize(read_file, NULL);
        if (size >= out_size) {
            size = out_size - 1;
        }
        if (size > 0) {
            ReadFile(read_file, out, size, &read_bytes, NULL);
            out[size] = 0;
        }
        CloseHandle(read_file);
    }

    DeleteFileW(out_path);
    return 1;
}

static int write_utf16le(const wchar_t *path, const char *text)
{
    FILE *f;
    const unsigned char *p;

    f = _wfopen(path, L"wb");
    if (f == NULL) {
        return 0;
    }

    fputc(0xFF, f);
    fputc(0xFE, f);
    for (p = (const unsigned char *)text; *p != 0; p++) {
        fputc(*p, f);
        fputc(0, f);
    }

    fclose(f);
    return 1;
}

static int create_task(time_t target, char *output, DWORD out_size)
{
    char xml[4096];
    wchar_t xml_path[MAX_PATH];
    wchar_t args[1024];
    DWORD code;
    struct tm *lt;
    int written;

    lt = localtime(&target);
    if (lt == NULL) {
        return 0;
    }

    written = _snprintf(xml, sizeof(xml), TASK_XML,
                        lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday,
                        lt->tm_hour, lt->tm_min, lt->tm_sec,
                        ACTION_EXE, ACTION_ARGS);
    if (written < 0 || (size_t)written >= sizeof(xml)) {
        return 0;
    }

    make_temp_path(xml_path, MAX_PATH, L"muffinsd_task.xml");
    if (!write_utf16le(xml_path, xml)) {
        return 0;
    }

    _snwprintf(args, 1024, L"/create /tn " TASK_NAME_W L" /xml \"%s\" /f",
               xml_path);
    args[1023] = L'\0';

    if (!run_schtasks(args, output, out_size, &code)) {
        output[0] = 0;
    }
    DeleteFileW(xml_path);

    return code == 0;
}

/* Returns 1 when a task was found, 0 when there is none, -1 on error. */
static int query_task(time_t *target)
{
    char out[8192];
    char *start;
    char *end;
    DWORD code;
    int y, mo, d, h, mi, s;
    struct tm tm_value;

    if (!run_schtasks(L"/query /tn " TASK_NAME_W L" /xml", out, sizeof(out),
                      &code)) {
        return -1;
    }
    if (code != 0) {
        return 0;
    }

    start = strstr(out, "<StartBoundary>");
    if (start == NULL) {
        return -1;
    }
    start += strlen("<StartBoundary>");
    end = strstr(start, "</StartBoundary>");
    if (end == NULL) {
        return -1;
    }
    *end = 0;

    if (sscanf(start, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6) {
        return -1;
    }

    ZeroMemory(&tm_value, sizeof(tm_value));
    tm_value.tm_year = y - 1900;
    tm_value.tm_mon = mo - 1;
    tm_value.tm_mday = d;
    tm_value.tm_hour = h;
    tm_value.tm_min = mi;
    tm_value.tm_sec = s;
    tm_value.tm_isdst = -1;

    *target = mktime(&tm_value);
    return *target == (time_t)-1 ? -1 : 1;
}

static int delete_task(char *output, DWORD out_size)
{
    DWORD code;

    if (!run_schtasks(L"/delete /tn " TASK_NAME_W L" /f", output, out_size,
                      &code)) {
        output[0] = 0;
        return 0;
    }
    return code == 0;
}

/* ===== time parsing layer ===== */

/* Returns 1 when parsed, 0 when the text is not a duration at all,
 * -1 when it looks like a duration but is out of range. */
static int parse_duration(const char *text, time_t now, time_t *out)
{
    const char *p;
    long total;
    long value;
    int last_rank;
    int any;
    char *end;

    total = 0;
    last_rank = 4;
    any = 0;
    p = text;

    while (*p != 0) {
        int rank;

        if (!isdigit((unsigned char)*p)) {
            return 0;
        }

        value = strtol(p, &end, 10);
        if (end == p || value < 0 || value > (long)MAX_MINUTES * 60) {
            return -1;
        }

        switch (*end) {
        case 'h':
            rank = 3;
            break;
        case 'm':
            rank = 2;
            break;
        case 's':
            rank = 1;
            break;
        default:
            return 0;
        }

        /* same order rule as the Python regex: h, then m, then s */
        if (rank >= last_rank) {
            return 0;
        }
        last_rank = rank;
        any = 1;
        total += value * (rank == 3 ? 3600 : (rank == 2 ? 60 : 1));
        p = end + 1;
    }

    if (!any) {
        return 0;
    }
    if (total <= 0 || total > (long)MAX_MINUTES * 60) {
        return -1;
    }

    *out = now + (time_t)total;
    return 1;
}

static int all_digits(const char *text)
{
    const char *p;

    if (*text == 0) {
        return 0;
    }
    for (p = text; *p != 0; p++) {
        if (!isdigit((unsigned char)*p)) {
            return 0;
        }
    }
    return 1;
}

static int parse_time_input(const char *text, time_t *out)
{
    char buf[64];
    size_t i;
    size_t len;
    time_t now;
    struct tm now_tm;
    struct tm target_tm;
    int hour;
    int minute;
    int consumed;
    int minutes;
    int duration_rc;
    time_t target;

    /* trim and lowercase */
    while (*text != 0 && isspace((unsigned char)*text)) {
        text++;
    }
    len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1])) {
        len--;
    }
    if (len >= sizeof(buf)) {
        return 0;
    }
    for (i = 0; i < len; i++) {
        buf[i] = (char)tolower((unsigned char)text[i]);
    }
    buf[len] = 0;

    now = time(NULL);

    /* clock time: HH:MM */
    if (strchr(buf, ':') != NULL) {
        consumed = 0;
        if (sscanf(buf, "%d:%d%n", &hour, &minute, &consumed) != 2 ||
            consumed != (int)strlen(buf)) {
            return 0;
        }
        if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
            puts(tr("[WARN] 时间无效：小时 0-23，分钟 0-59。",
                    "[WARN] Invalid time. Hour 0-23, minute 0-59."));
            return 0;
        }

        now_tm = *localtime(&now);
        target_tm = now_tm;
        target_tm.tm_hour = hour;
        target_tm.tm_min = minute;
        target_tm.tm_sec = 0;
        target_tm.tm_isdst = -1;
        target = mktime(&target_tm);

        if (target <= now) {
            target_tm.tm_mday += 1;
            target_tm.tm_isdst = -1;
            target = mktime(&target_tm);
            printf(tr("[INFO] 该时间今天已过，改为明天 %02d:%02d 关机。\n",
                      "[INFO] Time has passed, scheduling for tomorrow at %02d:%02d.\n"),
                   hour, minute);
        }
        if (target == (time_t)-1) {
            return 0;
        }
        *out = target;
        return 1;
    }

    /* duration: 30m / 1h30m / 30s */
    if (strpbrk(buf, "hms") != NULL) {
        duration_rc = parse_duration(buf, now, out);
        if (duration_rc == 1) {
            return 1;
        }
        if (duration_rc == -1) {
            printf(tr("[WARN] 时长无效：需在 1 秒到 %d 小时之间。\n",
                      "[WARN] Invalid duration. Must be between 1 second and %d hours.\n"),
                   MAX_MINUTES / 60);
            puts(tr("[INFO] 更长的时长请直接使用 Windows 任务计划程序。",
                    "[INFO] Please use Windows Task Scheduler directly for longer durations."));
        } else {
            puts(tr("[WARN] 格式错误：请用 HH:MM、时长（30m / 1h30m）或分钟数（30）。",
                    "[WARN] Invalid format. Use HH:MM, duration (30m / 1h30m) or minutes (30)."));
        }
        return 0;
    }

    /* plain number: minutes */
    if (all_digits(buf)) {
        minutes = atoi(buf);
        if (minutes < 1 || minutes > MAX_MINUTES) {
            printf(tr("[WARN] 时长无效：需在 1 到 %d 分钟之间。\n",
                      "[WARN] Invalid duration. Must be between 1 and %d minutes.\n"),
                   MAX_MINUTES);
            puts(tr("[INFO] 更长的时长请直接使用 Windows 任务计划程序。",
                    "[INFO] Please use Windows Task Scheduler directly for longer durations."));
            return 0;
        }
        *out = now + (time_t)minutes * 60;
        return 1;
    }

    puts(tr("[WARN] 格式错误：请用 HH:MM、时长（30m / 1h30m）或分钟数（30）。",
            "[WARN] Invalid format. Use HH:MM, duration (30m / 1h30m) or minutes (30)."));
    return 0;
}

/* ===== core layer ===== */

static void format_time(time_t value, char *buf, size_t size)
{
    struct tm *lt;

    lt = localtime(&value);
    if (lt == NULL) {
        _snprintf(buf, size, "?");
        return;
    }
    strftime(buf, size, "%Y-%m-%d %H:%M", lt);
}

static int schedule(time_t target, char *msg, size_t size)
{
    char output[2048];
    char when[32];
    char old_text[32];
    time_t previous;
    int found;

    found = query_task(&previous);
    if (!create_task(target, output, sizeof(output))) {
        _snprintf(msg, size,
                  tr("创建任务失败：%s", "Failed to create the task: %s"),
                  output);
        return ST_ERROR;
    }

    format_time(target, when, sizeof(when));
    if (found == 1) {
        format_time(previous, old_text, sizeof(old_text));
        _snprintf(msg, size,
                  tr("已安排在 %s 关机（替换了原计划 %s）。",
                     "Shutdown scheduled at %s (replaced the plan for %s)."),
                  when, old_text);
    } else {
        _snprintf(msg, size,
                  tr("已安排在 %s 关机。", "Shutdown scheduled at %s."),
                  when);
    }
    return ST_OK;
}

static int cancel(char *msg, size_t size)
{
    char output[2048];
    time_t target;
    int found;

    found = query_task(&target);
    if (found < 0) {
        _snprintf(msg, size,
                  tr("无法查询任务：%s", "Cannot query the task: %s"), "");
        return ST_ERROR;
    }
    if (found == 0) {
        _snprintf(msg, size, "%s",
                  tr("当前没有计划关机。", "No shutdown is scheduled."));
        return ST_NOTHING;
    }

    if (delete_task(output, sizeof(output))) {
        _snprintf(msg, size, "%s",
                  tr("已取消计划关机。", "Scheduled shutdown canceled."));
        return ST_OK;
    }

    /* the task may have been removed by hand between the query and the delete */
    found = query_task(&target);
    if (found == 0) {
        _snprintf(msg, size, "%s",
                  tr("当前没有计划关机。", "No shutdown is scheduled."));
        return ST_NOTHING;
    }

    _snprintf(msg, size,
              tr("删除任务失败：%s", "Failed to delete the task: %s"),
              output);
    return ST_ERROR;
}

static int get_status(char *msg, size_t size)
{
    char when[32];
    time_t target;
    int found;
    long remaining;
    long minutes;
    long hours;

    found = query_task(&target);
    if (found < 0) {
        _snprintf(msg, size,
                  tr("无法查询任务：%s", "Cannot query the task: %s"), "");
        return ST_ERROR;
    }
    if (found == 0) {
        _snprintf(msg, size, "%s",
                  tr("当前没有计划关机。", "No shutdown is scheduled."));
        return ST_INACTIVE;
    }

    remaining = (long)difftime(target, time(NULL));
    format_time(target, when, sizeof(when));

    if (remaining <= 0) {
        _snprintf(msg, size,
                  tr("%s 的计划已经过期。",
                     "The plan for %s has already passed."),
                  when);
        return ST_INACTIVE;
    }

    minutes = remaining / 60;
    if (minutes >= 60) {
        hours = minutes / 60;
        minutes = minutes % 60;
        _snprintf(msg, size,
                  tr("已安排在 %s 关机（还有 %ld 小时 %ld 分钟）。",
                     "Shutdown scheduled at %s (in %ldh %ldm)."),
                  when, hours, minutes);
    } else {
        _snprintf(msg, size,
                  tr("已安排在 %s 关机（还有 %ld 分钟）。",
                     "Shutdown scheduled at %s (in %ldm)."),
                  when, minutes);
    }
    return ST_ACTIVE;
}

/* ===== presentation layer ===== */

static void print_status(int status, const char *msg)
{
    const char *label;

    if (status == ST_ERROR) {
        label = "ERROR";
    } else if (status == ST_NOTHING) {
        label = "WARN";
    } else {
        label = "INFO";
    }
    printf("[%s] %s\n", label, msg);
}

static void show_status_and_help(void)
{
    char msg[512];

    print_status(get_status(msg, sizeof(msg)), msg);
    printf("\n%s\n", tr(HELP_ZH, HELP_EN));
    fputs(tr("按回车键退出...", "Press Enter to exit..."), stdout);
    fflush(stdout);
    if (getchar() == EOF) {
        /* piped input, nothing to wait for */
    }
}

static int run_cli(int argc, char **argv)
{
    char msg[512];
    char text[64];
    time_t target;
    int i;

    if (argc < 2) {
        show_status_and_help();
        return 0;
    }

    for (i = 0; argv[1][i] != 0 && i < (int)sizeof(text) - 1; i++) {
        text[i] = (char)tolower((unsigned char)argv[1][i]);
    }
    text[i] = 0;

    if (strcmp(text, "-h") == 0 || strcmp(text, "--help") == 0) {
        fputs(tr(HELP_ZH, HELP_EN), stdout);
        return 0;
    }

    if (strcmp(text, "cancel") == 0) {
        print_status(cancel(msg, sizeof(msg)), msg);
        return 0;
    }

    if (!parse_time_input(text, &target)) {
        return 1;
    }

    print_status(schedule(target, msg, sizeof(msg)), msg);
    return 0;
}

int main(int argc, char **argv)
{
    int status;

    SetConsoleOutputCP(CP_UTF8);
    g_chinese = detect_chinese();

    status = run_cli(argc, argv);
    return status == 0 ? 0 : 1;
}
