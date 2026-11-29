/* 练习：输入整数 x，按下述分段函数计算 y：
   x >= 10      y = 2x + 9
   0 < x < 10   y = x + 1
   x == 0       y = 0
   x < 0        y = 2x - 9
   输出格式 "y=%d\n"。 */
#include <stdio.h>

int main(void)
{
    int x, y;

    scanf("%d", &x);

    if (x >= 10)
    {
        y = 2 * x + 9;
    }
    else if (x == 0)
    {
        y = 0;
    }
    else if (x < 0)
    {
        y = 2 * x - 9;
    }
    else
    {
        y = x + 1;
    }

    printf("y=%d\n", y);

    return 0;
}
