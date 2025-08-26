// SPIFLASH_PROGRAMMER.cpp : This file contains the 'main' function. Program execution begins and ends there.
//
#define _CRT_SECURE_NO_WARNINGS 1

#include "StdAfx.h"
#include <iostream>
#include <stdint.h>
#include <stdio.h>
#include <stdio.h>
#include "ISP_COMMAND.h"


int main()
{
#if 0
	ISP_COMMAND* ISPA = new ISP_COMMAND();
	if (ISPA->OPEN_USBPORT() != RES_CONNECT)
	{
		printf("usb port no found");
		ISPA->CLOSE_USB_PORT();
		delete ISPA;
		return 0;
	}
	ISPA->SN_PACKAGE_USB();
	ISPA->SN_PACKAGE_USB();
	printf("version: 0x%x", ISPA->READFW_VERSION_USB());
	unsigned char src[256] = {0x0};
	for (int i = 0; i < 48; i++)
	{
		src[i] = i;
	}
	unsigned char dst[256] = { 0x0 };
	ISPA->Erase_Sector_SPI_Flash_USB(0x0);
	ISPA->Read_SPI_Flash_USB(0x0, 48, dst);
	for (int i = 0; i < 48; i++)
	{
		printf("dst[%d]=0x%x\n\r", i, dst[i]);
	}
	
	ISPA->Write_SPI_Flash_USB(0x0, 48, src);
	ISPA->Read_SPI_Flash_USB(0x0, 48, dst);
	printf("after write \n\r ");
	for (int i = 0; i < 48; i++)
	{
		printf("dst[%d]=0x%x ", i, dst[i]);
	}
	ISPA->CLOSE_USB_PORT();
	delete ISPA;
#endif 
}

