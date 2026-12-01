#include <stdio.h>
int main()
{
	int a;
	int c=0;
	for(a=1;a<=100;a+=2)
	{
		if(a%3!=0)
		{c+=1;
		continue;
		}
	}
	printf("%d",c);
	return 0;
}