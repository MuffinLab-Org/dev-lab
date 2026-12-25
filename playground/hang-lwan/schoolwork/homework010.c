#include <stdio.h>

int main()
{
	void split(int x,int *ge,int *shi,int *bai);					//声明
int a,b,c,d;
	printf("请输入三位数:");
	scanf("%d",&b);
	split(b,&a,&c,&d);												//分函数:计算个十百
	printf("输出:%d,百位:%d十位:%d个位:%d",b,d,c,a);
	return 0;
}
void split(int x,int *ge,int *shi,int *bai)							//定义
{
	*ge=x%10;														//个
	*shi=(x/10)%10;													//十		
	*bai=x/100;														//百
}