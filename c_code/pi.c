/* 练习 3：用 π/4 ≈ 1 - 1/3 + 1/5 - 1/7 + … 计算 π 的近似值，
   直到最后一项的绝对值小于 1e-8。输出格式："PI=%7.5f\n"。 */
#include <stdio.h>

int main(void)
{
    double sum = 0.0;
    double term;
    int denominator = 1;
    int sign = 1;

    do
    {
        term = 1.0 / denominator;
        sum += sign * term;
        sign = -sign;
        denominator += 2;
    } while (term >= 1e-8);

    printf("PI=%7.5f\n", 4 * sum);

    return 0;
}
