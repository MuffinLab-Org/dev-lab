#include "stm32f10x.h"
#include <stdio.h>

void My_USART_SendBytes(USART_TypeDef *USARTx, uint8_t *pData , uint16_t Size);
void My_USART_Init(void);



int main(void)
	{
	My_USART_Init();
		
		
	}
		void My_USART_SendBytes(USART_TypeDef *USARTx, uint8_t *pData , uint16_t Size)
			{	
			for(uint32_t i = 0 ; i < Size ; i++)
				{while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) == RESET);//数据寄存器为空时输入新字符
					USART_SendData(USART1,pData[i]);
				}
				while(USART_GetFlagStatus(USART1,USART_FLAG_TC) == RESET);//寄存器和发送器都为空时停止
			}
void My_USART_Init(void)
	{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
	USART_InitTypeDef USART_InitStruct;
	USART_InitStruct.USART_BaudRate = 115200;
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	USART_InitStruct.USART_Parity = USART_Parity_No;
	USART_InitStruct.USART_Mode =USART_Mode_Rx|USART_Mode_Tx;
	
	USART_Init(USART1,&USART_InitStruct);  

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_USART1,ENABLE);
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	

	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_7;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
				
				
	USART_Cmd(USART1,ENABLE);
	
	
	
}
	
int fputc(int ch , FILE *f)
{
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE) == RESET);
	USART_SendData(USART1,(uint8_t)ch);
	return ch;
	
	
		
}
					
				
