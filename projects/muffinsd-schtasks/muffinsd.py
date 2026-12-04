# muffinsd.py - Windows 定时关机工具（基于任务计划程序）

import ctypes
import os
import re
import subprocess
import sys
import tempfile
from datetime import datetime, timedelta


# ===== 语言区 =====
def is_chinese_system():
    """系统界面语言是中文时返回 True。"""
    try:
        langid = ctypes.windll.kernel32.GetUserDefaultUILanguage()
    except (AttributeError, OSError):
        return False
    return (langid & 0x03FF) == 0x04  # LANG_CHINESE


CHINESE = is_chinese_system()


def tr(zh, en):
    """按系统语言选文案：中文系统用中文，其余统一英文。"""
    return zh if CHINESE else en


# ===== 常量区 =====
TASK_NAME = "muffinsd_shutdown"
MAX_MINUTES = 1440

OK = "ok"
NOTHING_TO_CANCEL = "nothing_to_cancel"
ERROR = "error"
ACTIVE = "active"
INACTIVE = "inactive"

# 任务 XML 模板。用 XML 而不是命令行参数，是因为 /sc once /sd 的日期格式跟系统语言绑定，
# 而 XML 里的 StartBoundary 是固定的 ISO 格式，换语言也不会变。
TASK_XML = """<?xml version="1.0" encoding="UTF-16"?>
<Task version="1.2" xmlns="http://schemas.microsoft.com/windows/2004/02/mit/task">
  <RegistrationInfo>
    <Description>muffinsd scheduled shutdown</Description>
  </RegistrationInfo>
  <Triggers>
    <TimeTrigger>
      <StartBoundary>__START__</StartBoundary>
      <Enabled>true</Enabled>
    </TimeTrigger>
  </Triggers>
  <Principals>
    <Principal id="Author">
      <LogonType>InteractiveToken</LogonType>
      <RunLevel>LeastPrivilege</RunLevel>
    </Principal>
  </Principals>
  <Settings>
    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>
    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>
    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>
    <AllowHardTerminate>true</AllowHardTerminate>
    <StartWhenAvailable>false</StartWhenAvailable>
    <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>
    <AllowStartOnDemand>true</AllowStartOnDemand>
    <Enabled>true</Enabled>
    <Hidden>false</Hidden>
    <RunOnlyIfIdle>false</RunOnlyIfIdle>
    <WakeToRun>false</WakeToRun>
    <ExecutionTimeLimit>PT5M</ExecutionTimeLimit>
    <Priority>7</Priority>
  </Settings>
  <Actions Context="Author">
    <Exec>
      <Command>shutdown</Command>
      <Arguments>/s /f /t 0</Arguments>
    </Exec>
  </Actions>
</Task>
"""

HELP_ZH = (
    "用法:\n"
    "  muffinsd 30        30 分钟后关机\n"
    "  muffinsd 30s       30 秒后关机\n"
    "  muffinsd 1h30m     1 小时 30 分钟后关机\n"
    "  muffinsd 23:00     今天 23:00 关机（已过则明天）\n"
    "  muffinsd cancel    取消已计划的关机\n"
    "  muffinsd           查看当前状态\n"
    "  muffinsd -h        显示本帮助"
)

HELP_EN = (
    "Usage:\n"
    "  muffinsd 30        shut down after 30 minutes\n"
    "  muffinsd 30s       shut down after 30 seconds\n"
    "  muffinsd 1h30m     shut down after 1 hour 30 minutes\n"
    "  muffinsd 23:00     shut down at 23:00 (tomorrow if already passed)\n"
    "  muffinsd cancel    cancel the scheduled shutdown\n"
    "  muffinsd           show current status\n"
    "  muffinsd -h        show this help"
)


def help_text():
    """帮助文本按系统语言返回。"""
    return tr(HELP_ZH, HELP_EN)


# ===== 系统调用区 =====
def run_schtasks(args):
    """跑 schtasks 命令，返回 (returncode, output)。"""
    try:
        result = subprocess.run(
            ["schtasks"] + args,
            capture_output=True,
            text=True,
            errors="replace",
        )
    except FileNotFoundError:
        return -1, "command not found: schtasks"
    output = (result.stdout + result.stderr).strip()
    return result.returncode, output


def task_xml(target):
    """把目标时间填进 XML 模板。"""
    return TASK_XML.replace("__START__", target.strftime("%Y-%m-%dT%H:%M:%S"))


def create_task(target):
    """创建（覆盖）关机任务，返回 (ok, output)。"""
    path = os.path.join(tempfile.gettempdir(), f"muffinsd_{os.getpid()}.xml")
    try:
        with open(path, "w", encoding="utf-16") as f:
            f.write(task_xml(target))
        rc, output = run_schtasks(["/create", "/tn", TASK_NAME, "/xml", path, "/f"])
        return rc == 0, output
    except OSError as e:
        return False, str(e)
    finally:
        try:
            os.remove(path)
        except OSError:
            pass


def query_task():
    """查询任务，返回 (target, output, ok)。

    ok=False 表示查询本身失败；ok=True 且 target=None 表示没有计划。
    """
    rc, output = run_schtasks(["/query", "/tn", TASK_NAME, "/xml"])
    if rc == -1:
        return None, output, False
    if rc != 0:
        return None, "", True

    m = re.search(r"<StartBoundary>([^<]+)</StartBoundary>", output)
    if not m:
        return None, "cannot find StartBoundary in task xml", False

    value = m.group(1).strip()[:19]
    try:
        return datetime.strptime(value, "%Y-%m-%dT%H:%M:%S"), "", True
    except ValueError:
        return None, f"unexpected StartBoundary format: {m.group(1)}", False


def delete_task():
    """删除任务，返回 (ok, output)。"""
    rc, output = run_schtasks(["/delete", "/tn", TASK_NAME, "/f"])
    return rc == 0, output


# ===== 时间解析区 =====
def parse_time_input(text):
    """把用户输入解析成目标 datetime，失败返回 None。"""
    text = text.strip().lower()
    now = datetime.now()

    # 时间点：HH:MM
    m = re.fullmatch(r"(\d{1,2}):(\d{2})", text)
    if m:
        hour = int(m.group(1))
        minute = int(m.group(2))
        if not (0 <= hour < 24 and 0 <= minute < 60):
            print(tr("[WARN] 时间无效：小时 0-23，分钟 0-59。",
                     "[WARN] Invalid time. Hour 0-23, minute 0-59."))
            return None
        target = now.replace(hour=hour, minute=minute, second=0, microsecond=0)
        if target <= now:
            target += timedelta(days=1)  # 今天已过，顺延到明天
            hhmm = target.strftime("%H:%M")
            print(tr(f"[INFO] 该时间今天已过，改为明天 {hhmm} 关机。",
                     f"[INFO] Time has passed, scheduling for tomorrow at {hhmm}."))
        return target

    # 时长：h/m/s
    m = re.fullmatch(r"(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?", text)
    if m and any(m.groups()):
        hours = int(m.group(1) or 0)
        minutes = int(m.group(2) or 0)
        seconds = int(m.group(3) or 0)
        total_seconds = hours * 3600 + minutes * 60 + seconds
        if total_seconds <= 0 or total_seconds > MAX_MINUTES * 60:
            limit = MAX_MINUTES // 60
            print(tr(f"[WARN] 时长无效：需在 1 秒到 {limit} 小时之间。",
                     f"[WARN] Invalid duration. Must be between 1 second and {limit} hours."))
            print(tr("[INFO] 更长的时长请直接使用 Windows 任务计划程序。",
                     "[INFO] Please use Windows Task Scheduler directly for longer durations."))
            return None
        return now + timedelta(seconds=total_seconds)

    # 纯数字：分钟
    if text.isdigit():
        minutes = int(text)
        if not (1 <= minutes <= MAX_MINUTES):
            print(tr(f"[WARN] 时长无效：需在 1 到 {MAX_MINUTES} 分钟之间。",
                     f"[WARN] Invalid duration. Must be between 1 and {MAX_MINUTES} minutes."))
            print(tr("[INFO] 更长的时长请直接使用 Windows 任务计划程序。",
                     "[INFO] Please use Windows Task Scheduler directly for longer durations."))
            return None
        return now + timedelta(minutes=minutes)

    print(tr("[WARN] 格式错误：请用 HH:MM、时长（30m / 1h30m）或分钟数（30）。",
             "[WARN] Invalid format. Use HH:MM, duration (30m / 1h30m) or minutes (30)."))
    return None


# ===== 核心层 =====
def schedule(target):
    """创建或替换关机任务，返回 (status, message)。"""
    previous, _, _ = query_task()

    ok, output = create_task(target)
    if not ok:
        return ERROR, tr(f"创建任务失败：{output}",
                         f"Failed to create the task: {output}")

    when = target.strftime("%Y-%m-%d %H:%M")
    if previous is not None:
        old = previous.strftime("%Y-%m-%d %H:%M")
        return OK, tr(f"已安排在 {when} 关机（替换了原计划 {old}）。",
                      f"Shutdown scheduled at {when} (replaced the plan for {old}).")
    return OK, tr(f"已安排在 {when} 关机。",
                  f"Shutdown scheduled at {when}.")


def cancel():
    """删除关机任务，返回 (status, message)。"""
    target, output, ok = query_task()
    if not ok:
        return ERROR, tr(f"无法查询任务：{output}",
                         f"Cannot query the task: {output}")
    if target is None:
        return NOTHING_TO_CANCEL, tr("当前没有计划关机。",
                                     "No shutdown is scheduled.")

    deleted, output = delete_task()
    if deleted:
        return OK, tr("已取消计划关机。", "Scheduled shutdown canceled.")

    # 任务可能在这两步之间被人手动删掉了
    remaining, _, query_ok = query_task()
    if query_ok and remaining is None:
        return NOTHING_TO_CANCEL, tr("当前没有计划关机。",
                                     "No shutdown is scheduled.")
    return ERROR, tr(f"删除任务失败：{output}",
                     f"Failed to delete the task: {output}")


def get_status():
    """查询当前状态，返回 (status, message)。"""
    target, output, ok = query_task()
    if not ok:
        return ERROR, tr(f"无法查询任务：{output}",
                         f"Cannot query the task: {output}")
    if target is None:
        return INACTIVE, tr("当前没有计划关机。",
                            "No shutdown is scheduled.")

    remaining = (target - datetime.now()).total_seconds()
    when = target.strftime("%Y-%m-%d %H:%M")
    if remaining <= 0:
        return INACTIVE, tr(f"{when} 的计划已经过期。",
                            f"The plan for {when} has already passed.")

    minutes = int(remaining // 60)
    if minutes >= 60:
        hours, minutes = divmod(minutes, 60)
        return ACTIVE, tr(f"已安排在 {when} 关机（还有 {hours} 小时 {minutes} 分钟）。",
                          f"Shutdown scheduled at {when} (in {hours}h {minutes}m).")
    return ACTIVE, tr(f"已安排在 {when} 关机（还有 {minutes} 分钟）。",
                      f"Shutdown scheduled at {when} (in {minutes}m).")


# ===== 表现层 =====
def format_status(status, message):
    """把状态映射成 [INFO]/[WARN]/[ERROR] 前缀。"""
    if status == ERROR:
        label = "ERROR"
    elif status == NOTHING_TO_CANCEL:
        label = "WARN"
    else:
        label = "INFO"
    return f"[{label}] {message}"


def show_status_and_help():
    """无参数时的落点：显示状态 + 帮助，然后等回车。"""
    status, message = get_status()
    print(format_status(status, message))
    print()
    print(help_text())
    print()
    try:
        input(tr("按回车键退出...", "Press Enter to exit..."))
    except EOFError:
        pass


def run_cli(args):
    """命令行入口，返回退出码。"""
    if not args:
        show_status_and_help()
        return 0

    command = args[0].strip().lower()

    if command in ("-h", "--help"):
        print(help_text())
        return 0

    if command == "cancel":
        status, message = cancel()
        print(format_status(status, message))
        return 0 if status in (OK, NOTHING_TO_CANCEL) else 1

    target = parse_time_input(command)
    if target is None:
        return 1

    status, message = schedule(target)
    print(format_status(status, message))
    return 0 if status == OK else 1


def main():
    return run_cli(sys.argv[1:])


if __name__ == "__main__":
    sys.exit(main())
