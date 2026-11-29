/* 练习：输入华氏温度 f，按 c = 5/9 * (f - 32) 计算摄氏温度，
   结果保留一位小数，输出格式 "c=%.1f\n"。 */
#include <stdio.h>

int main(void)
{
    int f;
    double c;

    scanf("%d", &f);

    c = 5.0 / 9.0 * (f - 32);

    printf("c=%.1f\n", c);

    return 0;
}
