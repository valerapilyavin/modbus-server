#ifndef __MBSERVER_HPP__
#define __MBSERVER_HPP__

#include <stdint.h>
#include "MBServerInterfaces.hpp"


/**
    1 - Little endian platform
    0 - Big endian platform
 */
#define MBServer_LITTLE_ENDIAN 1

/**
    @brief ModbusOverUDP,ModbusOverTCP support
    @note crcCalculation must InPacketProces
 */
#define MBServer_NET        0

/**
    @brief ModbusUDP,ModbusTCP support
    @note crcCalculation must InPacketProces
 */
#define MBServer_NET_MBAP   0




#define ReadCoilsX01_ENABLE 1   
#define ReadDiscreteInputsX02_ENABLE 1   
#define ReadHoldingRegistersX03_ENABLE 1   
#define ReadInputRegistersX04_ENABLE 1   
#define WriteSingleCoilX05_ENABLE 1   
#define WriteSingleRegisterX06_ENABLE 1   
#define WriteMultipleCoilsX0F_ENABLE 1   
#define WriteMultipleRegistersX10_ENABLE 1   
#define MaskWriteRegisterX16_ENABLE 1   
#define ReadWriteMultipleRegistersX17_ENABLE 1   




/**
@code{.cpp}

#include "MBServer.hpp"


class MyModbus : private MBServer ,
				 private ReadHoldingRegistersX03Interface
{
public:

	MyModbus() :  MBServer()
	{

	}

private:

    bool mbCheckDeviceID( uint8_t deviceID ) override
      {
           if( deviceID == 1 )
	          return true;

        return false;
      }


	void onReadHoldingRegistersX03(MBServer::ReadHoldingRegistersX03 & instance) override
	{
		instance.process(*this);
	}


	bool  validateReadHoldingRegistersX03( uint16_t registerFistAddress , uint16_t registerLastAddress ) override
	{
	   if( (registerFistAddress >= 1) && ( registerLastAddress <= 4 )  )
         return true;

	   return false;
	}

	bool readHoldingRegisterX03( const ReadHoldingRegistersX03Interface::Data & data , uint16_t & value ) override
	{
        value = data.index;
	    return true;
	}


};


@endcode
*/
class MBServer {
public:


static const uint16_t  MB_MAX_PACKET_SIZE  = 256;
static const uint8_t   MB_HEADER = 2;
static const uint8_t   MB_MIN_PACKET_SIZE = 4;
static const uint8_t   MB_MAX_PACKET_DATA_SIZE = (MB_MAX_PACKET_SIZE - MB_MIN_PACKET_SIZE);


#if MBServer_NET_MBAP == 0
static const uint8_t MBAP_OFFSET = 0;
#else
static const uint8_t MBAP_HEADER_SIZE = (3*2);
static const uint8_t MBAP_MB_MIN_PACKET_SIZE = MB_HEADER;
static const uint8_t MBAP_MB_MAX_PACKET_SIZE = (MB_MAX_PACKET_SIZE - 2);
static const uint16_t MBAP_MIN_PACKET_SIZE = MBAP_HEADER_SIZE + MBAP_MB_MIN_PACKET_SIZE;
static const uint16_t MBAP_MAX_PACKET_SIZE = MBAP_HEADER_SIZE + MBAP_MB_MAX_PACKET_SIZE;

static const uint8_t MBAP_OFFSET = MBAP_HEADER_SIZE;
#endif



/**
   Where to calculate the CRC of the receiving packet.
 */
enum class CrcCalculation : uint8_t {
	InByteReader,
	InFrameTimeout,
	InPacketProcess,
};

protected:


/**
    @note There is support for global address = 0
    @param crcCalculation where to calculate CRC
 */
MBServer( MBServer::CrcCalculation crcCalculation = MBServer::CrcCalculation::InPacketProcess ) : mbBitPacker( &buffer[2 + MBAP_OFFSET] , MB_MAX_PACKET_SIZE )
  {
    packetData = &buffer[2 + MBAP_OFFSET];
    this->crcCalculation = crcCalculation;
    mbRxPrepare();
  }

public:

///< Validate Function code
static const uint8_t ERROR_01_ILLEGAL_FUNCTION        = 0x01;

///< Validate Data address. The data address received in the query is not an allowable address for the server.
static const uint8_t ERROR_02_ILLEGAL_DATA_ADDRESS    = 0x02;

///< Validate Data value. A value contained in the query data field is not an allowable value for server.
static const uint8_t ERROR_03_ILLEGAL_DATA_VALUE      = 0x03;

///< Exec functuon. An unrecoverable error occurred while the server was attempting to perform the requested action.
static const uint8_t ERROR_04_SERVER_DEVICE_FAILURE   = 0x04;

///< Exec functuon. This response is returned to prevent a timeout error from occurring in the client.
static const uint8_t ERROR_05_ACKNOWLEDGE             = 0x05;

///< Exec functuon. The client should retransmit the message later when the server is free
static const uint8_t ERROR_06_SERVER_DEVICE_BUSY      = 0x06;
static const uint8_t ERROR_08_MEMORY_PARITY_ERROR     = 0x08;
static const uint8_t ERROR_0A_GATEWAY_PATH_UNAVAILABLE  = 0x0A;
static const uint8_t ERROR_0B_GATEWAY_TARGET_DEVICEFAILED_TO_RESPOND = 0x0B;

   /**
       @brief Check device address.
       @param deviceID Address of the received packet.
    */
   virtual bool mbCheckDeviceID( uint8_t deviceID ) = 0;


  /**
    @brief Get the readiness of the received packet for processing.

    @return true The packet has been received and is ready for processing.
   */
  bool mbGetRxReady()
  {
     return rxReady != 0;
  }

  /**
    @brief Get the event of readiness of the received packet for processing.

    @note The event will be reset after the call.

    @return true The packet has been received and is ready for processing.
   */
  bool mbGetRxReadyEvent()
  {
	  if( rxReady == 0 ) return false;
	  if( rxReadyEvent )
	  {   rxReadyEvent = 0;
		  return true;
	  }

	  return false;
  }

  /**
     @brief The method must be called when an interframe interval has occurred.

     @return true The packet has been received and is ready for processing.
   */
  bool mbRxEnd();

  /**
     @brief Put the received character into the receive buffer
     @param byte Received byte.
     @return true The interframe timer must be running.
     @return false The packet has been received and is being processed.
   */
  bool mbPutRxCharacter( uint8_t byte );


  /**
      @brief Get character from transmit buffer.
      @param [in] byte Byte to transmit.
      @return false Last character
   */
  bool mbGetTxCharacter( uint8_t & byte );

  /**
     @brief Start receiving the packet
   */
  void mbRxPrepare()
  {
    size = 0;
    index = 0;
    rxReady = 0;
    rxReadyEvent = 0;
    crcLo = 0xFF;
    crcHi = 0xFF;
  }

  /**
      @brief Get transmit buffer.

      @param [in] size Transmit buffer size.
      @return Transmit buffer.

   */
  uint8_t * mbGetTxBuffer( uint16_t & size  )
  {
     size = this->size;
     return &buffer[MBAP_OFFSET];
  }


  /**
      @brief Process received packet.
      @note If the device address is 0 only the write functions will be called.
      @return true The answer is ready, it needs to be sent.
      @return false No response packet start reception immediately.
   */
  bool mbProcess();

  /**
     @brief Get the function code of the received packet.
   */
  uint8_t mbGetPacketFunctionCode()
  {
	  return buffer[1+MBAP_OFFSET];
  }

  /**
     @brief Get the device address of the received packet.
   */
  uint8_t mbGetPacketDeviceAddress()
  {
	  return buffer[0+MBAP_OFFSET];
  }


#if MBServer_NET != 0

  /**
    @brief Put received data into the receive buffer

    @note Before calling the method call mbRxPrepare()
    @note If an error occurs you need to call mbRxPrepare()
    @note When the buffer is accepted you need to call mbRxEnd();
    @param buffer Accepted modbus packet
    @param bufferSize
    @return false Error
   */
  bool mbPutRxBuffer( uint8_t * buffer , uint16_t bufferSize  );

#endif



#if MBServer_NET_MBAP != 0

  uint16_t mbGetMBAPTransactionId(  );

  uint16_t mbGetMBAPProtocolId(   );

  uint16_t mbGetMBAPMessageLength(  );



  /**
    @brief Put received data into the receive buffer

    @note Before calling the method call mbRxPrepare()
    @note If an error occurs you need to call mbRxPrepare()
    @note call mbGetRxReady(),mbGetRxReadyEvent() to check the end of the reception
    @param buffer Received modbus packet with MBAP headers
    @param bufferSize
    @return -1 Error
    @return Size of received data
   */
  int16_t mbPutRxMBAPBuffer( uint8_t * buffer , uint16_t bufferSize);

  /**
      @brief Get transmit buffer.

      @note Call mbRxPrepare() to start the reception.

      @size Transmit buffer size.
      @return Transmit buffer.

   */
  uint8_t * mbGetTxMBAPBuffer( uint16_t & size  );

  /**
      @brief Process received packet.
      @note If the device address is 0 only the write functions will be called.
      @return true The answer is ready, it needs to be sent.
      @return false No response packet start reception immediately.
   */
  bool  mbMBAPProcess();


#endif




#if MBServer_NET_MBAP != 0

  void mbSetMBAPTransactionId( uint16_t word  );

  void mbSetMBAPProtocolId( uint16_t word  );

  void mbSetMBAPMessageLength( uint16_t word );



#endif


  /**
      @brief After calling the method, you can transmit the packet.

      @param packetDataSize Packet data size without deviceAddress,functionCode,crcLo,crcHi

   */
  bool mbTxPrepare( uint8_t packetDataSize );

  /**
     @brief After calling the method, you can transmit error answer.

     @param error Error code
   */
  void mbTxErrorPrepare( uint8_t error );

  /**
     @brief Get the size of the received packet without deviceAddress,functionCode,crcLo,crcHi
   */
  uint16_t mbGetPacketDataSize()
  {
     return size;
  }

  /**
     @brief Get packet data buffer.

     @return Packet buffer without deviceAddress,functionCode
   */
  uint8_t * mbGetPacketDataAddress(  )
  {
     return packetData;
  }




static const uint8_t MB_MAX_WORD_INDEX = 250;
static const uint8_t MB_MAX_BYTE_INDEX = 251;

  /**
       @brief  Methods for working with package data
       @param index 0 - byte after function code
   */
  ///@{
  bool mbReadPacketData8( uint16_t index , uint8_t & byte  );
  bool mbReadPacketData16( uint16_t index , uint16_t & word  );
  bool mbWritePacketData8( uint16_t index , uint8_t  byte  );
  bool mbWritePacketData16( uint16_t index , uint16_t  word  );
  ///@}

  class MBBitPacker{
  public:


	 MBBitPacker(uint8_t * buffer , uint16_t bufferSize)
    {
      setBuffer( buffer , bufferSize );
    }

    static uint16_t getBufferSize( uint16_t bitsNumber );

    void setBuffer( uint8_t * buffer , uint16_t bufferSize )
    {
      this->buffer = buffer;
      this->bufferSize = bufferSize;
    }

    void reset();
    bool putBit( uint16_t bitIndex , bool bitValue  );
    bool getBit( uint16_t bitIndex , bool & bitValue );
    uint16_t getBufferSize()
    {
       return bufferSize;
    }

  private:
    uint8_t * buffer;
    uint16_t   bufferSize;
    MBBitPacker() {}
  };

  MBBitPacker mbBitPacker;

protected:
  
  
#if ReadCoilsX01_ENABLE != 0
  class ReadCoilsX01
  {
    public:



      ReadCoilsX01( MBServer * server  )
      {
         this->server = server;
      }

     bool validate();


     bool process( ReadCoilsX01Interface & instance );

    private:
      
      bool build(  );      
      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;
      ReadCoilsX01() {}
  };
#endif
  
#if ReadDiscreteInputsX02_ENABLE != 0  
  class ReadDiscreteInputsX02
  {
   public:


      ReadDiscreteInputsX02( MBServer * server  )
      {
         this->server = server;
 

      }

      bool validate();




      bool process( ReadDiscreteInputsX02Interface & instance );

    private:

      bool build(  );
      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;

      ReadDiscreteInputsX02() {}

  };
#endif

#if ReadHoldingRegistersX03_ENABLE != 0  
  class ReadHoldingRegistersX03
  {
   public:


      ReadHoldingRegistersX03( MBServer * server  )
      {
         this->server = server;

      }

      bool validate();


      bool process( ReadHoldingRegistersX03Interface & instance );


    private:
      bool build(  );
      bool writeRegister( uint8_t registerIndex , uint16_t value );
      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;

      ReadHoldingRegistersX03() {}

  };
#endif

#if ReadInputRegistersX04_ENABLE != 0  
  class ReadInputRegistersX04
  {
   public:


      ReadInputRegistersX04( MBServer * server  )
      {
         this->server = server;

      }

      bool validate();


      bool process( ReadInputRegistersX04Interface & instance );

    private:
      bool writeRegister( uint8_t registerIndex , uint16_t value );
      bool build();

      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;

      ReadInputRegistersX04() {}

  };
#endif

#if WriteSingleCoilX05_ENABLE != 0  
  class WriteSingleCoilX05
  {
   public:


      WriteSingleCoilX05( MBServer * server  )
      {
         this->server = server;

      }

      bool validate();


      bool process( WriteSingleCoilX05Interface & instance );

    private:
      bool build();

      
      bool getCoil(  )
      {
        return (value) ? true : false;
      }

      MBServer * server;
      uint16_t address;
      uint16_t value;

      WriteSingleCoilX05() {}

  };
#endif

#if WriteSingleRegisterX06_ENABLE != 0  
  class WriteSingleRegisterX06
  {
   public:


      WriteSingleRegisterX06( MBServer * server  )
      {
         this->server = server;

      }

      bool validate();




      bool process( WriteSingleRegisterX06Interface & instance );

    private:

      bool build();

      MBServer * server;
      uint16_t address = 0;
      uint16_t value = 0;

      WriteSingleRegisterX06() {}

  };
#endif
  
#if  WriteMultipleCoilsX0F_ENABLE 
  class WriteMultipleCoilsX0F
  {
    public:



      WriteMultipleCoilsX0F( MBServer * server  )
      {
         this->server = server;
      }

     bool validate();

     bool process( WriteMultipleCoilsX0FInterface & instance );

    private:

      bool build();

      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;
      WriteMultipleCoilsX0F() {}
  };
#endif
#if WriteMultipleRegistersX10_ENABLE != 0  
  class WriteMultipleRegistersX10
  {
    public:



      WriteMultipleRegistersX10( MBServer * server  )
      {
         this->server = server;
      }

     bool validate();


     bool process( WriteMultipleRegistersX10Interface & instance );

    private:
     bool build();
     bool readRegister( uint8_t registerIndex , uint16_t & value );

      MBServer * server;
      uint16_t address = 0;
      uint16_t nAddress = 0;
      WriteMultipleRegistersX10() {}
  };
#endif

#if MaskWriteRegisterX16_ENABLE != 0  
   class MaskWriteRegisterX16
  {
   public:


      MaskWriteRegisterX16( MBServer * server  )
      {
         this->server = server;
      }

      bool validate();




       bool process( MaskWriteRegisterX16Interface & instance );

    private:
      bool build();

      MBServer * server;
      uint16_t address = 0;
      uint16_t and_ = 0;
      uint16_t or_ = 0;

      MaskWriteRegisterX16() {}

  };
#endif
#if ReadWriteMultipleRegistersX17_ENABLE != 0
  class ReadWriteMultipleRegistersX17
  {
    public:



      ReadWriteMultipleRegistersX17( MBServer * server  )
      {
         this->server = server;

      }

     bool validate();




     bool process( ReadWriteMultipleRegistersX17Interface & instance );

    private:
     bool build();

     bool readRegister( uint8_t registerIndex , uint16_t & value );
     bool writeRegister( uint8_t registerIndex , uint16_t  value );

      MBServer * server;
      uint16_t rdAddress;
      uint16_t rdNAddress;
      uint16_t wrAddress;
      uint16_t wrNAddress;

      ReadWriteMultipleRegistersX17() {}
  };
#endif
  
  
   
#if ReadCoilsX01_ENABLE != 0   
   virtual void onReadCoilsX01( MBServer::ReadCoilsX01 & instance );
#endif   
#if ReadDiscreteInputsX02_ENABLE != 0   
   virtual void onReadDiscreteInputsX02( MBServer::ReadDiscreteInputsX02 & instance);
#endif
#if ReadHoldingRegistersX03_ENABLE != 0   
   virtual void onReadHoldingRegistersX03(MBServer::ReadHoldingRegistersX03 & instance);
#endif   
#if ReadInputRegistersX04_ENABLE != 0   
   virtual void onReadInputRegistersX04(MBServer::ReadInputRegistersX04 & instance);
#endif
#if WriteSingleCoilX05_ENABLE != 0   
   virtual void onWriteSingleCoilX05(MBServer::WriteSingleCoilX05 & instance);
#endif
#if WriteSingleRegisterX06_ENABLE != 0   
   virtual void onWriteSingleRegisterX06(MBServer::WriteSingleRegisterX06 & instance);
#endif
#if WriteMultipleCoilsX0F_ENABLE != 0   
   virtual void onWriteMultipleCoilsX0F(MBServer::WriteMultipleCoilsX0F & instance);
#endif   
#if WriteMultipleRegistersX10_ENABLE != 0   
   virtual void onWriteMultipleRegistersX10(MBServer::WriteMultipleRegistersX10 & instance);
#endif   
#if MaskWriteRegisterX16_ENABLE != 0   
   virtual void onMaskWriteRegisterX16(MBServer::MaskWriteRegisterX16 & instance);
#endif
#if ReadWriteMultipleRegistersX17_ENABLE != 0   
   virtual void onReadWriteMultipleRegistersX17(MBServer::ReadWriteMultipleRegistersX17 & instance);
#endif   


   
#ifndef MBServer_LITTLE_ENDIAN
#error "Define MBServer_LITTLE_ENDIAN"
#endif   
#ifndef MBServer_NET
#error "Define MBServer_NET"
#endif   
#ifndef MBServer_NET_MBAP
#error "Define MBServer_NET_MBAP"
#endif   
#ifndef ReadCoilsX01_ENABLE   
#error "Define ReadCoilsX01_ENABLE"
#endif   
#ifndef ReadDiscreteInputsX02_ENABLE   
#error "Define ReadDiscreteInputsX02_ENABLE"   
#endif
#ifndef ReadHoldingRegistersX03_ENABLE   
#error "Define ReadHoldingRegistersX03_ENABLE"   
#endif   
#ifndef ReadInputRegistersX04_ENABLE   
#error "Define ReadInputRegistersX04_ENABLE"   
#endif
#ifndef WriteSingleCoilX05_ENABLE    
#error "Define WriteSingleCoilX05_ENABLE"   
#endif
#ifndef WriteSingleRegisterX06_ENABLE   
#error "Define WriteSingleRegisterX06_ENABLE"   
#endif
#ifndef WriteMultipleCoilsX0F_ENABLE   
#error "Define WriteMultipleCoilsX0F_ENABLE"   
#endif   
#ifndef WriteMultipleRegistersX10_ENABLE   
#error "Define WriteMultipleRegistersX10_ENABLE"   
#endif   
#ifndef MaskWriteRegisterX16_ENABLE   
#error "Define MaskWriteRegisterX16_ENABLE"   
#endif
#ifndef ReadWriteMultipleRegistersX17_ENABLE   
#error "Define ReadWriteMultipleRegistersX17_ENABLE"   
#endif   


   
   
   /**
       @brief Unrecognized command.

       @return true The answer is ready, it needs to be sent.
       @return false No response packet start reception immediately.
    */
   virtual bool onUnknown( uint8_t deviceID , uint8_t functionCode );





private:

bool process( bool MBAP );

uint8_t * packetData;
volatile uint16_t index;
volatile uint16_t size;
volatile uint8_t  crcLo;
volatile uint8_t  crcHi;
volatile uint8_t  rxReady;
volatile uint8_t  rxReadyEvent;
volatile CrcCalculation crcCalculation;


#if MBServer_NET_MBAP == 0
uint8_t  buffer[MB_MAX_PACKET_SIZE];
#else
uint8_t  buffer[MBAP_MAX_PACKET_SIZE];
#endif


void calculateCrc( uint8_t len  );
void calculateCrcByte(  uint8_t byte  );




};//class MBServer









#endif //__MBSERVER_HPP__
