#include<stdio.h>
#include<math.h>
int main()
{int f(int a);
int s,z;
scanf("%d",&s);
z=f(s);
printf("prime number:");
if(z)
	printf("no\n");
else
	printf("yes\n");
return 0;
}





int f(int a)
{int k,i;
k=sqrt(a);
for(i=2;i<=k;i++)
	if(a%i==0)break;
return (i<=k?1:0);
}