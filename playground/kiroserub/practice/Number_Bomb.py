import random
while True:
    lower_limit = input("请输入最小数字")
    upper_limit = input("请输入最大数字")
    try:
        num1 = int(lower_limit)
        num2 = int(upper_limit)
    except ValueError:
        print("请输入数字")
       
    num1 = int (num1)
    num2 = int (num2)

    if num2 - num1  <=3:
        print("差值必须大于3")
    else:
        print("请输入合理数值")
        break
      

num3 = num1 - 1
num4 = num2 + 1
bomb_number = random.randint(num3,num4)
print(f"炸弹的范围是{num3},到{num4}")



while True:
    guess_number = input("请输入猜测的数字")
    try:
        guess_number = int(guess_number)
    except ValueError:
        print("请输入数字")
        continue
    guess_number = int(guess_number)
    if guess_number > num4 or guess_number < num3: 
        print("数值异常，请输入范围内的数字")
        continue
    if guess_number == bomb_number :
        print("恭喜你炸了")
        break
    else:
        if guess_number < bomb_number:
            print(f"现在范围是{guess_number}到{num4}")
            num3 = guess_number
        else:
            print(f"现在的范围是{num3},{guess_number}")
            num4 = guess_number 

    

        

        


            


        

    

