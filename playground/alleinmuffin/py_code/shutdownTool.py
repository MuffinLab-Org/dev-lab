#//shutdownTool.py//#

import subprocess
import os
import platform

def clear_screen():
    if platform.system() == "Windows":
        os.system("cls")
    else:
        os.system("clear")

def pause():
    input("\n[INFO] Press Enter to return to the main menu...")
    
def set_shutdown_time():
    while True:

        user_input = input("[INPUT]Enter time in minutes (or 'q' to cancel): ").strip()
        
        if user_input.lower() == 'q':
            print("[INFO] Operation canceled.")
            return 
            
        try:
            minutes = int(user_input)
            if minutes <= 0:
                print("[WARN] Please enter a positive number.")
                continue
            
            system = platform.system()
            
            if system == "Windows":                               
                seconds = minutes * 60
                subprocess.run(["shutdown", "/s", "/t", str(seconds)])
                print(f"[INFO] {system} Shutdown scheduled in {minutes} minutes.")
                break
            
            elif system == "Linux" or system == "Darwin":
                seconds = minutes * 60
                subprocess.run(["sudo", "shutdown", "-h", f"+{minutes}"])
                print(f"[INFO] {system} Shutdown scheduled in {minutes} minutes.")
                break
                
            else:
                print(f"[WARN] Unsupported operating system: {system}.")           
                break
        
        except ValueError:
            print("[WARN] Invalid input. Please enter a valid number.")
    
def cancel_shutdown():
    system = platform.system()
    try:    
        if system == "Windows":
            result = subprocess.run(["shutdown", "/a"], capture_output=True, text=True)
            if result.returncode == 0:
                print(f"[INFO] {system} Shutdown canceled.")
            else:
                print(f"[WARN] Failed to cancel {system} shutdown. No scheduled shutdown or permission denied..")
        
        elif system == "Linux" or system == "Darwin":
            result = subprocess.run(["sudo", "shutdown", "-c"], capture_output=True, text=True)
            if result.returncode == 0:
                print(f"[INFO] {system} Shutdown canceled.")
            else:
                print("Failed to run 'sudo shutdown -c'\nNow try 'sudo killall shutdown'")
                result = subprocess.run(["sudo", "killall", "shutdown"], capture_output=True, text=True)
                if result.returncode == 0:
                    print(f"[INFO] {system} Shutdown canceled.")
                else:
                        print(f"[WARN] Failed to cancel {system} shutdown. No scheduled shutdown or permission denied..")
        else:
            print(f"[WARN] Unsupported operating system: {system}.")
    except Exception as e:
        print(f"[ERROR] An error occurred while trying to cancel the shutdown: {e}")

def main_menu():
    print("=" * 40)
    print("[MENU] Tool for shutdown your computer")
    print("-" * 40)
    print("1. Set the time for shutdown")
    print("2. Cancel the shutdown")
    print("3. Exit")
    print("=" * 40)

def main():
    while True:
        clear_screen()
        main_menu()       
        choice = input("[INPUT]Enter your choice (1/2/3): ").strip()

        if choice == "1":
            set_shutdown_time()
            pause()
        elif choice == "2":
            cancel_shutdown()
            pause()
        elif choice == "3":
            print("[INFO]Exiting the program.")
            break
        else:
            print("[WARN]Invalid choice.")
            pause()
            
if __name__ == "__main__":
    main()
