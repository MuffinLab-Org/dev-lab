#include <stdio.h>
int main()
{
double a[4][3],f,c,sum,avg;
int i,j;
sum=0;
avg=0;
    for(i=0;i<4;i++)
    {
	printf("输入第%d个学生3门成绩，空格隔开：",i+1);				//i+1对齐
	scanf("%lf %lf %lf",&a[i][0],&a[i][1],&a[i][2]);				//输入
    }
    for(i=0;i<4;i++)
    {
		sum=a[i][0]+a[i][1]+a[i][2];								//个人总分+平均分
		avg=sum/3.0;
        printf("学生%d：总分=%.2f，平均分=%.2f\n",i+1,sum,avg);
    }
    printf("\n各门课程平均分\n");
    for(j=0,f=0;j<3;j++)											//科目平均分:总分>>>平均分
    {
        for(i=0;i<4;i++)
        {
		f+=a[i][j];
        }
		c=f/4;
        printf("第%d门课平均分：%.2f\n",j+1,c);
    }
return 0;
}
