/***************************************************************************//**
 * @file     isp_user.c
 * @brief    ISP Command source file
 * @version  0x32
 * @date     14, June, 2017
 *
 * SPDX-License-Identifier: Apache-2.0
 * @copyright (C) 2017-2018 Nuvoton Technology Corp. All rights reserved.
 ******************************************************************************/
#include <stdio.h>
#include "string.h"
#include "isp_user.h"
#define SPIFLASH_BLOCK_ERASE 0x00000091
#define SPIFLASH_page_prog 0x00000090
#define SPIFLASH_whole_erase 0x00000092
#define SPIFLASH_normal_write 0x00000093
#define SPIFLASH_normal_read 0x00000094
extern void SpiFlash_ChipErase(void);
extern void SpiFlash_WaitReady(void);
extern void SpiFlash_NormalPageProgram(uint32_t StartAddress, uint8_t *u8DataBuffer);
extern void SpiFlash_NormalPageRead(uint32_t StartAddress, uint8_t *u8DataBuffer);
extern void SpiFlash_64kb_erase(uint32_t StartAddress);
__attribute__((aligned(4))) uint8_t response_buff[64];


static uint16_t Checksum(unsigned char *buf, int len)
{
    int i;
    uint16_t c;

    for (c = 0, i = 0 ; i < len; i++)
    {
        c += buf[i];
    }

    return (c);
}


unsigned int spi_flash_raw=0;
unsigned int spi_flash_buffer_address=0;
volatile uint32_t spi_flash_addrss;
uint32_t spi_flash_data_length;
__ALIGNED(4) static uint8_t spi_flash_buf[256];
__ALIGNED(4) static uint8_t spi_flash_buf_read[256];
extern void SpiFlash_NormalProgram(uint32_t StartAddress, uint8_t *u8DataBuffer,uint8_t data_len);
extern void SpiFlash_NormalRead(uint32_t StartAddress, uint8_t *u8DataBuffer,uint8_t data_len);
int ParseCmd(unsigned char *buffer, uint8_t len)
{
    static uint32_t StartAddress, StartAddress_bak, TotalLen, TotalLen_bak, LastDataLen, g_packno = 1;
    uint8_t *response;
    uint16_t lcksum;
    uint32_t lcmd, srclen, i, regcnf0, security;
    unsigned char *pSrc;
    static uint32_t gcmd;
    response = response_buff;
    pSrc = buffer;
    srclen = len;
    lcmd = inpw(pSrc);
    outpw(response + 4, 0);
    pSrc += 8;
    srclen -= 8;
    ReadData(Config0, Config0 + 16, (uint32_t *)(response + 8)); //read config
    regcnf0 = *(uint32_t *)(response + 8);
    security = regcnf0 & 0x2;

    if (lcmd == CMD_SYNC_PACKNO)
    {
        g_packno = inpw(pSrc);
    }

    if ((lcmd) && (lcmd != CMD_RESEND_PACKET))
    {
        gcmd = lcmd;
    }

    if (lcmd == CMD_GET_FWVER)
    {
        response[8] = FW_VERSION;//version 2.3
    }
   
 if (spi_flash_raw==1)
		{
		for(i=0;i<64;i++){
	  spi_flash_buf[spi_flash_buffer_address+i]=buffer[i];
		}
		spi_flash_buffer_address=spi_flash_buffer_address+64;
		if (spi_flash_buffer_address>=256)
		{
		SpiFlash_NormalPageProgram(spi_flash_addrss,(unsigned char*)&spi_flash_buf);
		SpiFlash_WaitReady();	
	  SpiFlash_NormalPageRead(spi_flash_addrss, spi_flash_buf_read);
		for(i=0;i<256;i++)
			{
			if (spi_flash_buf_read[i]!=spi_flash_buf[i])
				return 0;
			}
		spi_flash_raw=0;
		}
		goto out;
		}
   
    else if (lcmd == SPIFLASH_BLOCK_ERASE) //erase spi flash
    {
        spi_flash_addrss = inpw(pSrc);
			  SpiFlash_64kb_erase(spi_flash_addrss);
			  SpiFlash_WaitReady();
        /* Wait ready */
        SpiFlash_WaitReady();
    }
    else if (lcmd == SPIFLASH_page_prog) //write spi flash page
    {
        spi_flash_addrss = inpw(pSrc);
			  spi_flash_raw=1;
			  spi_flash_buffer_address=0;		
			
    }

    else if (lcmd == SPIFLASH_whole_erase) //erase all spi flash
    {
        /* Erase SPI flash */
        SpiFlash_ChipErase();

        /* Wait ready */
        SpiFlash_WaitReady();
    }

    else if (lcmd == SPIFLASH_normal_write) //write spi flash 
    {
        spi_flash_addrss = inpw(pSrc);
			  pSrc +=4;
			  spi_flash_data_length=inpw(pSrc);
			  SpiFlash_NormalProgram(spi_flash_addrss,&buffer[16],spi_flash_data_length);
    }
    else if (lcmd == SPIFLASH_normal_read) //read spi flash page
    {
        spi_flash_addrss = inpw(pSrc);
			  pSrc += 4;
			  spi_flash_data_length=inpw(pSrc);
			  SpiFlash_NormalRead(spi_flash_addrss,&response[8],spi_flash_data_length);
    }


out:
    lcksum = Checksum(buffer, len);
    outps(response, lcksum);
    ++g_packno;
    outpw(response + 4, g_packno);
    g_packno++;
    return 0;
}

