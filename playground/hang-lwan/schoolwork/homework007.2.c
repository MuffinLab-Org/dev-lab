#include<stdio.h>
int main()
{
int a[10],b,c,d[10];		//一个前,一个后
b=0;						//初始化
for(c=0;c<10;c++)
	{
	scanf("%d",&b);			//循环输入
	d[c]=b;
	if(b>0) a[c]=b;			//判断(题目要求)
	else a[c]=0;
	}
	printf("原来数组:")
for(c=0;c<10;c++)			//循环输出
	printf(" %6d",d[c]);
	printf("\n现在数组:");
for(c=0;c<10;c++)
	printf(" %6d",a[c]);
	return 0;
}