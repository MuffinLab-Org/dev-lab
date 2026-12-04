import subprocess
import datetime
from datetime import datetime,timedelta

try:
    subprocess.run(("shutdown","-a"))
    print("已取消先前关机指令")
except Exception:
    pass
while True:
    state=eval(input("是否制定定时关机程序1/2/3:" ))
    if state == 1:
        state2=eval(input("选择钟点还是分钟1/2"))
        if state2==1:
            print("开始自动关机程序") 
            shutdown_time=input('你想在什么时候关机')
            
            try:
                shutdown_time =datetime.strptime(shutdown_time.strip(),"%H:%M")
                
            except ValueError:
                print("请输入合理的时间")
                continue
            

            
            shutdown_time1 = shutdown_time.hour
            shutdown_time2 = shutdown_time.minute
            shutdown_time_second = shutdown_time1 * 3600 + shutdown_time2 * 60        
            
            now_time =datetime.now()
            now_time_HMS =now_time.strftime("%H:%M:%S")

            now_time1 = now_time.hour
            now_time2 = now_time.minute
            now_time3 = now_time.second
            now_time_second = now_time1*3600 + now_time2 * 60 + now_time3

            shutdown_time_time =shutdown_time.strftime("%H:%M:%S")

            if now_time_second < shutdown_time_second :
                print(f"系统将在今天{shutdown_time_time}关机") 
                P1_second = shutdown_time_second - now_time_second
                subprocess.run(["shutdown", "-s", "-t", str(P1_second)])
                subprocess.run(["shutdown","-a"])
                
            else:
                print(f"系统将在明天{shutdown_time_time}关机")
                P2_second = shutdown_time_second - now_time_second + 86400
                subprocess.run(["shutdown", "-s", "-t", str(P2_second)])
                subprocess.run(["shutdown","-a"])
        else:  
            print("开始自动关机程序") 
            second=int(input('多少分后关机'))  
            time=second*60
            if second<=0:
                print("数值异常")
                continue
            subprocess.run(["shutdown", "-s", "-t", str(time)])
            subprocess.run(["shutdown","-a"])
            print(f"系统将在{second}后关机")


    elif state == 2:
        subprocess.run(["shutdown","-a"])
        print("已取消制定的关机程序")
    elif state == 3:
        print("程序退出")
        break
    else:
        print("请输入提示数字")


    



    
    


    


