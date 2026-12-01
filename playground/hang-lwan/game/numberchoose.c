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
	srand((unsigned)time(NULL));
    b = rand() % 10000 + 1;
	b=b/100;
	//printf("%d\n",a+b);
	printf("%d+%d=",a,b);
	scanf("%d",&c);
	if(c!=a+b)
	{
	printf("你一共答对了%d",d);
	return 0;
	}
	else
	{
	 d+=1;
	}
}
}