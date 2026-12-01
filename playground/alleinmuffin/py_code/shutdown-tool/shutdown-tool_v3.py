#//shutdownTool.py//#
import os
import platform
import subprocess
import sys
import time

# Every timer gets this prefix plus a timestamp, so unit names never collide.
SHUTDOWN_UNIT_PREFIX = "shutdown-tool-task"


def clear_screen():
    if platform.system() == "Windows":
        os.system("cls")
    else:
        os.system("clear")


def pause():
    input("\n[INFO] Press Enter to return to the main menu...")


def run_cmd(args):
    """Run a command and return (ok, combined output)."""
    try:
        result = subprocess.run(args, capture_output=True, text=True)
    except FileNotFoundError:
        return False, f"command not found: {args[0]}"
    output = (result.stdout + result.stderr).strip()
    return result.returncode == 0, output


def run_sudo(args):
    """Run via sudo: skip the prompt when credentials are cached, else let sudo ask."""
    cached, _ = run_cmd(["sudo", "-n", "true"])
    prefix = ["sudo", "-n"] if cached else ["sudo"]
    return run_cmd(prefix + args)


def input_shutdown_minutes():
    while True:
        user_input = input(
            "[INPUT] Enter time in minutes (or 'q' to cancel): "
        ).strip()

        if user_input.lower() == "q":
            print("[INFO] Operation canceled.")
            return None

        try:
            minutes = int(user_input)
        except ValueError:
            print("[WARN] Invalid input. Please enter a valid number.")
            continue

        if minutes <= 0:
            print("[WARN] Please enter a positive number.")
            continue

        return minutes


# ================= Windows ==================


def windows_set_shutdown_time():
    minutes = input_shutdown_minutes()
    if minutes is None:
        return

    seconds = minutes * 60
    ok, output = run_cmd(["shutdown", "/s", "/t", str(seconds)])
    if ok:
        print(f"[INFO] Windows shutdown scheduled in {minutes} minutes.")
        return

    # Error 1190: another shutdown is already pending.
    print(f"[WARN] Failed to schedule shutdown: {output or 'unknown error'}")
    print("[INFO] A shutdown may already be pending; cancel it first (menu option 2).")


def windows_cancel_shutdown():
    print("[WARN] Windows 'shutdown /a' cancels ALL pending shutdowns/restarts.")
    confirm = input("[INPUT] Are you sure you want to proceed? (y/n): ").strip()
    if confirm.lower() != "y":
        print("[INFO] Cancellation aborted.")
        return

    ok, output = run_cmd(["shutdown", "/a"])
    if ok:
        print("[INFO] Windows shutdown canceled.")
        return

    # Error 1116: nothing was scheduled.
    print(f"[WARN] Failed to cancel: {output or 'no scheduled shutdown'}")


# ================= Linux =================


def linux_list_own_timers():
    """Return the timer units this tool created."""
    ok, output = run_cmd(
        [
            "systemctl",
            "list-timers",
            "--all",
            "--no-legend",
            f"{SHUTDOWN_UNIT_PREFIX}*.timer",
        ]
    )
    if not ok or not output:
        return []

    # The unit name is not the first column, so scan the whole line.
    timers = []
    for line in output.splitlines():
        for token in line.split():
            if token.startswith(SHUTDOWN_UNIT_PREFIX) and token.endswith(".timer"):
                if token not in timers:
                    timers.append(token)
                break
    return timers


def linux_stop_timers(timers):
    """Stop the given timers together with their paired services."""
    stopped = True
    for timer in timers:
        service = timer[: -len(".timer")] + ".service"
        ok, output = run_sudo(["systemctl", "stop", timer])
        if not ok:
            stopped = False
            print(f"[WARN] Failed to stop {timer}: {output or 'permission denied'}")
        # Stop the service too, in case the timer already fired.
        run_sudo(["systemctl", "stop", service])
    return stopped


def linux_set_shutdown_time():
    minutes = input_shutdown_minutes()
    if minutes is None:
        return

    # Replace our own previous schedule, so only one shutdown stays pending.
    existing = linux_list_own_timers()
    if existing:
        print(f"[INFO] Replacing {len(existing)} existing timer(s) from this tool...")
        if not linux_stop_timers(existing) or linux_list_own_timers():
            print("[WARN] Could not remove the old timer; refusing to add a second one.")
            return

    unit = f"{SHUTDOWN_UNIT_PREFIX}-{int(time.time())}"
    ok, output = run_sudo(
        [
            "systemd-run",
            "--on-active",
            f"{minutes}min",
            f"--unit={unit}",
            "systemctl",
            "poweroff",
        ]
    )
    if ok:
        print(f"[INFO] Linux shutdown scheduled in {minutes} minutes.")
        return

    print(f"[WARN] systemd-run failed: {output or 'unknown error'}")
    print("[INFO] Falling back to 'shutdown -h'...")
    ok, output = run_sudo(["shutdown", "-h", f"+{minutes}"])
    if ok:
        print(f"[INFO] Linux shutdown scheduled in {minutes} minutes.")
        return

    print(f"[ERROR] Cannot schedule shutdown: {output or 'permission denied'}")


def linux_cancel_shutdown():
    timers = linux_list_own_timers()
    if timers:
        print(f"[INFO] Found {len(timers)} timer(s) from this tool; canceling...")
        linux_stop_timers(timers)
        if linux_list_own_timers():
            print("[WARN] Some timers are still active; try 'shutdown -c' manually.")
        else:
            print("[INFO] Own timer(s) canceled. Other system timers untouched.")
        return

    print("[WARN] No timer from this tool was found.")
    print("[WARN] 'shutdown -c' cancels ALL pending shutdowns on this system.")
    confirm = input("[INPUT] Are you sure you want to proceed? (y/n): ").strip()
    if confirm.lower() != "y":
        print("[INFO] Cancellation aborted.")
        return

    ok, output = run_sudo(["shutdown", "-c"])
    if ok:
        print("[INFO] All scheduled shutdowns canceled.")
        return

    # Legacy fallback; this kills every shutdown process, not just ours.
    print(f"[WARN] 'shutdown -c' failed: {output or 'no scheduled shutdown'}")
    ok, output = run_sudo(["killall", "shutdown"])
    if ok:
        print("[INFO] Terminated running shutdown processes.")
    else:
        print(f"[WARN] Nothing to cancel: {output or 'no scheduled shutdown'}")


# ================= macOS =================


def mac_set_shutdown_time():
    minutes = input_shutdown_minutes()
    if minutes is None:
        return

    # No systemd here; only 'shutdown -h' is available.
    ok, output = run_sudo(["shutdown", "-h", f"+{minutes}"])
    if ok:
        print(f"[INFO] macOS shutdown scheduled in {minutes} minutes.")
        return

    print(f"[ERROR] Cannot schedule shutdown: {output or 'permission denied'}")


def mac_cancel_shutdown():
    print("[WARN] Canceling clears ALL pending shutdowns on this Mac.")
    confirm = input("[INPUT] Are you sure you want to proceed? (y/n): ").strip()
    if confirm.lower() != "y":
        print("[INFO] Cancellation aborted.")
        return

    ok, output = run_sudo(["shutdown", "-c"])
    if ok:
        print("[INFO] macOS shutdown canceled.")
        return

    # 'killall' affects every shutdown process, including ones not started here.
    print(f"[WARN] 'shutdown -c' failed: {output or 'no scheduled shutdown'}")
    ok, output = run_sudo(["killall", "shutdown"])
    if ok:
        print("[INFO] Terminated running shutdown processes.")
    else:
        print(f"[WARN] Nothing to cancel: {output or 'no scheduled shutdown'}")


# ================= main =================


def set_shutdown_time():
    system = platform.system()
    if system == "Windows":
        windows_set_shutdown_time()
    elif system == "Linux":
        linux_set_shutdown_time()
    elif system == "Darwin":
        mac_set_shutdown_time()
    else:
        print(f"[WARN] Unsupported operating system: {system}.")
        sys.exit(1)


def cancel_shutdown():
    system = platform.system()
    if system == "Windows":
        windows_cancel_shutdown()
    elif system == "Linux":
        linux_cancel_shutdown()
    elif system == "Darwin":
        mac_cancel_shutdown()
    else:
        print(f"[WARN] Unsupported operating system: {system}.")


def main_menu():
    print("=" * 40)
    print("[MENU] Tool for shutting down your computer")
    print("-" * 40)
    print("1. Set the time for shutdown")
    print("2. Cancel the shutdown")
    print("3. Exit")
    print("=" * 40)


def main():
    try:
        while True:
            clear_screen()
            main_menu()
            choice = input("[INPUT] Enter your choice (1/2/3): ").strip()

            if choice == "1":
                set_shutdown_time()
                pause()
            elif choice == "2":
                cancel_shutdown()
                pause()
            elif choice == "3":
                print("[INFO] Exiting the program.")
                break
            else:
                print("[WARN] Invalid choice.")
                pause()
    except KeyboardInterrupt:
        print("\n[INFO] Interrupted by user.")


if __name__ == "__main__":
    main()
