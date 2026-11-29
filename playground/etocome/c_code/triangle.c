/* 练习：输入三角形的三条边长 a、b、c（空格分隔），求面积并保留两位小数。
   s = (a + b + c) / 2，area = sqrt(s(s-a)(s-b)(s-c))，输出 "area=%.2f\n"。 */
#include <stdio.h>
#include <math.h>

int main(void)
{
    double a, b, c, s, area;

    scanf("%lf%lf%lf", &a, &b, &c);

    if (a + b > c && a + c > b && b + c > a)
    {
        s = (a + b + c) / 2.0;
        area = sqrt(s * (s - a) * (s - b) * (s - c));
        printf("area=%.2f\n", area);
    }

    return 0;
}
