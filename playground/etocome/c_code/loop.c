/* 练习 1：输出 1~100 之间所有能被 7 整除的整数，格式 "%3d"。 */
#include <stdio.h>

int main(void)
{
    int a;

    for (a = 1; a <= 100; a++)
    {
        if (a % 7 == 0)
        {
            printf("%3d", a);
        }
    }

    return 0;
}
