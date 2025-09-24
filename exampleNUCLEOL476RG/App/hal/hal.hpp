#ifndef __HAL_HPP__
#define __HAL_HPP__

#include <stdint.h>

namespace hal {



namespace led{

void initialize();
void on();
void off();
void toggle();

}






namespace modbus {


typedef bool (*OnRxByteFunctionType)(uint8_t);
typedef bool (*OnTimeoutFunctionType)();
typedef bool (*OnTxByteFunctionType)(uint8_t &);
typedef void (*OnTxEndFunctionType)();


void initialize( uint32_t speed );


void startRx();
void startTx(  );
void startDmaTx( uint8_t * buffer , uint16_t bufferSize );

void setOnRxByteHandler( hal::modbus::OnRxByteFunctionType handler );
void setOnTimeoutHandler( hal::modbus::OnTimeoutFunctionType handler );
void setOnTxByteHandler( hal::modbus::OnTxByteFunctionType handler );
void OnTxEndHandler( hal::modbus::OnTxEndFunctionType handler );






}//namespace modbus






}//namespace hal

#endif //__HAL_HPP__
