#//shutdownTool.py//#

import os
import subprocess
from datetime import datetime, timedelta

# Windows only for now.


def clear_screen():
    os.system("cls")


def pause():
    input("\n[INFO] Press Enter to return to the main menu...")


def run_shutdown(args):
    """Run shutdown.exe with the given arguments and return the finished process."""
    return subprocess.run(["shutdown"] + args, capture_output=True, text=True)


def input_shutdown_minutes():
    while True:
        user_input = input("[INPUT] Enter time in minutes (or 'q' to cancel): ").strip()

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


def set_shutdown_time():
    minutes = input_shutdown_minutes()
    if minutes is None:
        return

    seconds = minutes * 60
    target = datetime.now() + timedelta(minutes=minutes)
    note = f"Shutdown at {target.strftime('%H:%M')}, run: shutdown /a to cancel"
    command = ["/s", "/t", str(seconds), "/c", note]

    result = run_shutdown(command)
    message = (result.stdout + result.stderr).strip()

    # error 1190: a shutdown is already scheduled, ask before replacing it
    if result.returncode != 0 and (result.returncode == 1190 or "1190" in message):
        print("[WARN] A shutdown is already scheduled.")
        confirm = input("[INPUT] Replace it with the new one? (y/n): ").strip().lower()
        if confirm != "y":
            print("[INFO] Keeping the old schedule. Nothing changed.")
            return

        run_shutdown(["/a"])
        result = run_shutdown(command)
        message = (result.stdout + result.stderr).strip()

    if result.returncode == 0:
        print(f"[INFO] Shutdown scheduled at {target.strftime('%H:%M')} ({minutes} minutes later).")
    else:
        message = (result.stderr + result.stdout).strip()
        print(f"[WARN] Failed to schedule shutdown: {message}")


def cancel_shutdown():
    print("[WARN] Windows 'shutdown /a' will cancel ALL scheduled shutdowns/restarts.")
    confirm = input("[INPUT] Are you sure you want to proceed? (y/n): ").strip().lower()
    if confirm != "y":
        print("[INFO] Cancellation aborted.")
        return

    result = run_shutdown(["/a"])
    message = (result.stdout + result.stderr).strip()

    if result.returncode == 0:
        print("[INFO] Windows Shutdown canceled.")
    else:
        # error 1116 means no shutdown was scheduled
        message = (result.stderr + result.stdout).strip()
        print(f"[WARN] Nothing to cancel: {message}")


def main_menu():
    print("=" * 40)
    print("[MENU] Tool for shutting down your computer")
    print("-" * 40)
    print("1. Set the time for shutdown")
    print("2. Cancel the shutdown")
    print("3. Exit")
    print("=" * 40)


def main():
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


if __name__ == "__main__":
    main()
