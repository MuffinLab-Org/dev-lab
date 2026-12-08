#include <stdio.h>
int main()
{
	void A(float sco[][4],int n);
	void B(float sco[][4],int n);
	void C(float sco[][4],int n);
	float sco[100][4];
	int N,i,j;
	N=0;
	printf("请输入学生人数 N(N<=100):");
	scanf("%d",&N);
	for(i=0;i<N;i++)
	{
	printf("请输入第%d个学生的4门课程成绩：\n",i+1);
	for(j=0;j<4;j++)
		{
		printf("%d:",j+1);
		scanf("%f",&sco[i][j]);				//输入成绩
		}
	}
	A(sco,N);									//调用函数
	B(sco,N);
	C(sco,N);
	return 0;
}
void A(float sco[][4],int n)					// 计算平均分
{
	int i,j;
	float sum;
	printf("\n每个学生平均分\n");
	for(i=0;i<n;i++)
	{
        sum=0;
        for(j=0;j<4;j++)
		{
			sum+=sco[i][j];
		}
		printf("第%d号学生平均分：%.2f\n",i+1,sum/4.0);
	}
}
void B(float sco[][4],int n)					// 计算平均分
{
    int i,j;
	float sum;
    printf("\n每门课程平均分\n");
    for(j=0;j<4;j++)
	{
        sum=0;
        for(i=0;i<n;i++)
		{
            sum+=sco[i][j];
		}
        printf("第%d门课平均分：%.2f\n",j+1,sum/n);
	}
}
void C(float sco[][4],int n)					// 最高分，输出
{
	int i,j;
	float max;
	int t,o;
	max=sco[0][0];
	t=1;
	o=1;
	for(i=0;i<n;i++)
	{
		for(j=0;j<4;j++)
		{
			if(sco[i][j]>max)
			{
				max=sco[i][j];
				t=i+1;
				o=j+1;
			}
		}
	}
	printf("\n最高分信息\n");
	printf("最高分：%.2f，属于第%d个学生，第%d门课\n", max,t,o);
}