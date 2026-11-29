/* 练习：把两个两位数 a、b 合并成一个整数 c。
   a 的十位、个位依次放在 c 的十位、千位；
   b 的十位、个位依次放在 c 的个位、百位。
   例：a=45, b=12 → c=5241。输入用逗号分隔，输出 "c=%d\n"。 */
#include <stdio.h>

int main(void)
{
    int a, b;
    int a_tens, a_ones, b_tens, b_ones, c;

    scanf("%d,%d", &a, &b);

    a_tens = a / 10;
    a_ones = a % 10;
    b_tens = b / 10;
    b_ones = b % 10;

    c = a_tens * 10 + a_ones * 1000 + b_tens + b_ones * 100;

    printf("c=%d\n", c);

    return 0;
}
