/* 练习：输入代表星期几的数字（1~5 表示周一到周五），
   输出对应的课外活动；输入 1~5 以外的数字输出 "输入有误\n"。 */
#include <stdio.h>

int main(void)
{
    int day;

    scanf("%d", &day);

    switch (day)
    {
        case 1:
            printf("周一 科技活动\n");
            break;
        case 2:
            printf("周二 社会活动\n");
            break;
        case 3:
            printf("周三 艺术活动\n");
            break;
        case 4:
            printf("周四 文艺活动\n");
            break;
        case 5:
            printf("周五 劳技活动\n");
            break;
        default:
            printf("输入有误\n");
            break;
    }

    return 0;
}
