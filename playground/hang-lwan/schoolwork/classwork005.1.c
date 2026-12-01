#include <stdio.h>
int main()
{
	int i;
	int a=0;
	for(i=1;i<=100;i=i+2)
	{
	a=a+i;
	}
	printf("%d\n",a);
	return 0;
}