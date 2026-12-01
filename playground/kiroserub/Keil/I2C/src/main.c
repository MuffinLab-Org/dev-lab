#include "stm32f10x.h"

void My_I2C_Init(void);
int My_I2C_SendBytes(I2C_TypeDef*I2Cx,uint8_t Addr,uint8_t *pData,uint16_t Size);


int main(void)
{
	My_I2C_Init();
	
	
	
	while(1)
	{
	}
}
void My_I2C_Init(void)
{
	//1.IO引脚初始化,重映射
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_I2C1,ENABLE);
	//2.对PB8和PB9进行初始化
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	GPIO_InitTypeDef GPIO_InitStruct;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB,&GPIO_InitStruct);
	//GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8 | GPIO_Pin_9;
	//GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_OD;
	//GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	//GPIO_Init(GPIOB,&GPIO_InitStruct);
	
	
	//2.初始化I2C模块
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1,ENABLE);//开启I2C1时钟
	RCC_APB1PeriphResetCmd(RCC_APB1Periph_I2C1,ENABLE);//施加复位信号
	RCC_APB1PeriphResetCmd(RCC_APB1Periph_I2C1,DISABLE);//释放复位信号
	I2C_InitTypeDef I2C_InitStrcut;
	I2C_InitStrcut.I2C_ClockSpeed = 400000;//波特率400K
	I2C_InitStrcut.I2C_Mode = I2C_Mode_I2C;//模式为标准的I2C
	I2C_InitStrcut.I2C_DutyCycle = I2C_DutyCycle_2;//占空比为2:1
	I2C_Init(I2C1,&I2C_InitStrcut);
	I2C_Cmd(I2C1,ENABLE);//闭合I2C1的总开关
	

		
}

int My_I2C_SendBytes(I2C_TypeDef*I2Cx,uint8_t Addr,uint8_t *pData,uint16_t Size)
{
//1.等待总线空闲
	while(I2C_GetFlagStatus(I2Cx,I2C_FLAG_BUSY) == SET)//BUSY标志位：总线忙标志位0空闲
//2.发送起始位
	I2C_GenerateSTART(I2Cx,ENABLE);
	while(I2C_GetFlagStatus(I2Cx,I2C_FLAG_SB) == RESET);//SB标志位：检测起始位发送完成0未发送1发送完成
//3.发送地址
	I2C_ClearFlag(I2Cx,I2C_FLAG_AF);//清除AF
	I2C_SendData(I2Cx, Addr & 0xfe);//发送地址+RW#
		


}