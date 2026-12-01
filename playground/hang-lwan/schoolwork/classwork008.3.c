#include <stdio.h>
#include <string.h>
int main()
{
char name[5][100];
int max=0,a=0;
int i,len;
for (i=0;i<5;i++)
    {
     printf("输入第%d位学生姓名:",i+1);
     scanf("%s", name[i]);
     len=strlen(name[i]);					//输入名称
     if(len>max)
        {
         max=len;							//比较
         a=i;
        }
    }
    printf("最长姓名：%s,长度：%d\n",name[a], max);
    return 0;
}