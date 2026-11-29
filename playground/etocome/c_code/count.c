/* 练习 2：输入一行字符，分别统计英文字母、空格、数字和其它字符的个数。
   输出格式："英文字母=%d 空格=%d 数字字符=%d 其它字符=%d\n"。 */
#include <stdio.h>

int main(void)
{
    char x;
    int letters = 0, spaces = 0, digits = 0, other = 0;

    while ((x = (char)getchar()) != '\n' && x != EOF)
    {
        if ((x >= 'a' && x <= 'z') || (x >= 'A' && x <= 'Z'))
        {
            letters++;
        }
        else if (x == ' ')
        {
            spaces++;
        }
        else if (x >= '0' && x <= '9')
        {
            digits++;
        }
        else
        {
            other++;
        }
    }

    printf("英文字母=%d 空格=%d 数字字符=%d 其它字符=%d\n", letters, spaces, digits, other);

    return 0;
}
