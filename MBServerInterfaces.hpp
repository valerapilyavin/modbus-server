#ifndef __MBSERVER_INTERFACES_HPP__
#define __MBSERVER_INTERFACES_HPP__
/**
   FistAddress,LastAddress :  The range of addresses of the received packet.
   address : Current range address.
   index : Range address index.
   RETURN: false The address or data is incorrect, a packet to transmit the error will be prepared.
*/


  class ReadCoilsX01Interface {
  public:
    
   virtual bool vaidateReadCoilsX01( uint16_t coilFistAddress , uint16_t coilLastAddress ) = 0;
    
   struct Data {
	   uint16_t fistAddress;
	   uint16_t lastAddress;
	   uint16_t address;
	   uint16_t index;
   };

    
    virtual bool readCoilX01( const ReadCoilsX01Interface::Data & data , bool & value ) = 0;
    
  };
  
  class ReadDiscreteInputsX02Interface {
  public:
    
    virtual bool validateReadDiscreteInputsX02( uint16_t inputFistAddress , uint16_t inputLastAddress ) = 0;
    
    struct Data {
    	uint16_t fistAddress;
        uint16_t lastAddress;
        uint16_t address;
	uint16_t index;
    };
    
    virtual bool readDiscreteInputX02( const ReadDiscreteInputsX02Interface::Data & data , bool & value ) = 0;
    
  };
  
  
  class ReadHoldingRegistersX03Interface {
  public:
    
    virtual bool validateReadHoldingRegistersX03( uint16_t registerFistAddress , uint16_t registerLastAddress ) = 0;
    
    struct Data {
    	uint16_t fistAddress;
	uint16_t lastAddress;
	uint16_t address;
	uint16_t index;

    };
    
    virtual bool readHoldingRegisterX03( const ReadHoldingRegistersX03Interface::Data & data , uint16_t & value ) = 0;
    
  };
  
  
    class ReadInputRegistersX04Interface {
    public:
      
      
       virtual bool validateReadInputRegistersX04( uint16_t registerFistAddress , uint16_t registerLastAddress ) = 0;
    
       struct Data {
    	   uint16_t fistAddress;
	   uint16_t lastAddress;
	   uint16_t address;
	   uint16_t index;
       };


       virtual bool readInputRegisterX04( const ReadInputRegistersX04Interface::Data & data , uint16_t & value ) = 0;
      
    
    };
     
    class WriteSingleCoilX05Interface {
    public:
    
      virtual bool validateWriteSingleCoilX05( uint16_t coilFistAddress ) = 0;
      
      virtual bool writeSingleCoilX05( uint16_t coilAddress , bool value ) = 0;
      
      
    };  
  
    
    class WriteSingleRegisterX06Interface {
    public:
      
      virtual bool validateWriteSingleRegisterX06( uint16_t registerFistAddress ) = 0;
      
      virtual bool writeSingleRegisterX06( uint16_t registerAddress , uint16_t value ) = 0;
      
    };
    
    
    class WriteMultipleCoilsX0FInterface { 
    public:
      
       virtual bool validateWriteMultipleCoilsX0F( uint16_t coilFistAddress , uint16_t coilLastAddress ) = 0;
       
       struct Data {
    	   uint16_t fistAddress;
		   uint16_t lastAddress;
		   uint16_t address;
		   uint16_t index;
       };
    
       virtual bool writeMultipleCoilX0F( const WriteMultipleCoilsX0FInterface::Data & data , bool  value ) = 0;
      
    };
    
    class WriteMultipleRegistersX10Interface {
    public:
       
      virtual bool validateWriteMultipleRegistersX10( uint16_t registerFistAddress , uint16_t registerLastAddress ) = 0;
        
      struct Data {
    	  uint16_t fistAddress;
		  uint16_t lastAddress;
		  uint16_t address;
		  uint16_t index;
      };
        
      virtual bool writeMultipleRegisterX10( const WriteMultipleRegistersX10Interface::Data & data , uint16_t  value ) = 0;
              
    };
    
  
    class MaskWriteRegisterX16Interface {
    public:
       virtual bool validateMaskWriteRegisterX16( uint16_t registerFistAddress ) = 0;
       
       uint16_t calculateMaskWriteRegisterX16( uint16_t value ,  uint16_t andMask , uint16_t orMask )
       {   
          return  (value & andMask) | (  orMask & ( ~andMask )  );
       }
       
       virtual bool writeMaskWriteRegisterX16( uint16_t registerAddress , uint16_t andMask , uint16_t orMask ) = 0;

    };
    
   
    class ReadWriteMultipleRegistersX17Interface {
    public:
      
      virtual bool validateWriteMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress ) = 0;

      struct Data {
    	  uint16_t fistAddress;
		  uint16_t lastAddress;
		  uint16_t address;
		  uint16_t  index;
      };
        
      virtual bool writeMultipleRegisterX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t  value ) = 0;
      
      virtual bool validateReadMultipleRegistersX17( uint16_t registerFistAddress , uint16_t registerLastAddress ) = 0;
    
      virtual bool readMultipleRegistersX17( const ReadWriteMultipleRegistersX17Interface::Data & data , uint16_t & value ) = 0;
 
      
    };


#endif //__MBSERVER_INTERFACES_HPP__
