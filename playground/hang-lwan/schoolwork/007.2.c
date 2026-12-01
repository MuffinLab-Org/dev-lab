#include <stdio.h>
int main()
{
	int a[3][2]={{3,4},{1,6},{5,7}};
	int b,c;
	int d=0;
	printf("Êä³ö:\n");
	for(b=0;b<3;b++)
		{for(c=0;c<2;c++)
			{
				printf("%5d",a[b][c]);
				d=d+a[b][c];}
		printf("\n");
		}
		printf("×ÜÊı:%d\n  ",d);
		return 0;
}