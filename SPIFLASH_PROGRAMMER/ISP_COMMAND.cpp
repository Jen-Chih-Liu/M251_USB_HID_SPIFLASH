#define _CRT_SECURE_NO_WARNINGS 1

#include "StdAfx.h"
#include "ISP_COMMAND.h"
#include "HID.h"
#include <time.h>
#include "stdint.h"
#include <windows.h> // 使用 COM Port API 需要此標頭檔
//#define dbg_printf printf
#define dbg_printf(...) 
#define USB_VID 0x0416
#define USB_PID 0x3f00
#define Time_Out_Value 1000
#define Package_Size 64
CHidCmd pUSB;
DWORD Length;
unsigned char buffer[Package_Size]={0};
unsigned int PacketNumber;
unsigned char send_buf[64];
HANDLE hComm;
void WordsCpy(void *dest, void *src, unsigned int size)
{
	unsigned char *pu8Src, *pu8Dest;
	unsigned int i;

	pu8Dest = (unsigned char *)dest;
	pu8Src = (unsigned char *)src;

	for (i = 0; i < size; i++)
		pu8Dest[i] = pu8Src[i];
}
ISP_STATE ISP_COMMAND::OPEN_USBPORT(void)
{
	if(!pUSB.OpenDevice(USB_VID, USB_PID))
	{
		USB_OPEN_FLAG = 0;
		printf("connect false\n\r");
		return RES_CONNECT_FALSE;
	}
	else 
		USB_OPEN_FLAG=1;
		return RES_CONNECT;
}




ISP_STATE ISP_COMMAND::CLOSE_USB_PORT(void)
{
	if (USB_OPEN_FLAG == 1)
	{
	pUSB.CloseDevice();
	return RES_DISCONNECT;
    }
	return RES_FALSE;
}




unsigned int ISP_COMMAND::READFW_VERSION_USB(void)
{
	clock_t start_time, end_time;
	float total_time = 0;

	unsigned char cmd[Package_Size] = {0xa6,0,0,0,
		(PacketNumber&0xff),((PacketNumber>>8)&0xff),((PacketNumber>>16)&0xff),((PacketNumber>>24)&0xff)};
	pUSB.WriteFile((unsigned char *)&cmd, sizeof(cmd), &Length, 2000);					
	start_time = clock(); /* mircosecond */  
	while(1)
	{
		pUSB.ReadFile(buffer, Package_Size, &Length, 2000);
		dbg_printf("package: 0x%x\n\r",buffer[4]);
		if((buffer[4]|((buffer[5]<<8)&0xff00)|((buffer[6]<<16)&0xff0000)|((buffer[7]<<24)&0xff000000))==(PacketNumber+1))
			break;

		end_time = clock(); 
		/* CLOCKS_PER_SEC is defined at time.h */ 
		if((end_time - start_time)>Time_Out_Value)
			return 0;

	}
	dbg_printf("fw version:0x%x\n\r",buffer[8]);
	dbg_printf("\n\r");
	PacketNumber+=2;
	return (buffer[8]|((buffer[9]<<8)&0xff00)|((buffer[10]<<16)&0xff0000)|((buffer[11]<<24)&0xff000000));
}


ISP_STATE ISP_COMMAND::SN_PACKAGE_USB(void)
{
	clock_t start_time, end_time;
	float total_time = 0;

	unsigned char cmd1[Package_Size] = {0xa4,0,0,0,
		(PacketNumber&0xff),((PacketNumber>>8)&0xff),((PacketNumber>>16)&0xff),((PacketNumber>>24)&0xff),
		(PacketNumber&0xff),((PacketNumber>>8)&0xff),((PacketNumber>>16)&0xff),((PacketNumber>>24)&0xff)};
	pUSB.WriteFile((unsigned char *)&cmd1, sizeof(cmd1), &Length, 2000);		
	start_time = clock(); /* mircosecond */ 
	while(1)
	{
		pUSB.ReadFile(buffer, Package_Size, &Length, 2000);
		dbg_printf("package: 0x%x\n\r",buffer[4]);
		if((buffer[4]|((buffer[5]<<8)&0xff00)|((buffer[6]<<16)&0xff0000)|((buffer[7]<<24)&0xff000000))==(PacketNumber+1))
			break;
		end_time = clock(); 
		/* CLOCKS_PER_SEC is defined at time.h */ 
		if((end_time - start_time)>Time_Out_Value)
			return RES_TIME_OUT;
	}
	PacketNumber+=2;
	return RES_SN_OK;
}


//write flash 512 byte
void ISP_COMMAND::Write_SPI_Flash_Page_USB(unsigned int spi_flash_address, unsigned char* buffer)
{
	clock_t start_time, end_time;
	float total_time = 0;

	unsigned char cmd[Package_Size] = { 0x90,0,0,0,
		(PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
		(spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
	};
	pUSB.WriteFile((unsigned char *)&cmd, sizeof(cmd), &Length, 2000);
	PacketNumber += 2;
	WordsCpy(send_buf, buffer, Package_Size);
	pUSB.WriteFile((unsigned char*)&send_buf, sizeof(send_buf), &Length, 2000);
	PacketNumber += 2;
	WordsCpy(send_buf, buffer+64, Package_Size);
	pUSB.WriteFile((unsigned char*)&send_buf, sizeof(send_buf), &Length, 2000);
	PacketNumber += 2;
	WordsCpy(send_buf, buffer + 128, Package_Size);
	pUSB.WriteFile((unsigned char*)&send_buf, sizeof(send_buf), &Length, 2000);
	PacketNumber += 2;
	WordsCpy(send_buf, buffer + 192, Package_Size);
	pUSB.WriteFile((unsigned char*)&send_buf, sizeof(send_buf), &Length, 2000);
	start_time = clock(); /* mircosecond */
	while (1)
	{
		pUSB.ReadFile(buffer, Package_Size, &Length, 2000);
		dbg_printf("package: 0x%x\n\r", buffer[4]);
		if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1))
			break;
		end_time = clock();
		/* CLOCKS_PER_SEC is defined at time.h */
		if ((end_time - start_time) > Time_Out_Value)
		{
			printf("Time out\n\r");
			break;
		}
	}
	PacketNumber += 2;

}

void ISP_COMMAND::Write_SPI_Flash_USB(unsigned int spi_flash_address, unsigned int data_length, unsigned char* buffer)
{
    clock_t start_time, end_time;
    float total_time = 0;
    unsigned char rec_buffer[Package_Size] = { 0 };
    unsigned char cmd[Package_Size] = { 0x93,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
        (data_length & 0xff),((data_length >> 8) & 0xff),((data_length >> 16) & 0xff),((data_length >> 24) & 0xff),
    };
    memcpy(cmd + 16, buffer, data_length);
    pUSB.WriteFile((unsigned char*)&cmd, sizeof(cmd), &Length, 2000);
    
    start_time = clock(); /* mircosecond */
    while (1)
    {
        pUSB.ReadFile(rec_buffer, Package_Size, &Length, 2000);
        dbg_printf("package: 0x%x\n\r", rec_buffer[4]);
        if ((rec_buffer[4] | ((rec_buffer[5] << 8) & 0xff00) | ((rec_buffer[6] << 16) & 0xff0000) | ((rec_buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1))
            break;
        end_time = clock();
        /* CLOCKS_PER_SEC is defined at time.h */
        if ((end_time - start_time) > Time_Out_Value)
        {
            printf("Time out\n\r");
            break;
        }
    }
    PacketNumber += 2;

}


void ISP_COMMAND::Read_SPI_Flash_USB(unsigned int spi_flash_address, unsigned int data_length, unsigned char* buffer)
{
    clock_t start_time, end_time;
    float total_time = 0;
    unsigned char rec_buffer[Package_Size] = { 0 };
    unsigned char cmd[Package_Size] = { 0x94,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
        (data_length & 0xff),((data_length >> 8) & 0xff),((data_length >> 16) & 0xff),((data_length >> 24) & 0xff),
    };

    pUSB.WriteFile((unsigned char*)&cmd, sizeof(cmd), &Length, 2000);

    start_time = clock(); /* mircosecond */
    while (1)
    {
        pUSB.ReadFile(rec_buffer, Package_Size, &Length, 2000);
        dbg_printf("package: 0x%x\n\r", rec_buffer[4]);
        if ((rec_buffer[4] | ((rec_buffer[5] << 8) & 0xff00) | ((rec_buffer[6] << 16) & 0xff0000) | ((rec_buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1))
            break;
        end_time = clock();
        /* CLOCKS_PER_SEC is defined at time.h */
        if ((end_time - start_time) > Time_Out_Value)
        {
            printf("Time out\n\r");
            break;
        }
    }
    memcpy(buffer, rec_buffer + 8, data_length);
    PacketNumber += 2;

}


//erase sector
void ISP_COMMAND::Erase_Sector_SPI_Flash_USB(unsigned int spi_flash_address)
{
	clock_t start_time, end_time;
	float total_time = 0;

	unsigned char cmd[Package_Size] = { 0x91,0,0,0,
		(PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
		(spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
	};
	pUSB.WriteFile((unsigned char*)&cmd, sizeof(cmd), &Length, 2000);
	start_time = clock(); /* mircosecond */
	while (1)
	{
		pUSB.ReadFile(buffer, Package_Size, &Length, 2000);
		dbg_printf("package: 0x%x\n\r", buffer[4]);
		if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1))
			break;
		end_time = clock();
		/* CLOCKS_PER_SEC is defined at time.h */
		if ((end_time - start_time) > Time_Out_Value)
		{
			printf("Time out\n\r");
			break;
		}
	}
	PacketNumber += 2;
}

//erase sector
void ISP_COMMAND::Erase_All_SPI_Flash_USB(void)
{
	clock_t start_time, end_time;
	float total_time = 0;

	unsigned char cmd[Package_Size] = { 0x92,0,0,0,
		(PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
	};
	pUSB.WriteFile((unsigned char*)&cmd, sizeof(cmd), &Length, 2000);
	start_time = clock(); /* mircosecond */
	while (1)
	{
		pUSB.ReadFile(buffer, Package_Size, &Length, 2000);
		dbg_printf("package: 0x%x\n\r", buffer[4]);
		if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1))
			break;
		end_time = clock();
		/* CLOCKS_PER_SEC is defined at time.h */
		if ((end_time - start_time) > Time_Out_Value)
		{
			printf("Time out\n\r");
			break;
		}
	}
	PacketNumber += 2;
}


ISP_STATE ISP_COMMAND::OPEN_COMPORT(const char* portName, DWORD baudRate)
{
    // 建立檔案控制代碼來開啟 COM Port
    hComm = CreateFileA(portName,
        GENERIC_READ | GENERIC_WRITE,
        0,
        NULL,
        OPEN_EXISTING,
        0,
        NULL);

    if (hComm == INVALID_HANDLE_VALUE) {
        printf("打開 COM Port (%s) 失敗！\n", portName);
        return RES_CONNECT_FALSE;
    }

    // 設定 COM Port 參數 (鮑率、資料位元等)
    DCB dcbSerialParams = { 0 };
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    if (!GetCommState(hComm, &dcbSerialParams)) {
        printf("取得 COM Port 狀態失敗！\n");
        CloseHandle(hComm);
        return RES_CONNECT_FALSE;
    }

    dcbSerialParams.BaudRate = baudRate;
    dcbSerialParams.ByteSize = 8;
    dcbSerialParams.StopBits = ONESTOPBIT;
    dcbSerialParams.Parity = NOPARITY;

    if (!SetCommState(hComm, &dcbSerialParams)) {
        printf("設定 COM Port 狀態失敗！\n");
        CloseHandle(hComm);
        return RES_CONNECT_FALSE;
    }

    // 設定 COM Port 讀寫的超時時間
    COMMTIMEOUTS timeouts = { 0 };
    timeouts.ReadIntervalTimeout = 50;
    timeouts.ReadTotalTimeoutConstant = 50;
    timeouts.ReadTotalTimeoutMultiplier = 10;
    timeouts.WriteTotalTimeoutConstant = 50;
    timeouts.WriteTotalTimeoutMultiplier = 10;

    if (!SetCommTimeouts(hComm, &timeouts)) {
        printf("設定 COM Port 超時失敗！\n");
        CloseHandle(hComm);
        return RES_CONNECT_FALSE;
    }

    printf("COM Port %s 已成功連接。\n", portName);
    COM_OPEN_FLAG = 1; // 使用既有的 COM_OPEN_FLAG
    return RES_CONNECT;
}

// 修改: 從 CLOSE_USB_PORT -> CLOSE_COM_PORT
ISP_STATE ISP_COMMAND::CLOSE_COM_PORT(void)
{
    if (COM_OPEN_FLAG == 1) {
        CloseHandle(hComm);
        COM_OPEN_FLAG = 0;
        printf("COM Port 已關閉。\n");
    }
    return RES_DISCONNECT;
}
bool WriteData(HANDLE hComm, const unsigned char* data, DWORD bytesToWrite)
{
    DWORD totalBytesWritten = 0;
    DWORD bytesWrittenInThisCall = 0;

    // 不斷寫入，直到所有資料都送出
    while (totalBytesWritten < bytesToWrite) {
        if (!WriteFile(hComm,
            data + totalBytesWritten, // 從上次結束的地方開始
            bytesToWrite - totalBytesWritten, // 寫入剩餘的資料
            &bytesWrittenInThisCall,
            NULL))
        {
            // 如果 WriteFile 失敗，回報錯誤
            printf("WriteFile 失敗，錯誤碼: %d\n", GetLastError());
            return false;
        }

        // 如果單次寫入0位元組 (可能發生在超時)，也視為錯誤
        if (bytesWrittenInThisCall == 0) {
            printf("寫入超時或發生錯誤。\n");
            return false;
        }

        totalBytesWritten += bytesWrittenInThisCall;
    }
    return true;
}

bool ReadData(HANDLE hComm, unsigned char* buffer, DWORD bytesToRead, DWORD overallTimeout_ms)
{
    DWORD totalBytesRead = 0;
    DWORD bytesReadInThisCall = 0;
    DWORD startTime = GetTickCount(); // 使用 GetTickCount 進行超時計算，比 clock() 更適合

    // 不斷讀取，直到收到指定數量的資料
    while (totalBytesRead < bytesToRead) {
        // 檢查外部總超時
        if (GetTickCount() - startTime > overallTimeout_ms) {
            printf("讀取操作總超時！已接收 %d / %d 位元組。\n", totalBytesRead, bytesToRead);
            return false;
        }

        if (!ReadFile(hComm,
            buffer + totalBytesRead, // 將資料放入緩衝區的正確位置
            bytesToRead - totalBytesRead, // 讀取還需要的位元組數
            &bytesReadInThisCall,
            NULL))
        {
            // 如果 ReadFile 失敗，回報錯誤
            printf("ReadFile 失敗，錯誤碼: %d\n", GetLastError());
            return false;
        }

        // ReadFile 成功，但可能因為超時而沒有讀到任何資料
        if (bytesReadInThisCall > 0) {
            totalBytesRead += bytesReadInThisCall;
        }
        // 如果 bytesReadInThisCall 為 0，迴圈會繼續，並由外部的 overallTimeout_ms 來處理超時
    }
    return true;
}

// 修改: 從 READFW_VERSION_USB -> READFW_VERSION_COM
unsigned int ISP_COMMAND::READFW_VERSION_COM(void)
{
    clock_t start_time;

    unsigned char cmd[Package_Size] = { 0xa6,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff) };

    // 使用 Windows API 的 WriteFile
   // if (!WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL)) {
    if (!WriteData(hComm, cmd, sizeof(cmd))) {
        printf("寫入 COM Port 失敗！\n");
        return 0;
    }

    start_time = clock();

    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("讀取韌體版本超時！\n");
            return 0;
        }
    }
    dbg_printf("fw version:0x%x\n\r", buffer[8]);
    dbg_printf("\n\r");
    PacketNumber += 2;
    return (buffer[8] | ((buffer[9] << 8) & 0xff00) | ((buffer[10] << 16) & 0xff0000) | ((buffer[11] << 24) & 0xff000000));
}

// 修改: 從 SN_PACKAGE_USB -> SN_PACKAGE_COM
ISP_STATE ISP_COMMAND::SN_PACKAGE_COM(void)
{
    clock_t start_time;

    unsigned char cmd1[Package_Size] = { 0xa4,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff) };
    if (!WriteData(hComm, cmd1, sizeof(cmd1))) {
        printf("寫入 COM Port 失敗！\n");
        return RES_WRITE_COM_ERROR;
    }

    start_time = clock();

    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("讀取韌體版本超時！\n");
            return RES_READ_COM_ERROR;
        }
    }
    PacketNumber += 2;
    return RES_SN_OK;
}

// 修改: 從 Write_SPI_Flash_Page_USB -> Write_SPI_Flash_Page_COM
void ISP_COMMAND::Write_SPI_Flash_Page_COM(unsigned int spi_flash_address, unsigned char* in_buffer)
{
    clock_t start_time;

    unsigned char cmd[Package_Size] = { 0x90,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
    };
    WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL);
    PacketNumber += 2;

    WordsCpy(send_buf, in_buffer, Package_Size);
    WriteFile(hComm, send_buf, sizeof(send_buf), &Length, NULL);
    PacketNumber += 2;

    WordsCpy(send_buf, in_buffer + 64, Package_Size);
    WriteFile(hComm, send_buf, sizeof(send_buf), &Length, NULL);
    PacketNumber += 2;

    WordsCpy(send_buf, in_buffer + 128, Package_Size);
    WriteFile(hComm, send_buf, sizeof(send_buf), &Length, NULL);
    PacketNumber += 2;

    WordsCpy(send_buf, in_buffer + 192, Package_Size);
    //WriteFile(hComm, send_buf, sizeof(send_buf), &Length, NULL);
    if (!WriteData(hComm, send_buf, sizeof(send_buf))) {
        printf("寫入 COM Port 失敗！\n");
        //return RES_WRITE_COM_ERROR;
        return;
    }

    start_time = clock();
    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("ERROR\n");
            return ;
        }
    }
    PacketNumber += 2;
}


// 修改: 從 Write_SPI_Flash_Page_USB -> Write_SPI_Flash_Page_COM
void ISP_COMMAND::Write_SPI_Flash_COM(unsigned int spi_flash_address, unsigned int data_length ,  unsigned char* in_buffer)
{
    clock_t start_time;

    unsigned char cmd[Package_Size] = { 0x93,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
        (data_length & 0xff),((data_length >> 8) & 0xff),((data_length >> 16) & 0xff),((data_length >> 24) & 0xff),
    };
    memcpy(cmd + 16, buffer, data_length);
    WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL);

    //WriteFile(hComm, send_buf, sizeof(send_buf), &Length, NULL);
    if (!WriteData(hComm, send_buf, sizeof(send_buf))) {
        printf("寫入 COM Port 失敗！\n");
        //return RES_WRITE_COM_ERROR;
        return;
    }

    start_time = clock();
    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("ERROR\n");
            return;
        }
    }
    PacketNumber += 2;
}



void ISP_COMMAND::Read_SPI_Flash_COM(unsigned int spi_flash_address, unsigned int data_length, unsigned char* in_buffer)
{
    clock_t start_time;
    unsigned char rec_buffer[Package_Size] = { 0 };
    unsigned char cmd[Package_Size] = { 0x94,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
        (data_length & 0xff),((data_length >> 8) & 0xff),((data_length >> 16) & 0xff),((data_length >> 24) & 0xff),
    };
    WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL);

    if (!WriteData(hComm, send_buf, sizeof(send_buf))) {
        printf("寫入 COM Port 失敗！\n");
        //return RES_WRITE_COM_ERROR;
        return;
    }

    start_time = clock();
    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, rec_buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", rec_buffer[4]);
                if ((rec_buffer[4] | ((rec_buffer[5] << 8) & 0xff00) | ((rec_buffer[6] << 16) & 0xff0000) | ((rec_buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, rec_buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("ERROR\n");
            return;
        }
    }
    memcpy(buffer, rec_buffer + 8, data_length);
    PacketNumber += 2;
}

// 修改: 從 Erase_Sector_SPI_Flash_USB -> Erase_Sector_SPI_Flash_COM
void ISP_COMMAND::Erase_Sector_SPI_Flash_COM(unsigned int spi_flash_address)
{
    clock_t start_time;

    unsigned char cmd[Package_Size] = { 0x91,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
        (spi_flash_address & 0xff),((spi_flash_address >> 8) & 0xff),((spi_flash_address >> 16) & 0xff),((spi_flash_address >> 24) & 0xff),
    };
    //WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL);
    if (!WriteData(hComm, cmd, sizeof(cmd))) {
        printf("寫入 COM Port 失敗！\n");
        //return RES_WRITE_COM_ERROR;
        return;
    }

    start_time = clock();
    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("ERROR\n");
            return;
        }
    }
    PacketNumber += 2;
}

// 修改: 從 Erase_All_SPI_Flash_USB -> Erase_All_SPI_Flash_COM
void ISP_COMMAND::Erase_All_SPI_Flash_COM(void)
{
    clock_t start_time;

    unsigned char cmd[Package_Size] = { 0x92,0,0,0,
        (PacketNumber & 0xff),((PacketNumber >> 8) & 0xff),((PacketNumber >> 16) & 0xff),((PacketNumber >> 24) & 0xff),
    };
   
    //WriteFile(hComm, cmd, sizeof(cmd), &Length, NULL);
    if (!WriteData(hComm, cmd, sizeof(cmd))) {
        printf("寫入 COM Port 失敗！\n");
        //return RES_WRITE_COM_ERROR;
        return;
    }

     start_time = clock();
    while (1)
    {
        DWORD bytesRead = 0;
        // 嘗試讀取資料，ReadFile 內部有自己的超時設定
        ReadFile(hComm, buffer, Package_Size, &bytesRead, NULL);

        // 只有在確實讀到資料時才進行處理
        if (bytesRead > 0) {
            // 這裡可以加上檢查，確保 bytesRead >= 8，才能安全地存取 buffer[7]
            if (bytesRead >= 8) {
                dbg_printf("package: 0x%x\n\r", buffer[4]);
                if ((buffer[4] | ((buffer[5] << 8) & 0xff00) | ((buffer[6] << 16) & 0xff0000) | ((buffer[7] << 24) & 0xff000000)) == (PacketNumber + 1)) {
                    // 確認是我們要的封包後，我們還需要確保這個封包是完整的 (64 bytes)
                    // 如果協議保證一旦序號正確，封包就是完整的，那就可以直接 break
                    // 如果不保證，就需要在此處再加一個迴圈讀滿剩餘的位元組
                    if (bytesRead < Package_Size) {
                        // 讀取剩餘的資料
                        ReadData(hComm, buffer + bytesRead, Package_Size - bytesRead, 500); // 設置一個短的超時
                    }
                    break; // 成功
                }
            }
        }

        if ((clock() - start_time) > Time_Out_Value) {
            printf("ERROR\n");
            return;
        }
    }
    PacketNumber += 2;
}


ISP_COMMAND::ISP_COMMAND(void)
{
	COM_OPEN_FLAG=0;;
	USB_OPEN_FLAG=0;
	PacketNumber=1;
    hComm = INVALID_HANDLE_VALUE; // 初始化控制代碼
}


ISP_COMMAND::~ISP_COMMAND(void)
{

}
