#include "app.h"

#include <string.h>
#include <stdio.h>
#include "Server.hpp"




extern "C"
{

void app()
{
    Server::initialize();

    while(1)
    {
    	Server::instance().run();
    }


}

}//extern "C"





