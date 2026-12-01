#include <stdio.h>
int main()
{
    char c1='C', c2='h', c3='i', c4='n', c5='a';//输入字母
    c1 = c1 + 4;								//加4改变字母
    c2 = c2 + 4;
    c3 = c3 + 4;
    c4 = c4 + 4;
    c5 = c5 + 4;
	printf("putchar输出结果：");				//输出格式
    putchar(c1);								//输出新字母
    putchar(c2);
    putchar(c3);
    putchar(c4);
    putchar(c5);
    printf("\nprintf输出结果：%c%c%c%c%c\n", c1,c2,c3,c4,c5);//另一种输出;
    return 0;
}
