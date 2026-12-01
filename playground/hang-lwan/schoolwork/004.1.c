#include<stdio.h>
int main()
{
double i,c;
int b;
printf("enter I:");
scanf("%lf",&i);
if(i>=1000000)
	b=10;
else
b=i/100000;
switch(b)
{
	case 0:		c=i*0.1;break;
	case 1:		c=(i-100000)*0.075+100000*0.1;break;
	case 2:		
	case 3:		c=(i-200000)*0.05+100000*0.1+100000*0.075;break;
	case 4:
	case 5:		c=(i-400000)*0.03+100000*0.1+100000*0.075+200000*0.05;break;
	case 6:
	case 7:
	case 8:
	case 9:		c=(i-600000)*0.015+100000*0.1+100000*0.075+200000*0.05+200000*0.03;break;
	case 10:	c=(i-1000000)*0.01+100000*0.1+100000*0.075+200000*0.05+200000*0.03+400000*0.015;break;
}
printf("应发奖金总数:%8.4f\n",c);
return 0;
}