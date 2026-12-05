/*
*****************************************************************************
@file         Deneyap_SicaklikNemOlcer.h
@mainpage     Deneyap Temperature&Humidity SHTC3 Arduino library header file
@version      v2.0.1 (Stable)
@date         July 25, 2025
@brief        This file contains all function prototypes and macros for the
              final, stable Deneyap Temperature&Humidity SHTC3 Arduino library.
*****************************************************************************
*/

#ifndef _DENEYAP_SICAKLIK_NEM_OLCER_H_
#define _DENEYAP_SICAKLIK_NEM_OLCER_H_

#include <Arduino.h>
#include <Wire.h>

#define SHTC3_ADDR 0x70

class TempHum {
  public:
    // Constructor
    TempHum();

    // Ana başlatma fonksiyonu
    bool begin(uint8_t address = SHTC3_ADDR, TwoWire &wirePort = Wire);
    
    bool read(float &temperature, float &humidity);
    float getTempValue(void);
    float getHumValue(void);
    
    uint16_t getReadID(void);
    void sleep(void);
    void wakeup(void);
    void reset(void);                            
  
  private:
    uint8_t _address;
    TwoWire* _wire;
    
    // Tüm alt seviye I2C komutlarını gönderen özel fonksiyon
    void _sendCommand(uint16_t cmd);
    
    bool _performMeasurement(float &temperature, float &humidity);
};

#endif // End of header file