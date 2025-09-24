#ifndef __SERVER_HPP__
#define __SERVER_HPP__

#include "../../MBServer.hpp"


#define MB_ALL_REGISTER 0

#define MB_DMA_TX  1

  /*
   * Custom cmd
   */
  class MyCmdX11Interface {
  public:


   struct Action {
	   uint8_t rxNumber;
	      static const uint8_t MAX_RX = 125;
	      static const uint8_t MAX_TX = 125;
	      virtual bool read(  uint16_t & value  ) = 0;
	      virtual bool write(  uint16_t value  ) = 0;
   };


    virtual bool onMycMDX11( MyCmdX11Interface::Action & action  ) = 0;

  };

  /*
     RX:
     [8]  functionCode = 0x11
     [8]  items Number
     [16] item[0]
     .........

     TX:
     [8]  functionCode = 0x11
     [8]  items Number
     [16] item[0]
     .........

   */
  class MyCmdX11 : private  MyCmdX11Interface::Action
  {
  public:
	  MyCmdX11( MBServer * server )
		{
		  rxNumber = 0;
		  this->server = server;
		}

	  bool process( MyCmdX11Interface & instance );
	  bool validate();
   private:
	  MBServer * server;
      bool read( uint16_t & value  ) override;
      bool write( uint16_t value  ) override;
      uint8_t rxCount;
      uint8_t txCount;
	  MyCmdX11(  ) {}

  };


/*
 * Too many checks !!!
 */
class Server : public MBServer, 
  private ReadCoilsX01Interface, 
  private ReadDiscreteInputsX02Interface, 
  private ReadHoldingRegistersX03Interface,
  private ReadInputRegistersX04Interface,
  private WriteSingleCoilX05Interface,
  private WriteSingleRegisterX06Interface,
  private WriteMultipleCoilsX0FInterface, 
  private WriteMultipleRegistersX10Interface,
  private MaskWriteRegisterX16Interface,
  private ReadWriteMultipleRegistersX17Interface,
  private MyCmdX11Interface
{
public:

#if MB_ALL_REGISTER == 0  
static const uint16_t MB_REGISTER_ADDRESS = 0x0001;
static const uint8_t  MB_REGISTER_NUMBER  = 2;

static const uint16_t MB_BITS_ADDRESS = 0x0001;
static const uint8_t  MB_BITS_NUMBER   =   3;
#endif  
  

void static initialize();

static Server & instance() {
	static Server server;
	return server;
}

void run();

bool mbCheckDeviceID( uint8_t deviceID ) override;

static bool onModbusRxByteHandler(uint8_t byte);
static bool onModbusTimeoutHadler();
static bool onModbusTxByteHandler( uint8_t & byte );
static void onModbusTxEndHandler();



    Server( ) : MBServer( MBServer::CrcCalculation::InPacketProcess )
    {
#if  MB_ALL_REGISTER == 0     
       for( uint16_t i = 0; i < MB_REGISTER_NUMBER ; i++ )
       {
         registers[i] = 0;
       }

       for( uint16_t i = 0; i < MB_BITS_NUMBER ; i++ )
       {
         booleans[i] = false;
       }
#endif
    }
    



   bool validateRegisterAddress( uint16_t start )
   {
#if MB_ALL_REGISTER == 0     
      if( (start >= MB_REGISTER_ADDRESS) && ( start < (MB_REGISTER_ADDRESS + MB_REGISTER_NUMBER)  ) )
      { 
        return true;
      }
      else if(  start == 0xFFFF  )
      {
        return true;
      }
      return false;
#else 
      return true;  
#endif      
   }
    
   bool validateRegisterAddress( uint16_t start , uint16_t end )
    {
#if MB_ALL_REGISTER == 0      
      if( validateRegisterAddress( start ) && validateRegisterAddress( end )  )
        return true;
      
      return false;
#else 
     return true;   
#endif      
    }
    
    bool validateBooleanAddress( uint16_t start  )
    {
#if MB_ALL_REGISTER == 0
      if( (start >= MB_BITS_ADDRESS) && ( start < (MB_BITS_ADDRESS + MB_BITS_NUMBER)  ) )
      { 
        return true;
      }
      else if( start == 0xFFFF )
      {
        return true;
      }
      
      return false;
#else
    return true;
#endif      
      
    }
    
    
    bool validateBooleanAddress( uint16_t start , uint16_t end )
    {
#if MB_ALL_REGISTER == 0      
      if( validateBooleanAddress( start  ) && validateBooleanAddress( end ) )
        return true;
      
      return false;
#else
     return true;
#endif      
    }
 
    bool writeRegister( uint16_t addr , uint16_t value )
    {
#if MB_ALL_REGISTER == 0      
       if( validateRegisterAddress(addr) == false )
         return false;
      
       if( addr != 0xFFFF  )
       {
          uint16_t index =   addr - MB_REGISTER_ADDRESS;
          if( index >= MB_REGISTER_NUMBER ) return false;
          registers[index] = value;
      
       } 
       else {
             lastRegister = value;   
       }
       
       return true;
#else 
       return true;  
#endif       
    }
    
    bool readRegister( uint16_t addr , uint16_t & value )
    {
#if MB_ALL_REGISTER == 0      
       if( validateRegisterAddress(addr) == false )
         return false;
      
       if( addr != 0xFFFF  )
       {
          uint16_t index =   addr - MB_REGISTER_ADDRESS;
          if( index >= MB_REGISTER_NUMBER ) return false;
          value = registers[index];
          return true;
       }else {
                 value = lastRegister;
       }
       
       return true;
#else 
      value = addr;
      return true;
#endif       
       
    }
    
    bool writeBoolean( uint16_t addr , bool value )
    {
#if MB_ALL_REGISTER == 0      
      
       if( validateBooleanAddress(addr) == false )
         return false;
      
       if( addr != 0xFFFF )
       {
          uint16_t index =  addr - MB_BITS_ADDRESS;
          if( index >= MB_BITS_NUMBER ) return false;
          booleans[index] = value;
       }
       else {
              lastDiscrete = value;
       }
          
       return true;
#else 
      return true;  
#endif       
    }
    
    bool readBoolean( uint16_t addr , bool & value )
    {
#if MB_ALL_REGISTER == 0      
      
       if( validateBooleanAddress(addr) == false )
         return false;
      
       if( addr != 0xFFFF )
       {
          uint16_t index =   addr - MB_BITS_ADDRESS;
          if( index >= MB_BITS_NUMBER ) return false;
          value = booleans[index];
       }
       else {
               lastDiscrete = value;
       }
       return true;
#else 
       if( addr & 1 ) { value = true; }
       else { value = false; }
        
       return true;  
#endif       

    }
    
    
    
   void onReadCoilsX01( MBServer::ReadCoilsX01 & instance ) override;
   void onReadDiscreteInputsX02( MBServer::ReadDiscreteInputsX02 & instance) override;
   void onReadHoldingRegistersX03(MBServer::ReadHoldingRegistersX03 & instance) override;
   void onReadInputRegistersX04(MBServer::ReadInputRegistersX04 & instance) override;
   void onWriteSingleCoilX05(MBServer::WriteSingleCoilX05 & instance) override;
   void onWriteSingleRegisterX06(MBServer::WriteSingleRegisterX06 & instance) override;
   void onWriteMultipleCoilsX0F(MBServer::WriteMultipleCoilsX0F & instance) override;
   void onWriteMultipleRegistersX10(MBServer::WriteMultipleRegistersX10 & instance) override;
   void onMaskWriteRegisterX16(MBServer::MaskWriteRegisterX16 & instance) override;
   void onReadWriteMultipleRegistersX17(MBServer::ReadWriteMultipleRegistersX17 & instance) override;
   bool onUnknown( uint8_t deviceID, uint8_t functionCode ) override;
   bool onMycMDX11( MyCmdX11Interface::Action & action  ) override;
    
////////////////
//class ReadCoilsX01Interface
    virtual bool vaidateReadCoilsX01( uint16_t coilFistAddress , uint16_t coilLastAddress )  override;
    virtual bool readCoilX01( const ReadCoilsX01Interface::Data & data , bool & value )  override;
    
//  class ReadDiscreteInputsX02Interface 
    virtual bool validateReadDiscreteInputsX02( uint16_t inputFistAddress , uint16_t inputLastAddress )  override;
    virtual bool readDiscreteInputX02( const ReadDiscreteInputsX02Interface::Data & data , bool & value )  override;
   
//  class ReadHoldingRegistersX03Interface
    virtual bool validateReadHoldingRegistersX03( uint16_t registerFistAddress , uint16_t registerLastAddress )  override;
    virtual bool readHoldingRegisterX03( const ReadHoldingRegistersX03Interface::Data & data , uint16_t & value )  override;
  
//    class ReadInputRegistersX04Interface
       virtual bool validateReadInputRegistersX04( uint16_t registerFistAddress , uint16_t registerLastAddress )  override;
       virtual bool readInputRegisterX04( const ReadInputRegistersX04Interface::Data & data , uint16_t & value )  override; 
     
//    class WriteSingleCoilX05Interface
      virtual bool validateWriteSingleCoilX05( uint16_t coilFistAddress )  override;
      virtual bool writeSingleCoilX05( uint16_t coilAddress , bool value )  override;
    
//    class WriteSingleRegisterX06Interface
      virtual bool validateWriteSingleRegisterX06( uint16_t registerFistAddress )  override;
      virtual bool writeSingleRegisterX06( uint16_t registerAddress , uint16_t value )  override;
      
//    class WriteMultipleCoilsX0FInterface 
       virtual bool validateWriteMultipleCoilsX0F( uint16_t coilFistAddress , uint16_t coilLastAddress )  override;
       virtual bool writeMultipleCoilX0F( const WriteMultipleCoilsX0FInterface::Data & data , bool  value )  override;
      
    
//    class WriteMultipleRegistersX10Interface
      virtual bool validateWriteMultipleRegistersX10( uint16_t registerFistAddress , uint16_t registerLastAddress )  override;
      virtual bool writeMultipleRegisterX10( const WriteMultipleRegistersX10Interface::Data & data , uint16_t  value )  override;
              
//    class MaskWriteRegisterX16Interface
       virtual bool validateMaskWriteRegisterX16( uint16_t registerFistAddress )  override;
       virtual bool writeMaskWriteRegisterX16( uint16_t registerAddress , uint16_t andMask , uint16_t orMask )  override;
   
//    class ReadWriteMultipleRegistersX17Interface
      virtual bool validateWriteMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress )  override;        
      virtual bool writeMultipleRegisterX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t  value )  override;
      virtual bool validateReadMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress )  override;
      virtual bool readMultipleRegistersX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t & value )  override;
 
      
   
   
   
   
private:

#if MB_ALL_REGISTER == 0  
uint16_t registers[MB_REGISTER_NUMBER];
bool     booleans[MB_BITS_NUMBER]; 
uint16_t lastRegister = 0;
bool     lastDiscrete = false;
#endif  

  
};





#endif //__SERVER_HPP__


