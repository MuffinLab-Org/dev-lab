#include<stdio.h>
int main()
{
	double a[10],c,d;
	int t=0;
	int b;						//使用整型,否则for循环使用不了
	c=0;d=0;
for(b=0;b<10;b++)
	{
	scanf("%lf",&c);			//循环输入
	a[b]=c;
	if(c>=60)t++;
	d=d+a[b];					//总数ing
	}
printf("总分:%8.2f",d);
printf("平均分:%8.2f",d/10);
printf("及格人数:%d",t);
return 0;
}