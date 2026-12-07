#include "stm32f10x.h"

void My_I2C_Init(void);
int My_I2C_SendBytes(I2C_TypeDef*I2Cx,uint8_t Addr,uint8_t *pData,uint16_t Size);


int main(void)
{
	My_I2C_Init();
	uint8_t send_data[] = {0x00 , 0x8d , 0x14 , 0xaf , 0xa5};
	//0x00为命令流   0x8d，0x14 为使能电荷泵  0xaf为打开屏幕开关 0xa5为让屏幕全亮
	My_I2C_SendBytes(I2C1 , 0x78 , send_data , 5 );
	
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
//发送地址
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
//4.检测寻址是否成功
	while(1)
	{
		if(I2C_GetFlagStatus(I2Cx,I2C_FLAG_ADDR) == SET ) //检测ADDR,为1则寻址成功
		{	
		break ;
		}
		if(I2C_GetFlagStatus(I2Cx,I2C_FLAG_AF) == SET )//检测是否收到ACK,若为1则未收到ACK
	{
		I2C_GenerateSTOP(I2Cx,ENABLE);//若未寻址成功则发送停止位
		return -1 ;//发送-1代表寻址失败
	}
	}
//5.清除ADDR(先读SR1,再读SR2即可清除)
	I2C_ReadRegister(I2Cx,I2C_Register_SR1);
	I2C_ReadRegister(I2Cx,I2C_Register_SR2);
	
//6.发送数据
		while(I2C_GetFlagStatus(I2Cx,I2C_FLAG_AF) == SET)//检查上一个数据有没有被拒收
		{//若被拒收（AF为0）则执行
			  I2C_ClearFlag(I2Cx,I2C_FLAG_AF);//清除标志
				I2C_GenerateSTOP(I2Cx,ENABLE);
				return -2; //发送-2表示数据拒收
		for(uint16_t i = 0;i<Size; i++)
		{	
			if(I2C_GetFlagStatus(I2Cx, I2C_FLAG_TXE) == SET) 
			{	
				break;
			}

		I2C_SendData(I2Cx,pData[i]);
		}
	}
		while(I2C_GetFlagStatus(I2Cx,I2C_FLAG_AF) == SET)//检查上一个数据有没有被拒收
		{//若被拒收（AF为0）则执行
			  I2C_ClearFlag(I2Cx,I2C_FLAG_AF);//清除标志
				I2C_GenerateSTOP(I2Cx,ENABLE);
				return -2; //发送-2表示数据拒收
			if(I2C_GetFlagStatus(I2Cx,I2C_FLAG_BTF) == SET)//BTF标志位代表移位寄存器和发送数据寄存器状态,1为空
			{
				break;
			}
	
	}
//7.发送停止位
I2C_GenerateSTOP(I2Cx,ENABLE);//发送停止位
	return 0 ;//发送成功
	


}