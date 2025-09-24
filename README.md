# C++ Embedded modbus server
* (0x01) Read Coils
* (0x02) Read Discrete Inputs
* (0x03) Read Holding Registers
* (0x04) Read Input Registers
* (0x05) Write Single Coil
* (0x06) Write Single Register
* (0x0F) Write Multiple Coils
* (0x10) Write Multiple Registers
* (0x16) Mask Write Register
* (0x17) Read/Write Multiple Registers
* User

TCP, UDP, RtuOverTCP, RtuOverUDP Support

## Sample
[Board:NUCLEO-L476RG](https://www.st.com/en/evaluation-tools/nucleo-l476rg.html)
## Example
```c++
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
```
