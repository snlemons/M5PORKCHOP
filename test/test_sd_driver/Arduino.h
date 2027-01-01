// Host stand-in for the parts of the ESP32 core, FatFs and ESP-IDF that
// lib/SD/src/sd_diskio.cpp needs. The other headers here just include this one.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <cstring>

#define ESP_IDF_VERSION_MAJOR 4
#define ARDUHAL_LOG_LEVEL_ERROR 1
#define ARDUHAL_LOG_LEVEL 1
#define log_e(...) ((void)0)
#define log_w(...) ((void)0)

#define LOW 0
#define HIGH 1
#define OUTPUT 1
#define MSBFIRST 1
#define SPI_MODE0 0

uint32_t millis();
void delay(uint32_t ms);
void digitalWrite(uint8_t pin, uint8_t level);
inline void pinMode(uint8_t, uint8_t) {}

// SPI bus, wired to the simulated card in test_sd_driver.cpp
struct SPISettings {
    SPISettings(uint32_t, uint8_t, uint8_t) {}
};

class SPIClass {
public:
    void beginTransaction(SPISettings) {}
    void endTransaction() {}
    uint8_t transfer(uint8_t out);
    void write(uint8_t out) { transfer(out); }
    void write16(uint16_t out) { transfer(out >> 8); transfer(out & 0xFF); }
    void writeBytes(const uint8_t* data, uint32_t size) { while (size--) transfer(*data++); }
    uint16_t transfer16(uint16_t out) {
        uint16_t high = transfer(out >> 8);
        return (high << 8) | transfer(out & 0xFF);
    }
    uint32_t transfer32(uint32_t out) {
        uint32_t high = transfer16(out >> 16);
        return (high << 16) | transfer16(out & 0xFFFF);
    }
    void transferBytes(const uint8_t* data, uint8_t* out, uint32_t size) {
        for (uint32_t i = 0; i < size; i++) out[i] = transfer(data ? data[i] : 0xFF);
    }
};

// ESP-IDF
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_ERR_INVALID_STATE 0x103

// FatFs
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
typedef unsigned int UINT;
typedef BYTE DSTATUS;
typedef enum { RES_OK, RES_ERROR, RES_WRPRT, RES_NOTRDY, RES_PARERR } DRESULT;
typedef int FRESULT;
struct FATFS {};
#define FR_OK 0
#define STA_NOINIT 0x01
#define STA_PROTECT 0x04
#define CTRL_SYNC 0
#define GET_SECTOR_COUNT 1
#define GET_SECTOR_SIZE 2
#define GET_BLOCK_SIZE 3
#define FF_VOLUMES 2
#define FF_MAX_SS 4096
#define FM_ANY 0x07

struct ff_diskio_impl_t {
    DSTATUS (*init)(uint8_t);
    DSTATUS (*status)(uint8_t);
    DRESULT (*read)(uint8_t, uint8_t*, DWORD, UINT);
    DRESULT (*write)(uint8_t, const uint8_t*, DWORD, UINT);
    DRESULT (*ioctl)(uint8_t, uint8_t, void*);
};

inline void ff_diskio_register(uint8_t, const ff_diskio_impl_t*) {}
inline esp_err_t ff_diskio_get_drive(uint8_t* drive) { *drive = 0; return ESP_OK; }
inline esp_err_t esp_vfs_fat_register(const char*, const char*, size_t, FATFS**) { return ESP_OK; }
inline esp_err_t esp_vfs_fat_unregister_path(const char*) { return ESP_OK; }
inline FRESULT f_mount(FATFS*, const char*, BYTE) { return FR_OK; }
inline FRESULT f_mkfs(const char*, BYTE, DWORD, void*, UINT) { return FR_OK; }
