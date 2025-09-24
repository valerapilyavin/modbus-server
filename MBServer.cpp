#include "MBServer.hpp"




bool MBServer::mbRxEnd()
{
   if( rxReady  ) return false;

   if( (index > MB_MAX_PACKET_SIZE) || ( index < MB_MIN_PACKET_SIZE ) )
   {
     mbRxPrepare();
     return false;
   }

   uint8_t addr = buffer[0 + MBAP_OFFSET];

   if( mbCheckDeviceID(addr) == false )
   {
       	     mbRxPrepare();
        	 return false;
   }



   if( crcCalculation == CrcCalculation::InByteReader  )
   {
	   if( (crcLo != 0) || ( (crcHi != 0) ) )
	   {
	     mbRxPrepare();
	     return false;
	   }

   }
   else if(  crcCalculation == CrcCalculation::InFrameTimeout  )
   {
	   calculateCrc( index );

	   if( (crcLo != 0) || ( (crcHi != 0) ) )
	   {
	     mbRxPrepare();
	     return false;

	   }

   }



   size = index - 4;

   rxReadyEvent = 1;
   rxReady = 1;

   return true;

}


bool MBServer::mbPutRxCharacter( uint8_t byte )
{
   if( rxReady  ) return false;

   if(  index >= MB_MAX_PACKET_SIZE  ) return true;


   buffer[index+MBAP_OFFSET] = byte;

   if( crcCalculation == CrcCalculation::InByteReader  )
   {
	   calculateCrcByte( byte  );
   }

   index++;

   return true;
}

void MBServer::mbTxErrorPrepare( uint8_t error )
{

  buffer[1+ MBAP_OFFSET] |= 0x80;
  buffer[2+ MBAP_OFFSET] = error;
  calculateCrc( 3 );
  buffer[3+ MBAP_OFFSET] = crcLo;
  buffer[4+ MBAP_OFFSET] = crcHi;
  size = 5;
  index = 0;


}


bool MBServer::mbTxPrepare( uint8_t packetDataSize )
{

  if( packetDataSize > (MB_MAX_PACKET_DATA_SIZE) )
  {
    mbTxErrorPrepare( MBServer::ERROR_04_SERVER_DEVICE_FAILURE );
    return false;
  }

  uint8_t len = packetDataSize + MB_HEADER;

  calculateCrc( len );

  buffer[len + MBAP_OFFSET] = crcLo;
  buffer[len+1 + MBAP_OFFSET] = crcHi;

  size = packetDataSize + MB_MIN_PACKET_SIZE;
  index = 0;

 return  true;
}


bool MBServer::mbGetTxCharacter( uint8_t & byte )
{


  byte = 0;

  if( rxReady == 0 ) return false;

  if( index >= size  ) return false;

  byte = buffer[index + MBAP_OFFSET];

  index++;

  if( index >= size )
   return false;


 return true;
}


#if MBServer_NET != 0


bool MBServer::mbPutRxBuffer( uint8_t * buffer , uint16_t bufferSize   )
{

	   if( rxReady  ) return false;

	   if(  index >= MB_MAX_PACKET_SIZE  ) return false;


	   if( bufferSize >  (MB_MAX_PACKET_SIZE - index) )
		   return false;

	   while(bufferSize)
	   {
		   this->buffer[index + MBAP_OFFSET] = *buffer;
		   index++;
		   buffer++;
		   bufferSize--;
	   }



	   return true;

}

#endif

#if MBServer_NET_MBAP != 0

uint16_t MBServer::mbGetMBAPTransactionId(  )
{
     uint16_t word;
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	 ptr[0] = buffer[0];
	 ptr[1] = buffer[0+1];
	#else
	    ptr[1] = buffer[0];
	    ptr[0] = buffer[0+1];
	#endif

	return word;
}

uint16_t MBServer::mbGetMBAPProtocolId(   )
{
    uint16_t word;
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	 ptr[0] = buffer[2];
	 ptr[1] = buffer[2+1];
	#else
	    ptr[1] = buffer[2];
	    ptr[0] = buffer[2+1];
	#endif

	return word;

}

uint16_t MBServer::mbGetMBAPMessageLength(  )
{
    uint16_t word;
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	 ptr[0] = buffer[4];
	 ptr[1] = buffer[4+1];
	#else
	    ptr[1] = buffer[4];
	    ptr[0] = buffer[4+1];
	#endif

	return word;

}
void MBServer::mbSetMBAPTransactionId( uint16_t word  )
{
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	    buffer[0] = ptr[0];
	    buffer[0+1] = ptr[1];
	#else
	    buffer[0] = ptr[1];
	    buffer[0+1] = ptr[0];
	#endif

}
void MBServer::mbSetMBAPProtocolId( uint16_t word  )
{
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	    buffer[2] = ptr[0];
	    buffer[2+1] = ptr[1];
	#else
	    buffer[2] = ptr[1];
	    buffer[2+1] = ptr[0];
	#endif

}

void MBServer::mbSetMBAPMessageLength( uint16_t word )
{
	 uint8_t * ptr = (uint8_t*)&word;

	#if MBServer_LITTLE_ENDIAN == 0
	    buffer[4] = ptr[0];
	    buffer[4+1] = ptr[1];
	#else
	    buffer[4] = ptr[1];
	    buffer[4+1] = ptr[0];
	#endif

}

int16_t MBServer::mbPutRxMBAPBuffer( uint8_t * buffer , uint16_t bufferSize)
{
	   if( rxReady  ) return false;

	   if(  index >= MBAP_MAX_PACKET_SIZE  ) return false;

	   int16_t rc = 0;

	   if( index < MBAP_HEADER_SIZE )
	   {
		   uint16_t headerRest = MBAP_HEADER_SIZE - index;

		  if( bufferSize < headerRest )
		  {
			      while( bufferSize )
			      {
			    	  this->buffer[index] = *buffer;
			    	  index++;
			    	  buffer++;
			    	  rc++;
			    	  bufferSize--;
			      }

			  return rc;
		  }else {
			      bufferSize = bufferSize - headerRest;

			      while( headerRest )
			      {
			    	  this->buffer[index] = *buffer;
			    	  headerRest--;
			    	  index++;
			    	  buffer++;
			    	  rc++;
			      }

			      if(  mbGetMBAPProtocolId() != 0 )
			      {
			    	index = MBAP_MAX_PACKET_SIZE;
			    	return -1;
			      }

			      size = mbGetMBAPMessageLength();

                  if( size >  MBAP_MB_MAX_PACKET_SIZE )
                  {
                	index = MBAP_MAX_PACKET_SIZE;
                    return -1;
                  }

                  if( size <  MBAP_MB_MIN_PACKET_SIZE )
                  {
                	 index = MBAP_MAX_PACKET_SIZE;
                	 return -1;
                  }

		  }

	   }


       if( bufferSize )
       {

          if(  bufferSize >= size  )
          {
		      while( size )
		      {
		    	  this->buffer[index] = *buffer;
		    	  size--;
		    	  index++;
		    	  buffer++;
		    	  rc++;
		      }

		      size =  mbGetMBAPMessageLength() - MBAP_MB_MIN_PACKET_SIZE;
		      rxReadyEvent = 1;
		      rxReady = 1;

          }
          else {

        	  while( bufferSize )
		      {
		    	  this->buffer[index] = *buffer;
		    	  size--;
		    	  index++;
		    	  buffer++;
		    	  bufferSize--;
		    	  rc++;
		      }


          }


       }



	   return rc;

}

uint8_t * MBServer::mbGetTxMBAPBuffer( uint16_t & size  )
{
   mbSetMBAPMessageLength( this->size + MB_HEADER );
   size = this->size + MB_HEADER + MBAP_HEADER_SIZE;
   return buffer;
}


bool MBServer::mbMBAPProcess()
{
   return process(true);
}

#endif


bool MBServer::mbReadPacketData8( uint16_t index , uint8_t & byte  )
{
  if( index > MB_MAX_BYTE_INDEX ) {
    byte = 0;
    return false;
  }

  byte = packetData[index];


  return true;
}
bool MBServer::mbReadPacketData16( uint16_t index , uint16_t & word  )
{

  if( index > MB_MAX_WORD_INDEX ) { 
     word = 0; 
     return false;
  }
  
  uint8_t * ptr = (uint8_t*)&word;

#if MBServer_LITTLE_ENDIAN == 0
     ptr[0] = packetData[index];
     ptr[1] = packetData[index+1];
#else
     ptr[1] = packetData[index];
     ptr[0] = packetData[index+1];

#endif

  return true;
}
bool MBServer::mbWritePacketData8( uint16_t index , uint8_t  byte  )
{
  if( index > MB_MAX_BYTE_INDEX ) return false;

  packetData[index] = byte;

  return true;
}
bool MBServer::mbWritePacketData16( uint16_t index , uint16_t  word  )
{

  if( index > MB_MAX_WORD_INDEX ) return false;


  uint8_t * ptr = (uint8_t*)&word;

#if MBServer_LITTLE_ENDIAN == 0
    packetData[index] = ptr[0];
    packetData[index+1] = ptr[1];
#else
     packetData[index] = ptr[1];
     packetData[index+1] = ptr[0];
#endif

   return true;
}


void MBServer::MBBitPacker::reset()
{
  for( uint8_t i = 0; i < bufferSize ; i++ )
  {
    buffer[i] = 0;
  }

}

bool MBServer::MBBitPacker::putBit( uint16_t bitIndex , bool bitValue  )
{
  uint8_t  bitPos = bitIndex % 8;
  uint16_t byteIndex = bitIndex / 8;

  if( byteIndex >= bufferSize ) return false;

  if( bitValue  )
  {
     buffer[byteIndex] |=  1 << bitPos;
  }
  else {
     buffer[byteIndex] &=  ~(1 << bitPos);
  }


  return true;
}

bool MBServer::MBBitPacker::getBit( uint16_t bitIndex , bool & bitValue )
{
  uint8_t  bitPos = bitIndex % 8;
  uint16_t byteIndex = bitIndex / 8;

  bitValue = false;

  if( byteIndex >= bufferSize ) return false;


  if( buffer[byteIndex] & (1 << bitPos)  ) bitValue = true;

  return true;
}

uint16_t MBServer::MBBitPacker::getBufferSize( uint16_t bitsNumber )
{
  if( bitsNumber == 0 ) return 1;

  return ((bitsNumber - 1) / 8) + 1;
}

/* Table of CRC values for high–order byte */
static const unsigned char auchCRCHi[] = {
0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01,
0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81,
0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01,
0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01,
0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01,
0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81,
0x40
};


/* Table of CRC values for low–order byte */
static char auchCRCLo[] = {
0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06, 0x07, 0xC7, 0x05, 0xC5, 0xC4,
0x04, 0xCC, 0x0C, 0x0D, 0xCD, 0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09,
0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A, 0x1E, 0xDE, 0xDF, 0x1F, 0xDD,
0x1D, 0x1C, 0xDC, 0x14, 0xD4, 0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3, 0xF2, 0x32, 0x36, 0xF6, 0xF7,
0x37, 0xF5, 0x35, 0x34, 0xF4, 0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29, 0xEB, 0x2B, 0x2A, 0xEA, 0xEE,
0x2E, 0x2F, 0xEF, 0x2D, 0xED, 0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60, 0x61, 0xA1, 0x63, 0xA3, 0xA2,
0x62, 0x66, 0xA6, 0xA7, 0x67, 0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F,
0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68, 0x78, 0xB8, 0xB9, 0x79, 0xBB,
0x7B, 0x7A, 0xBA, 0xBE, 0x7E, 0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71, 0x70, 0xB0, 0x50, 0x90, 0x91,
0x51, 0x93, 0x53, 0x52, 0x92, 0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C,
0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B, 0x99, 0x59, 0x58, 0x98, 0x88,
0x48, 0x49, 0x89, 0x4B, 0x8B, 0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42, 0x43, 0x83, 0x41, 0x81, 0x80,
0x40
};

void MBServer::calculateCrc(  uint8_t len  )
{
  unsigned char i;
  unsigned char * buf = buffer + MBAP_OFFSET;

  crcLo = 0xFF;
  crcHi = 0xFF;

  while (len--)
  {
    i = crcLo ^ *buf++ ;
    crcLo = crcHi ^ auchCRCHi[i] ;
    crcHi = auchCRCLo[i] ;
  }


}

void MBServer::calculateCrcByte(  uint8_t byte  )
{
	unsigned char i  = crcLo ^ byte ;
    crcLo = crcHi ^ auchCRCHi[i] ;
    crcHi = auchCRCLo[i] ;
}




///////////////////////////////////////////////////////
//  MBServer::ReadCoilsX01
///////////////////////////////////////////////////////

#if ReadCoilsX01_ENABLE != 0
bool MBServer::ReadCoilsX01::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 2 ,  nAddress  );
  
  if( nAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false; 
  }
  
   server->mbReadPacketData16( 0 ,  address  );
  
  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x7D0) || (lastAddress > 0xFFFF)  ) {

    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false; 

  }

  server->mbBitPacker.setBuffer( server->mbGetPacketDataAddress(  ) + 1 , MBServer::MBBitPacker::getBufferSize(nAddress) );



  return true;
}

 

bool MBServer::ReadCoilsX01::build(   )
{
  uint8_t bufferSize =  MBServer::MBBitPacker::getBufferSize(nAddress);

 
  server->mbWritePacketData8( 0 ,  bufferSize  );
  return server->mbTxPrepare( bufferSize + 1 );
}



bool MBServer::ReadCoilsX01::process( ReadCoilsX01Interface & instance )
{


	   ReadCoilsX01Interface::Data data;

	   data.fistAddress = address;
	   data.lastAddress = address + (nAddress - 1);



   if( instance.vaidateReadCoilsX01( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   bool value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {
     value = false;

     data.address = address + i;
     data.index = i;

     if( instance.readCoilX01( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

     
     if( server->mbBitPacker.putBit( i , value  ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   }

   

   return build(  );
}
#endif //ReadCoilsX01_ENABLE

///////////////////////////////////////////////////////
//  MBServer::ReadDiscreteInputsX02
///////////////////////////////////////////////////////

#if ReadDiscreteInputsX02_ENABLE != 0
bool MBServer::ReadDiscreteInputsX02::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 2 ,  nAddress  );
  
  if( nAddress == 0  )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }
  
   server->mbReadPacketData16( 0 ,  address  );
  
  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x7D0) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  server->mbBitPacker.setBuffer( server->mbGetPacketDataAddress(  ) + 1 , MBServer::MBBitPacker::getBufferSize(nAddress) );

  return true;
}


bool MBServer::ReadDiscreteInputsX02::build(  )
{
   uint8_t bufferSize =  MBServer::MBBitPacker::getBufferSize(nAddress);

 
  server->mbWritePacketData8( 0 ,  bufferSize  );
  return server->mbTxPrepare( bufferSize + 1 );

}


bool MBServer::ReadDiscreteInputsX02::process( ReadDiscreteInputsX02Interface & instance )
{


    ReadDiscreteInputsX02Interface::Data data;

    data.fistAddress = address;
    data.lastAddress = address + (nAddress - 1);


   if( instance.validateReadDiscreteInputsX02( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   bool value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {
     value = false;

     data.address = address + i;
     data.index = i;

     if( instance.readDiscreteInputX02( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

     
     if( server->mbBitPacker.putBit( i , value  ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   }

  

   return build(   );
}
#endif //ReadDiscreteInputsX02_ENABLE

///////////////////////////////////////////////////////
//  MBServer::ReadHoldingRegistersX03
///////////////////////////////////////////////////////

#if ReadHoldingRegistersX03_ENABLE != 0
bool MBServer::ReadHoldingRegistersX03::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  server->mbReadPacketData16( 2 ,  nAddress  );
  
  if( nAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }

  server->mbReadPacketData16( 0 ,  address  );

  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x7D) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }


  return true;
}


bool MBServer::ReadHoldingRegistersX03::build(  )
{

   server->mbWritePacketData8( 0 ,  nAddress*2  );
  return server->mbTxPrepare( (nAddress*2) + 1 );

}

bool MBServer::ReadHoldingRegistersX03::writeRegister( uint8_t registerIndex , uint16_t value )
{
  return server->mbWritePacketData16( (registerIndex*2) + 1 , value  );
}

bool MBServer::ReadHoldingRegistersX03::process( ReadHoldingRegistersX03Interface & instance )
{


	   ReadHoldingRegistersX03Interface::Data data;

   	  data.fistAddress = address;
	  data.lastAddress = address + (nAddress - 1);

   if( instance.validateReadHoldingRegistersX03( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   uint16_t value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {
     value = false;
	 data.address = address + i;
	 data.index = i;


     if( instance.readHoldingRegisterX03( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }


     if( writeRegister( i , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   }

   

   return build();
}
#endif //ReadHoldingRegistersX03_ENABLE

///////////////////////////////////////////////////////
//  MBServer::ReadInputRegistersX04
///////////////////////////////////////////////////////

#if ReadInputRegistersX04_ENABLE != 0
bool MBServer::ReadInputRegistersX04::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }
  
   server->mbReadPacketData16( 2 ,  nAddress  );
  
  if( nAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }
  
   server->mbReadPacketData16( 0 ,  address  );
  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x7D) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }


  return true;
}


bool MBServer::ReadInputRegistersX04::build()
{
  server->mbWritePacketData8( 0 ,  nAddress*2  );

  return server->mbTxPrepare( (nAddress*2) + 1 );

}

bool MBServer::ReadInputRegistersX04::writeRegister( uint8_t registerIndex , uint16_t value )
{
  return server->mbWritePacketData16( (registerIndex*2) + 1 , value  );
}


bool MBServer::ReadInputRegistersX04::process( ReadInputRegistersX04Interface & instance )
{


    ReadInputRegistersX04Interface::Data data;

	data.fistAddress = address;
	data.lastAddress = address + (nAddress - 1);


   if( instance.validateReadInputRegistersX04( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   uint16_t value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {
     value = false;
	 data.address = address + i;
	 data.index = i;


     if( instance.readInputRegisterX04( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }


     if( writeRegister( i , value )== false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   }

  

   return  build();
}
#endif //ReadInputRegistersX04_ENABLE

///////////////////////////////////////////////////////
//  MBServer::WriteSingleCoilX05
///////////////////////////////////////////////////////

#if WriteSingleCoilX05_ENABLE != 0
bool MBServer::WriteSingleCoilX05::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 0 ,  address  );
   server->mbReadPacketData16( 2 ,  value  );
  
  
  if( (value != 0x0000) && (value != 0xFF00)  )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;

  }


  return true;
}


bool MBServer::WriteSingleCoilX05::build()
{
  server->mbWritePacketData16( 0 , address  );
  server->mbWritePacketData16( 2 , value  );
  return server->mbTxPrepare( 4 );
}



bool MBServer::WriteSingleCoilX05::process( WriteSingleCoilX05Interface & instance )
{

   if( instance.validateWriteSingleCoilX05( address  ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }


   if( instance.writeSingleCoilX05( address , getCoil(  ) ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }


   

   return build();
}
#endif //WriteSingleCoilX05_ENABLE

///////////////////////////////////////////////////////
//  MBServer::WriteSingleRegisterX06
///////////////////////////////////////////////////////
#if WriteSingleRegisterX06_ENABLE != 0
bool MBServer::WriteSingleRegisterX06::validate()
{
  if( server->size != 4 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 0 ,  address  );
   server->mbReadPacketData16( 2 ,  value  );
  

  return true;
}


bool MBServer::WriteSingleRegisterX06::build()
{
  server->mbWritePacketData16( 0 , address  );
  server->mbWritePacketData16( 2 , value  );
  return server->mbTxPrepare( 4 );
}

bool MBServer::WriteSingleRegisterX06::process( WriteSingleRegisterX06Interface & instance )
{

   if( instance.validateWriteSingleRegisterX06( address  ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }


   if( instance.writeSingleRegisterX06( address , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   

   return build();
}
#endif //WriteSingleRegisterX06_ENABLE

///////////////////////////////////////////////////////
//  MBServer::WriteMultipleCoilsX0F
///////////////////////////////////////////////////////

#if WriteMultipleCoilsX0F_ENABLE != 0
bool MBServer::WriteMultipleCoilsX0F::validate()
{
  if( server->size < 6 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 2 ,  nAddress  );
  
  if( nAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }

   server->mbReadPacketData16( 0 ,  address  );

  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x07B0) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  server->mbBitPacker.setBuffer( server->mbGetPacketDataAddress(  ) + 5 , nAddress );
  
  uint8_t byte;
  
  server->mbReadPacketData8( 4 , byte);
  
  if( byte != MBServer::MBBitPacker::getBufferSize( nAddress ) )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;

  }

  if( server->size != (byte + 5)  )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }
  
  return true;
}

 

bool MBServer::WriteMultipleCoilsX0F::build()
{
  server->mbWritePacketData16( 0 , address  );
  server->mbWritePacketData16( 2 , nAddress  );
  return server->mbTxPrepare( 4 );
}


bool MBServer::WriteMultipleCoilsX0F::process( WriteMultipleCoilsX0FInterface & instance )
{

    WriteMultipleCoilsX0FInterface::Data data;
    data.fistAddress = address;
	data.lastAddress = address + (nAddress - 1);


   if( instance.validateWriteMultipleCoilsX0F( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   bool value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {

     
     if( server->mbBitPacker.getBit( i , value  ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

	 data.address = address + i;
	 data.index = i;

     if( instance.writeMultipleCoilX0F( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }


   }

  

   return  build();
}
#endif //WriteMultipleCoilsX0F_ENABLE


///////////////////////////////////////////////////////
//  MBServer::WriteMultipleRegistersX10
///////////////////////////////////////////////////////

#if WriteMultipleRegistersX10_ENABLE != 0
bool MBServer::WriteMultipleRegistersX10::validate()
{
  if( server->size < 7 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

 server->mbReadPacketData16( 2 ,  nAddress  );

  
  if( nAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }

 server->mbReadPacketData16( 0 ,  address  );

  
  uint32_t lastAddress =  ((uint32_t)address) + (nAddress - 1);

  if( (nAddress > 0x007B) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  uint8_t byte;
  server->mbReadPacketData8( 4 , byte);
  
  if( byte != (nAddress*2) )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;

  }

  if( server->size != (byte + 5) )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;    
  }
  
  return true;
}



bool MBServer::WriteMultipleRegistersX10::build()
{
  server->mbWritePacketData16( 0 , address  );
  server->mbWritePacketData16( 2 , nAddress  );
  return server->mbTxPrepare( 4 );
}

bool MBServer::WriteMultipleRegistersX10::readRegister( uint8_t registerIndex , uint16_t & value )
{
  return server->mbReadPacketData16( (registerIndex*2) + 5 , value  );
}

bool MBServer::WriteMultipleRegistersX10::process( WriteMultipleRegistersX10Interface & instance )
{


    WriteMultipleRegistersX10Interface::Data data;

 	data.fistAddress = address;
	data.lastAddress = address + (nAddress - 1);

   if( instance.validateWriteMultipleRegistersX10( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   uint16_t value;


   for( uint16_t i = 0; i < nAddress ; i++  )
   {

     if( readRegister( i ,  value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

	 data.address = address + i;
	 data.index = i;

     if( instance.writeMultipleRegisterX10( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }



   }


  

   return  build();
}
#endif //WriteMultipleRegistersX10_ENABLE

///////////////////////////////////////////////////////
//  MBServer::MaskWriteRegisterX16
///////////////////////////////////////////////////////

#if MaskWriteRegisterX16_ENABLE != 0
bool MBServer::MaskWriteRegisterX16::validate()
{
  if( server->size != 6 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  server->mbReadPacketData16( 0 , address  );

  server->mbReadPacketData16( 2 , and_  );
  
  server->mbReadPacketData16( 4 ,  or_  );
  

  return true;
}






bool MBServer::MaskWriteRegisterX16::build()
{
  server->mbWritePacketData16( 0 , address  );
  server->mbWritePacketData16( 2 , and_  );
  server->mbWritePacketData16( 4 , or_  );
 return  server->mbTxPrepare( 6 );
}

bool MBServer::MaskWriteRegisterX16::process( MaskWriteRegisterX16Interface & instance )
{

   if( instance.validateMaskWriteRegisterX16( address  ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }


   if( instance.writeMaskWriteRegisterX16( address , and_ , or_ ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

   

   return build();
}
#endif //MaskWriteRegisterX16_ENABLE

///////////////////////////////////////////////////////
//  MBServer::ReadWriteMultipleRegistersX17
///////////////////////////////////////////////////////

#if ReadWriteMultipleRegistersX17_ENABLE != 0
bool MBServer::ReadWriteMultipleRegistersX17::validate()
{
  if( server->size < 11 ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

   server->mbReadPacketData16( 2 , rdNAddress  );
  
   
  
  
  if( rdNAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
    
  }

   server->mbReadPacketData16( 0 , rdAddress  );

  
  uint32_t lastAddress =  ((uint32_t)rdAddress) + (rdNAddress - 1);

  if( (rdNAddress > 0x007D) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }


   server->mbReadPacketData16( 6 , wrNAddress  );
  
  if( wrNAddress == 0 )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
        
  }  
  
  
   server->mbReadPacketData16( 4 , wrAddress  );
  
  lastAddress =  ((uint32_t)wrAddress) + (wrNAddress - 1);

  if( (wrNAddress > 0x0079) || (lastAddress > 0xFFFF)  ) {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;
  }

  if( server->size != ( (wrNAddress*2) + 9 )  )
  {    
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false; 
  }
  

  uint8_t byte; 
  server->mbReadPacketData8( 8 , byte  );
 
  
  if( byte != (wrNAddress*2) )
  {
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false;

  }

  if(  server->size != ( byte + 9 )  )
  {    
    server->mbTxErrorPrepare(MBServer::ERROR_03_ILLEGAL_DATA_VALUE);
    return false; 
  }
  
  return true;
}


 


bool MBServer::ReadWriteMultipleRegistersX17::build()
{
  
   server->mbWritePacketData8( 0 ,  rdNAddress*2 );

   return server->mbTxPrepare( (rdNAddress*2) + 1 );
}

bool MBServer::ReadWriteMultipleRegistersX17::readRegister( uint8_t registerIndex , uint16_t & value )
{
  return server->mbReadPacketData16( (registerIndex*2) + 9 , value  );
}

bool MBServer::ReadWriteMultipleRegistersX17::writeRegister( uint8_t registerIndex , uint16_t  value )
{
  return server->mbWritePacketData16( (registerIndex*2) + 1 , value  );
}

bool MBServer::ReadWriteMultipleRegistersX17::process( ReadWriteMultipleRegistersX17Interface & instance )
{


   ReadWriteMultipleRegistersX17Interface::Data data;

   data.fistAddress = wrAddress;
   data.lastAddress = wrAddress + (wrNAddress - 1);

   if( instance.validateWriteMultipleRegistersX17( data.fistAddress , data.lastAddress ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   if( instance.validateReadMultipleRegistersX17( rdAddress , rdAddress + (rdNAddress - 1) ) == false )
   {
     server->mbTxErrorPrepare(MBServer::ERROR_02_ILLEGAL_DATA_ADDRESS);
     return false;
   }

   uint16_t value;




   for( uint16_t i = 0; i < wrNAddress ; i++  )
   {

     if( readRegister( i ,  value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

	 data.address = wrAddress + i;
	 data.index = i;

     if( instance.writeMultipleRegisterX17( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }



   }

   data.fistAddress = rdAddress;
   data.lastAddress = rdAddress + (rdNAddress - 1);


   for( uint16_t i = 0; i < rdNAddress ; i++  )
   {
		 data.address = rdAddress + i;
		 data.index = i;

     if( instance.readMultipleRegistersX17( data , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }

     if( writeRegister( i , value ) == false )
     {
       server->mbTxErrorPrepare(MBServer::ERROR_04_SERVER_DEVICE_FAILURE);
       return false;
     }


   }




   return build();
}
#endif //ReadWriteMultipleRegistersX17_ENABLE



#if ReadCoilsX01_ENABLE != 0
void MBServer::onReadCoilsX01( MBServer::ReadCoilsX01 & instance )
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if ReadDiscreteInputsX02_ENABLE != 0
void MBServer::onReadDiscreteInputsX02( MBServer::ReadDiscreteInputsX02 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if ReadHoldingRegistersX03_ENABLE != 0
void MBServer::onReadHoldingRegistersX03(MBServer::ReadHoldingRegistersX03 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if ReadInputRegistersX04_ENABLE
void MBServer::onReadInputRegistersX04(MBServer::ReadInputRegistersX04 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if WriteSingleCoilX05_ENABLE != 0
void MBServer::onWriteSingleCoilX05(MBServer::WriteSingleCoilX05 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if WriteSingleRegisterX06_ENABLE != 0
void MBServer::onWriteSingleRegisterX06(MBServer::WriteSingleRegisterX06 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if WriteMultipleCoilsX0F_ENABLE != 0
void MBServer::onWriteMultipleCoilsX0F(MBServer::WriteMultipleCoilsX0F & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if WriteMultipleRegistersX10_ENABLE != 0
void MBServer::onWriteMultipleRegistersX10(MBServer::WriteMultipleRegistersX10 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if MaskWriteRegisterX16_ENABLE
void MBServer::onMaskWriteRegisterX16(MBServer::MaskWriteRegisterX16 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif
#if ReadWriteMultipleRegistersX17_ENABLE != 0
void MBServer::onReadWriteMultipleRegistersX17(MBServer::ReadWriteMultipleRegistersX17 & instance)
{
	 mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
}
#endif


bool MBServer::onUnknown( uint8_t deviceID , uint8_t functionCode)
{
	   mbTxErrorPrepare( ERROR_01_ILLEGAL_FUNCTION );
       return true;
}

bool MBServer::mbProcess()
{
  return process( false );
}


bool MBServer::process( bool MBAP )
{
	if(rxReady == 0) return false;

    if( MBAP == false )
    {
 	if( crcCalculation == CrcCalculation::InPacketProcess  )
	{
 		calculateCrc( size + 4 );

		   if( (crcLo != 0) || ( (crcHi != 0) ) )
		   {
		     mbRxPrepare();
		     return false;
		   }

	}
    }

    uint8_t addr = mbGetPacketDeviceAddress();
    bool rc = true;

	switch(mbGetPacketFunctionCode())
	{
#if ReadHoldingRegistersX03_ENABLE != 0        
	case(0x03): {

		if( addr == 0 )
			break;

		ReadHoldingRegistersX03  instance(this);
		if( instance.validate() == false )
			break;

		onReadHoldingRegistersX03(instance);
	break;
	}
#endif
#if ReadInputRegistersX04_ENABLE != 0        
	case(0x04): {

		if( addr == 0 )
			break;

		ReadInputRegistersX04  instance(this);
		if( instance.validate() == false )
			break;

		onReadInputRegistersX04(instance);
	break;
	}
#endif
#if WriteSingleRegisterX06_ENABLE != 0        
	case(0x06): {
		WriteSingleRegisterX06  instance(this);
		if( instance.validate() == false )
			break;

		onWriteSingleRegisterX06(instance);
	break;
	}
#endif
#if WriteMultipleRegistersX10_ENABLE != 0        
	case(0x10): {
		WriteMultipleRegistersX10  instance(this);
		if( instance.validate() == false )
			break;

		onWriteMultipleRegistersX10(instance);
	break;
	}
#endif
#if MaskWriteRegisterX16_ENABLE != 0        
	case(0x16): {
		MaskWriteRegisterX16  instance(this);
		if( instance.validate() == false )
			break;

		onMaskWriteRegisterX16(instance);
	break;
	}
#endif
#if ReadWriteMultipleRegistersX17_ENABLE != 0        
	case(0x17): {

		if( addr == 0 )
			break;

		ReadWriteMultipleRegistersX17  instance(this);
		if( instance.validate() == false )
			break;

		onReadWriteMultipleRegistersX17(instance);
	break;
	}
#endif
#if ReadCoilsX01_ENABLE != 0          
	case(0x01): {

		if( addr == 0 )
			break;

		ReadCoilsX01  instance(this);

		if( instance.validate() == false )
			break;

	    onReadCoilsX01( instance );
            break;
	}
#endif        
#if ReadDiscreteInputsX02_ENABLE != 0        
	case(0x02): {

		if( addr == 0 )
			break;

		ReadDiscreteInputsX02 instance(this);
		if( instance.validate() == false )
			break;

		onReadDiscreteInputsX02( instance );
	break;
	}
#endif        
#if WriteSingleCoilX05_ENABLE != 0        
	case(0x05): {
		WriteSingleCoilX05  instance(this);
		if( instance.validate() == false )
			break;

		onWriteSingleCoilX05(instance);
	break;
	}
#endif
#if WriteMultipleCoilsX0F_ENABLE != 0        
	case(0x0F): {
		WriteMultipleCoilsX0F  instance(this);
		if( instance.validate() == false )
			break;

		onWriteMultipleCoilsX0F(instance);
	break;
	}
#endif
        
	default: {
	   rc = onUnknown( addr,mbGetPacketFunctionCode() );
	   break;
	}

	}//switch

	if( addr == 0 )
	{
	   mbRxPrepare();
	   return false;
	}

	return rc;
}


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

