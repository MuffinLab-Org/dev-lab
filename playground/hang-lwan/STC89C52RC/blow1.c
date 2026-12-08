#include <reg52.h>
typedef unsigned int u16;
typedef unsigned char u8;

sbit A=P1^0;
sbit G=P1^1;
sbit C=P1^2;
sbit D=P1^3;

void delay(u16 t)
{
  u16 i,j;
  for(i=t;i>0;i--)
    for(j=110;j>0;j--);
}

void main()
{
  while(1)
  {
    A=1;G=0;C=0;D=0;delay(35);
    A=0;G=1;C=0;D=0;delay(35);
    A=0;G=0;C=1;D=0;delay(35);
    A=0;G=0;C=0;D=1;delay(35);
  }
}