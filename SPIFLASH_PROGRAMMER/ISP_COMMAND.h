#pragma once
#include "afxwin.h"
#include "afxcmn.h"
#define baprom_size 128*1024
#define aprom_size_t 128*1024
typedef enum {
	RES_FALSE = 0,		
	RES_PASS,		    
	RES_FILE_NO_FOUND,
    RES_PROGRAM_FALSE,
	RES_CONNECT,
	RES_CONNECT_FALSE,
	RES_CHIP_FOUND,
	RES_DISCONNECT,
	RES_FILE_LOAD,
	RES_FILE_SIZE_OVER,
	RES_TIME_OUT,
	RES_SN_OK,
	RES_DETECT_MCU,
	RES_NO_DETECT,
	RES_WRITE_SN_ERROR,
	RES_WRITE_COM_ERROR,
	RES_READ_COM_ERROR,
} ISP_STATE;

class ISP_COMMAND
{


private:
	HANDLE	m_hCom;
	DCB		m_dcb;
	DWORD iBytesWritten;
	DWORD iBytesRead;
	COMMTIMEOUTS m_CommTimeouts;
	OVERLAPPED WriteOverlapped;
	OVERLAPPED ReadOverlapped;
public:
	unsigned int USB_OPEN_FLAG;
	unsigned int COM_OPEN_FLAG;
	char P_NUMBER[255];
public:

	ISP_STATE OPEN_USBPORT(void);
	ISP_STATE CLOSE_USB_PORT(void);
	ISP_STATE SN_PACKAGE_USB(void);
	unsigned int READFW_VERSION_USB(void);
	void Write_SPI_Flash_Page_USB(unsigned int spi_flash_address, unsigned char* buffer);
	void Write_SPI_Flash_USB(unsigned int spi_flash_address, unsigned int data_length, unsigned char* buffer);
	void Read_SPI_Flash_USB(unsigned int spi_flash_address, unsigned int data_length, unsigned char* buffer);
	void Erase_Sector_SPI_Flash_USB(unsigned int spi_flash_address);
	void Erase_All_SPI_Flash_USB(void);

	ISP_STATE OPEN_COMPORT(const char* portName, DWORD baudRate);
	ISP_STATE CLOSE_COM_PORT(void);
	unsigned int READFW_VERSION_COM(void);
	ISP_STATE SN_PACKAGE_COM(void);
	void Write_SPI_Flash_COM(unsigned int spi_flash_address, unsigned int data_length, unsigned char* in_buffer);
	void Write_SPI_Flash_Page_COM(unsigned int spi_flash_address, unsigned char* in_buffer);
	void Read_SPI_Flash_COM(unsigned int spi_flash_address, unsigned int data_length, unsigned char* in_buffer);
	void Erase_Sector_SPI_Flash_COM(unsigned int spi_flash_address);
	void Erase_All_SPI_Flash_COM(void);

	ISP_COMMAND(void);
	~ISP_COMMAND(void);
};

