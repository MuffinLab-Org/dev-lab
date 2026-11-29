/* 练习：输入一个整数，判断能否同时被 2 和 3 整除。
   能则输出 "a=%d\n"，否则输出 "该数不能被2和3整除\n"。 */
#include <stdio.h>

int main(void)
{
    int a;

    scanf("%d", &a);

    if (a % 2 == 0 && a % 3 == 0)
    {
        printf("a=%d\n", a);
    }
    else
    {
        printf("该数不能被2和3整除\n");
    }

    return 0;
}
