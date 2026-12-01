#include <stdio.h>
int main()
{
    double p1,p2,p3,p4,p5;
	int	i;	
	double a=1+0.015;
	double b=1+0.0035/4.0;
	p1=1000*(1+5*0.03);
    p2=1000*(1+2*0.021)*(1+3*0.0275);		
    p3=1000*(1+3*0.0275)*(1+2*0.021);		
	p4=1000;
	for(i=0;i<5;i++)
	{
	p4=p4*a;
	}
	p5=1000;
	for(i=0;i<20;i++)
	{
	p5=p5*b;
	}		
    printf("方案1：%.2f\n",p1);
    printf("方案2：%.2f\n",p2);
    printf("方案3：%.2f\n",p3);
    printf("方案4：%.2f\n",p4);
    printf("方案5：%.2f\n",p5);
    return 0;
}