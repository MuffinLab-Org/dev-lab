import subprocess
try:
    subprocess.run(("shutdown","-a"))
    print("已取消先前关机指令")
except Exception:
    pass
while True:
    state=eval(input("是否制定定时关机程序1/2/3:" ))
    if state==1:
        print("开始自动关机程序") 
        second=int(input('多少分后关机'))  
        time=second*60
        if second<=0:
            print("数值异常")
            continue
        subprocess.run(["shutdown", "-s", "-t", str(time)])
        subprocess.run(["shutdown","-a"])
        print(f"系统将在{second}后关机")
    elif state==2:
        subprocess.run(["shutdown","-a"])
        print("已取消制定的关机程序")
    elif state==3:
        print("程序退出")
        break
else:
    print("错误")



    
    


    


