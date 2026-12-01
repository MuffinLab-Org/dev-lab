#include <stdio.h>
int main()
{
	int a,i,b,c;
	i=0;
	b=0;
	a=0;
	while(1)
	{
		b=b+a;
		printf("enter:");
		scanf("%d",&a);
		i+=1;
	if(a<-1)
		{printf("wong\n");
		a=0;
		i-=1;}
	else if(a==-1)
	{
	i-=1;
printf("平均:%d\n",b/i);
printf("总数:%d\n",b);
return 0;
	}}
return 0;
}