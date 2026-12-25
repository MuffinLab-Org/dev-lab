#include<stdio.h>

int main()
{
	void toUpper(char *s);
	void countletter(char *a,int *b,int *c);
	char a[101];
	int b,c;
	printf("enter:");
	scanf("%s",a);
	countletter(a,&b,&c);
	printf("big:%d\nsmall:%d\n",b,c);
	toUpper(a);
	printf("change:%s\n",a);
	return 0;
}

void countletter(char *a,int *b,int *c)
{
	char *p=a;
	*b=0;
	*c=0;
	while(*p!='\0')
	{
		if(*p>='A'&&*p<='Z')
			(*b)++;
		else if(*p>='a'&&*p<='z')	
			(*c)++;
		p++;
	}
}

void toUpper(char *s)
{
	char *p=s;
	while(*p!='\0')
	{
		if(*p>='a'&&*p<='z')
		{
				*p-=32;
		}
		p++;
	}

}