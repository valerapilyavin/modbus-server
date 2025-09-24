#include "Server.hpp"
#include "hal/hal.hpp"


bool Server::mbCheckDeviceID( uint8_t deviceID )
{
   if( deviceID == 1 )
	   return true;

  return false;
}


void Server::initialize()
{

	hal::led::initialize();
	hal::led::off();

	   hal::modbus::setOnRxByteHandler( onModbusRxByteHandler );
	   hal::modbus::setOnTimeoutHandler( onModbusTimeoutHadler );
	   hal::modbus::setOnTxByteHandler( onModbusTxByteHandler );
	   hal::modbus::OnTxEndHandler( onModbusTxEndHandler );
	   hal::modbus::initialize( 57600 );

	   hal::modbus::startRx();

}


void Server::run()
{
	  if( mbGetRxReadyEvent()  )
	  {

		bool rc =  mbProcess();

#if MB_DMA_TX == 0
       if( rc )
		  hal::modbus::startTx(  );
#else
       if( rc ) {
			 uint16_t size;
			 uint8_t * buffer = mbGetTxBuffer(size);
	         hal::modbus::startDmaTx( buffer , size  );
       }
#endif

	  }


}

//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////



bool Server::onModbusRxByteHandler(uint8_t byte)
{
	return Server::instance().mbPutRxCharacter( byte );
}
bool Server::onModbusTimeoutHadler()
{
	return Server::instance().mbRxEnd();
}


bool Server::onModbusTxByteHandler( uint8_t & byte )
{
	return Server::instance().mbGetTxCharacter( byte );
}
void Server::onModbusTxEndHandler()
{
	Server::instance().mbRxPrepare();
	hal::led::toggle();
}

//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////

void Server::onReadCoilsX01( MBServer::ReadCoilsX01 & instance )
{
  instance.process(*this);
}
void Server::onReadDiscreteInputsX02( MBServer::ReadDiscreteInputsX02 & instance)
{
  instance.process(*this);
}
void Server::onReadHoldingRegistersX03(MBServer::ReadHoldingRegistersX03 & instance)
{
 instance.process(*this); 
}
void Server::onReadInputRegistersX04(MBServer::ReadInputRegistersX04 & instance)
{
  instance.process(*this);
}
void Server::onWriteSingleCoilX05(MBServer::WriteSingleCoilX05 & instance)
{
  instance.process(*this);
}
void Server::onWriteSingleRegisterX06(MBServer::WriteSingleRegisterX06 & instance)
{
  instance.process(*this);
}
void Server::onWriteMultipleCoilsX0F(MBServer::WriteMultipleCoilsX0F & instance)
{
  instance.process(*this);
}
void Server::onWriteMultipleRegistersX10(MBServer::WriteMultipleRegistersX10 & instance)
{
  instance.process(*this);
}
void Server::onMaskWriteRegisterX16(MBServer::MaskWriteRegisterX16 & instance)
{
  instance.process(*this);
}
void Server::onReadWriteMultipleRegistersX17(MBServer::ReadWriteMultipleRegistersX17 & instance)
{
  instance.process(*this);
  
}
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////



//class ReadCoilsX01Interface
bool Server::vaidateReadCoilsX01( uint16_t coilFistAddress , uint16_t coilLastAddress )
{
  return validateBooleanAddress( coilFistAddress , coilLastAddress );
}
bool Server::readCoilX01( const ReadCoilsX01Interface::Data & data , bool & value ) 
{
  return readBoolean( data.address , value );  
}
//  class ReadDiscreteInputsX02Interface 
bool Server::validateReadDiscreteInputsX02( uint16_t inputFistAddress , uint16_t inputLastAddress )  
{
  return validateBooleanAddress( inputFistAddress , inputLastAddress );  
}
bool Server::readDiscreteInputX02( const ReadDiscreteInputsX02Interface::Data & data , bool & value )  
{
  return readBoolean( data.address , value );  
}
//  class ReadHoldingRegistersX03Interface
bool Server::validateReadHoldingRegistersX03( uint16_t registerFistAddress , uint16_t registerLastAddress )  
{
  return validateRegisterAddress( registerFistAddress ,  registerLastAddress );  
}
bool Server::readHoldingRegisterX03( const ReadHoldingRegistersX03Interface::Data & data , uint16_t & value )  
{
  return readRegister( data.address , value );
}  
//    class ReadInputRegistersX04Interface
bool Server::validateReadInputRegistersX04( uint16_t registerFistAddress , uint16_t registerLastAddress )  
{
  return validateRegisterAddress( registerFistAddress , registerLastAddress );  
}
bool Server::readInputRegisterX04( const ReadInputRegistersX04Interface::Data & data , uint16_t & value )   
{
  return readRegister( data.address , value );  
}
//    class WriteSingleCoilX05Interface
bool Server::validateWriteSingleCoilX05( uint16_t coilFistAddress )  
{
  return validateBooleanAddress(coilFistAddress);  
}
bool Server::writeSingleCoilX05( uint16_t coilAddress , bool value )  
{
  return writeBoolean( coilAddress , value );  
}
//    class WriteSingleRegisterX06Interface
bool Server::validateWriteSingleRegisterX06( uint16_t registerFistAddress )  
{
  return validateRegisterAddress( registerFistAddress );  
}
bool Server::writeSingleRegisterX06( uint16_t registerAddress , uint16_t value ) 
{
  return writeRegister(registerAddress,value);  
}
//    class WriteMultipleCoilsX0FInterface 
bool Server::validateWriteMultipleCoilsX0F( uint16_t coilFistAddress , uint16_t coilLastAddress )  
{
  return validateBooleanAddress( coilFistAddress , coilLastAddress );  
}
bool Server::writeMultipleCoilX0F( const WriteMultipleCoilsX0FInterface::Data & data , bool  value )  
{
  return writeBoolean(data.address , value);  
}
    
//    class WriteMultipleRegistersX10Interface
bool Server::validateWriteMultipleRegistersX10( uint16_t registerFistAddress , uint16_t registerLastAddress )  
{
  return validateRegisterAddress( registerFistAddress , registerLastAddress );  
}
bool Server::writeMultipleRegisterX10( const WriteMultipleRegistersX10Interface::Data & data , uint16_t  value )  
{
  return writeRegister( data.address , value );  
}
//    class MaskWriteRegisterX16Interface
bool Server::validateMaskWriteRegisterX16( uint16_t registerFistAddress )  
{
  return validateRegisterAddress( registerFistAddress );  
}
bool Server::writeMaskWriteRegisterX16( uint16_t registerAddress , uint16_t andMask , uint16_t orMask ) 
{
  uint16_t value;
  if( readRegister( registerAddress , value ) == false )
    return false;
  
  value =   calculateMaskWriteRegisterX16( value ,  andMask , orMask ); 
  
  if( writeRegister( registerAddress , value ) == false  )
    return false;
   
  return true;  
  
}
//    class ReadWriteMultipleRegistersX17Interface
bool Server::validateWriteMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress )   
{
  return validateRegisterAddress( registerFistAddress , registerLastAddress );  
}
bool Server::writeMultipleRegisterX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t  value ) 
{
  return writeRegister( data.address , value );  
}
bool Server::validateReadMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress ) 
{
  return validateRegisterAddress( registerFistAddress ,  registerLastAddress );  
}
bool Server::readMultipleRegistersX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t & value ) 
{
  return readRegister( data.address , value );  
}

bool Server::onUnknown( uint8_t deviceID , uint8_t functionCode )
{
   if( deviceID == 0 )
	   return false;

   if( functionCode != 0x11 )
   {
	   mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
	   return true;
   }

   MyCmdX11  instance(this);

   if( instance.validate() == false )
    return true;

   instance.process(*this);

   return true;
}


bool Server::onMycMDX11( MyCmdX11Interface::Action & action  )
{
   uint8_t i;

  for( i = 0; i < action.rxNumber ; i++ )
  {
	uint16_t value = 0;

	if( action.read(value) == false )
	 return false;

	if( value != i )
	 return false;
  }

  for( i = 0; i < action.rxNumber ; i++ )
  {
	if( action.write(i) == false )
	{
		return false;
	}

  }

  return true;
}

bool MyCmdX11::process( MyCmdX11Interface & instance )
{

    rxCount = 0;
    txCount = 0;


	if( instance.onMycMDX11( *this  ) == false )
	{
		server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
		return false;
	}

	if( (rxCount > rxNumber) || ( txCount > MyCmdX11Interface::Action::MAX_TX ) )
	{
		server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
		return false;
	}

	server->mbWritePacketData8( 0 , txCount  );
	return server->mbTxPrepare( (txCount*2) + 1 );


  return true;
}

bool MyCmdX11::validate()
{
	uint16_t size = server->mbGetPacketDataSize();

	  if( size < 1 ) {
	    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
	    return false;
	  }

	  server->mbReadPacketData8( 0 ,  rxNumber  );

	  if( rxNumber > MyCmdX11Interface::Action::MAX_RX )
	  {
		    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
		    return false;
	  }

	  if( size != ( rxNumber*2 + 1 )  )
	  {
		    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
		    return false;

	  }

  return true;
}

bool MyCmdX11::read( uint16_t & value  )
{

    if( rxCount >= rxNumber )
    {
    	return false;
    }


    server->mbReadPacketData16( (rxCount*2) + 1 ,  value  );

    rxCount++;

	return true;
}
bool MyCmdX11::write(  uint16_t value  )
{
    if( txCount >= MyCmdX11Interface::Action::MAX_TX )
    {
    	return false;
    }


    server->mbWritePacketData16( (txCount*2) + 1 ,  value  );

    txCount++;

	return true;
}

