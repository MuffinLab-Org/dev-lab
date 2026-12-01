#include <stdio.h>
#include <stdlib.h>
#include <time.h>
int main()
{	    
	int a,b,c,d;
	d=0;
while(1)
{
	srand((unsigned)time(NULL));
    a = rand() % 100 + 1;
    b = rand() % 100 + 1;
	//printf("%d\n",a+b);
	printf("%d+%d=",a,b);
	scanf("%d",&c);
	if(c!=a+b)
	{
	printf("ÄãÒ»¹²´ð¶ÔÁË%d",d);
	return 0;
	}
	else
	{
	 d+=1;
	}
}
}
