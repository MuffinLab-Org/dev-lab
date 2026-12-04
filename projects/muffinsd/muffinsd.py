# muffinsd.py - Windows 定时关机 CLI 工具
import re
import sys
import subprocess
from datetime import datetime, timedelta

# ===== 常量区 =====
OK = "ok"
ALREADY_SCHEDULED = "already_scheduled"
NOTHING_TO_CANCEL = "nothing_to_cancel"
ERROR = "error"
ACTIVE = "active"
INACTIVE = "inactive"

MAX_MINUTES = 1440

HELP_TEXT = """用法:
  muffinsd 30        30 分钟后
  muffinsd 30s       30 秒后
  muffinsd 1h30m     1 小时 30 分钟后
  muffinsd 23:00     今天 23:00（已过则明天）
  muffinsd cancel    取消计划关机
  muffinsd           查看当前状态
  muffinsd -h        显示本帮助"""

# ===== 时间解析区 =====
def parse_time_input(text):
    """把用户输入解析成目标 datetime，失败返回 None。"""
    text = text.strip().lower() # 统一小写
    now = datetime.now() # 获取当前时间
    
    # 时间点：HH:MM
    m = re.fullmatch(r"(\d{1,2}):(\d{2})", text) # 匹配 HH:MM 格式(正则表达式)
    if m:
        hour = int(m.group(1))
        minute = int(m.group(2))
        if not (0 <= hour < 24 and 0 <= minute < 60):
            print("[WARN] Invalid time. Hour 0-23, minute 0-59.")
            return None
        target = now.replace(hour=hour, minute=minute, second=0, microsecond=0)
        if target <= now:
            target += timedelta(days=1)  # 如果时间已过，则设为明天
            print(f"[INFO] Time has passed, scheduling for tomorrow at {target.strftime('%H:%M')}.")
        return target
    
    # 时长：h/m/s
    m = re.fullmatch(r"(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?", text) # 匹配时长格式 (正则表达式)
    if m and any(m.groups()):
        hours = int(m.group(1) or 0)
        minutes = int(m.group(2) or 0)
        seconds = int(m.group(3) or 0)
        total_seconds = hours * 3600 + minutes * 60 + seconds 
        if total_seconds <= 0 or total_seconds > MAX_MINUTES * 60:
            print(f"[WARN] Invalid duration. Must be between 1 second and {MAX_MINUTES // 60} hours.")
            print(f"[INFO] Please use Windows Task Scheduler for longer durations.")
            return None
        target = now + timedelta(seconds=total_seconds)
        return target
    
    # 纯数字：分钟
    if text.isdigit():
        minutes = int(text)
        if not (1 <= minutes <= MAX_MINUTES):
            print(f"[WARN] Invalid duration. Must be between 1 and {MAX_MINUTES} minutes.")
            print(f"[INFO] Please use Windows Task Scheduler for longer durations.")
            return None
        target = now + timedelta(minutes=minutes)
        return target

    print("[WARN] Invalid time format. Please use HH:MM, duration, or only number for minutes (e.g., 30m, 1h30m, 10).")
    return None

# ===== 系统调用层 =====
def query_shutdown_time():
    """查询计划关机时间，返回 (datetime | None, output)。"""
    value = ""
    source = ""

    # 先试 wmic
    try:
        result = subprocess.run(
            ["wmic", "os", "get", "shutdowntime", "/value"],
            capture_output=True, text=True, errors="replace",
        )
        if result.returncode == 0:
            raw = (result.stdout + result.stderr).strip()
            for line in raw.splitlines():
                line = line.strip()
                if line.lower().startswith("shutdowntime="):
                    value = line.split("=", 1)[1].strip()
                    source = "wmic"
                    break
    except FileNotFoundError:
        pass

    # wmic 没拿到值，回退 powershell
    if source != "wmic":
        try:
            result = subprocess.run(
                ["powershell", "-Command",
                 "(Get-CimInstance Win32_OperatingSystem).ShutDownTime"],
                capture_output=True, text=True, errors="replace",
            )
            raw = (result.stdout + result.stderr).strip()
            if raw:
                value = raw.splitlines()[0].strip()
                source = "powershell"
        except FileNotFoundError:
            return None, "neither wmic nor powershell is available"

    # 两种来源都没值 → 无计划
    if not value:
        return None, ""

    # 解析 wmic 格式：20240520153000.000000+480
    if source == "wmic":
        m = re.fullmatch(
            r"(\d{4})(\d{2})(\d{2})(\d{2})(\d{2})(\d{2})\.\d+([+-]\d+)?",
            value,
        )
        if not m:
            return None, f"unexpected wmic format: {value}"
        return datetime(
            int(m.group(1)), int(m.group(2)), int(m.group(3)),
            int(m.group(4)), int(m.group(5)), int(m.group(6)),
        ), ""

    # 解析 powershell 格式：2024/5/20 15:30:00（月份可能不补零）
    m = re.fullmatch(
        r"(\d{4})[/-](\d{1,2})[/-](\d{1,2})\s+(\d{1,2}):(\d{2}):(\d{2})",
        value,
    )
    if not m:
        return None, f"unexpected powershell format: {value}"
    return datetime(
        int(m.group(1)), int(m.group(2)), int(m.group(3)),
        int(m.group(4)), int(m.group(5)), int(m.group(6)),
    ), ""

# ===== 核心层 =====
def schedule(target):
    """调度关机到 target 时间，返回 (status, message)。"""
    pass

def replace_schedule(target):
    """先取消已有计划再设新的，返回 (status, message)。"""
    pass

def cancel():
    """取消计划关机，返回 (status, message)。"""
    pass

def get_status():
    """查询当前状态，返回 (status, message)。"""
    pass

# ===== 表现层 =====
def run_cli(args):
    """命令行入口，按参数分发。"""
    pass

def show_status_and_help():
    """无参数时的落点：显示状态 + 帮助 + 等待回车。"""
    pass

# ===== 入口 =====
def main():
    pass

if __name__ == "__main__":
    main()