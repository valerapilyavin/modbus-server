#include "hal.hpp"

#include "stm32l4xx_ll_usart.h"
#include "stm32l4xx_ll_tim.h"
#include "stm32l4xx_ll_dma.h"
#include "stm32l4xx_ll_gpio.h"


#define UART_HNDL USART2

#define DMA_HNDL DMA1
#define DMA_CHANNEL LL_DMA_CHANNEL_7

// One pulse timer , 80Mhz
// Prescaler = 2
#define TIMER_HNDL TIM6

//#define EN_Pin  LL_GPIO_PIN_4
//#define EN_Port GPIOC



#define TIMER_INTERRUPT() HAL_TIMER6_interrupt()
#define UART_INTERRUPT() HAL_UART2_interrupt()

#define DMA_INTERRUPT()  HAL_DMA1_Channel7_interrupt()





//Get Channel X transfer complete flag.
#define DMA_IsActiveFlag_TC()  LL_DMA_IsActiveFlag_TC7(DMA_HNDL)
//Get Channel X transfer error flag
#define DMA_IsActiveFlag_TE()  LL_DMA_IsActiveFlag_TE7(DMA_HNDL)

#define DMA_ClearFlag_TC()  LL_DMA_ClearFlag_TC7(DMA_HNDL)
#define DMA_ClearFlag_TE()  LL_DMA_ClearFlag_TE7(DMA_HNDL)


#define INPUT_DIRECTION()  //LL_GPIO_ResetOutputPin(EN_Port, EN_Pin)
#define OUTPUT_DIRECTION() //LL_GPIO_SetOutputPin(EN_Port, EN_Pin)

// 1.750 ms
#define TIMEOUT_3_5 35000

namespace hal::modbus {




static void stopRx();


static bool onRxByteFunctionDefault(uint8_t byte)
{
   return false;
}
static bool onTimeoutFunctionDefault()
{
  return false;
}

static bool onTxByteFunctionDefault( uint8_t & byte )
{
  byte = 0;
  return false;
}

static void onTxEndFunctionDefault()
{

}

static volatile OnRxByteFunctionType onRxByteFunction = onRxByteFunctionDefault;
static volatile OnTimeoutFunctionType onTimeoutFunction = onTimeoutFunctionDefault;

static volatile OnTxByteFunctionType onTxByteFunction = onTxByteFunctionDefault;


static volatile OnTxEndFunctionType onTxEndFunction = onTxEndFunctionDefault;





extern "C"
{


void TIMER_INTERRUPT()
{
	LL_TIM_ClearFlag_UPDATE(TIMER_HNDL);

	if(onTimeoutFunction())
	{
		stopRx();
	}



}


void UART_INTERRUPT()
{


 if(LL_USART_IsEnabledIT_RXNE( UART_HNDL ))
 {
    // Read Data Register Not Empty
    // It is cleared by a read to the USART_RDR register.
    if( LL_USART_IsActiveFlag_RXNE( UART_HNDL) )
    {
	    //LL_TIM_ClearFlag_UPDATE(TIMER_HNDL);
	    //LL_TIM_SetCounter(TIMER_HNDL, 0);
	    uint8_t byte = LL_USART_ReceiveData8(UART_HNDL);//read,clearRXNE

	    LL_TIM_DisableCounter(TIMER_HNDL);
	    LL_TIM_ClearFlag_UPDATE(TIMER_HNDL);
	    LL_TIM_SetCounter(TIMER_HNDL, 0);


	    if( onRxByteFunction(byte) )
	    {
	      LL_TIM_EnableCounter(TIMER_HNDL);
	    }
    }
 }

  //Transmit Data Register Empty Flag
  //It is cleared by a write to the USART_TDR register
  if( LL_USART_IsEnabledIT_TXE( UART_HNDL ) )
  {

     if(LL_USART_IsActiveFlag_TXE(UART_HNDL)  )
     {

	    uint8_t byte;
	    bool rc = onTxByteFunction(byte);

        LL_USART_TransmitData8(UART_HNDL, byte);

        if( rc == false )
        {
	        LL_USART_DisableIT_TXE(UART_HNDL);
	        LL_USART_EnableIT_TC(UART_HNDL);
        }

     }
  }

  // Transmission Complete Flag is set
  //It is cleared by software, writing 1 to the TCCF in the USART_ICR register or by a write to the USART_TDR register.
  if( LL_USART_IsActiveFlag_TC(UART_HNDL) && LL_USART_IsEnabledIT_TC(UART_HNDL))
  {

	  INPUT_DIRECTION();
	  startRx();
	  LL_USART_DisableIT_TC(UART_HNDL);
	  LL_USART_ClearFlag_TC(UART_HNDL);
	  onTxEndFunction();

  }

}


void DMA_INTERRUPT()
{

	LL_DMA_DisableChannel(DMA_HNDL, DMA_CHANNEL);
	LL_USART_EnableIT_TC(UART_HNDL);

	DMA_ClearFlag_TC();
	DMA_ClearFlag_TE();

}

}//extern "C"

void initialize( uint32_t speed)
{

	  INPUT_DIRECTION();

	  LL_USART_InitTypeDef USART_InitStruct = {0};

	  LL_USART_Disable(UART_HNDL);
	  USART_InitStruct.BaudRate = speed;
	  USART_InitStruct.DataWidth = LL_USART_DATAWIDTH_8B;
	  USART_InitStruct.StopBits = LL_USART_STOPBITS_1;
	  USART_InitStruct.Parity = LL_USART_PARITY_NONE;
	  USART_InitStruct.TransferDirection = LL_USART_DIRECTION_TX_RX;
	  USART_InitStruct.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
	  USART_InitStruct.OverSampling = LL_USART_OVERSAMPLING_16;
	  LL_USART_Init(UART_HNDL, &USART_InitStruct);

	  LL_TIM_SetAutoReload(TIMER_HNDL, TIMEOUT_3_5);

	  LL_USART_DisableOverrunDetect(UART_HNDL);


	  LL_DMA_SetPeriphAddress(DMA_HNDL, DMA_CHANNEL, LL_USART_DMA_GetRegAddr(UART_HNDL, LL_USART_DMA_REG_DATA_TRANSMIT));

	  LL_DMA_EnableIT_TC(DMA_HNDL, DMA_CHANNEL);
	  LL_DMA_EnableIT_TE(DMA_HNDL, DMA_CHANNEL);

	  LL_USART_EnableDMAReq_TX(UART_HNDL);

	  LL_TIM_SetCounter(TIMER_HNDL, 0);
	  LL_TIM_EnableUpdateEvent(TIMER_HNDL);
	  LL_TIM_EnableIT_UPDATE(TIMER_HNDL);


	 LL_USART_Enable(UART_HNDL);

}

void startRx()
{
	//LL_USART_ReceiveData8(UART_HNDL);
	LL_USART_EnableIT_RXNE(UART_HNDL);
}

static void stopRx()
{
	LL_USART_DisableIT_RXNE(UART_HNDL);
	//LL_USART_ReceiveData8(UART_HNDL);
}

void startTx(  )
{
	OUTPUT_DIRECTION();
	LL_USART_EnableIT_TXE(UART_HNDL);
}


void startDmaTx( uint8_t * buffer , uint16_t bufferSize )
{

	  OUTPUT_DIRECTION();
	  LL_DMA_SetDataLength(DMA_HNDL, DMA_CHANNEL, bufferSize);
	  LL_DMA_SetMemoryAddress(DMA_HNDL, DMA_CHANNEL, (uint32_t)buffer);
	  LL_USART_ClearFlag_TC(UART_HNDL);
	  DMA_ClearFlag_TC();
	  DMA_ClearFlag_TE();
	  LL_DMA_EnableChannel(DMA_HNDL, DMA_CHANNEL);

}


void setOnRxByteHandler( hal::modbus::OnRxByteFunctionType handler )
{

	if( handler == 0 )
	{
		handler = onRxByteFunctionDefault;
	}

 onRxByteFunction = handler;

}
void setOnTimeoutHandler( hal::modbus::OnTimeoutFunctionType handler )
{
	if( handler == 0 )
	{
		handler = onTimeoutFunctionDefault;
	}

	 onTimeoutFunction = handler;

}

void setOnTxByteHandler( hal::modbus::OnTxByteFunctionType handler )
{
	if( handler == 0 )
	{
		handler = onTxByteFunctionDefault;
	}

 onTxByteFunction = handler;

}

void OnTxEndHandler( hal::modbus::OnTxEndFunctionType handler )
{
	if( handler == 0 )
	{
		handler = onTxEndFunctionDefault;
	}

	 onTxEndFunction = handler;

}







}//namespace hal::modbus
