/*
*****************************************************************************
@file         Deneyap_SicaklikNemOlcer.cpp
@mainpage     Deneyap Temperature&Humidity SHTC3 Arduino library source file
@version      v2.0.1 (Stable)
@date         July 25, 2025
@brief        Final, stable and bug-fixed source code. This version resolves
              both I2C timeout and stack fault errors on new cores.
*****************************************************************************
*/
  
#include "Deneyap_SicaklikNemOlcer.h"

// Bu makro, eski ve yeni çekirdekler arasında ayrım yapmak için kullanılır.
#ifndef CORE_DK_VERSION
  #define CORE_DK_VERSION 0    // fallback
#endif

// Sensör komutları (çalışan kütüphaneden alınmıştır)
#define SHTC3_CMD_WAKE                             0x3517
#define SHTC3_CMD_SLEEP                            0xB098
#define SHTC3_CMD_SFT_RST                          0x805D
#define SHTC3_CMD_READ_ID                          0xEFC8 
#define SHTC3_CMD_MEASURE                          0x7CA2  // T first, Clock Stretching

// Constructor
TempHum::TempHum() {}

/**
  * @brief  I2C başlatma ve sensör kontrolü
**/
bool TempHum::begin(uint8_t address, TwoWire &wirePort) {
  _address = address;
  _wire = &wirePort; // Pointer'ı ata

  Wire.begin();
  
  // Sensörün yanıt verip vermediğini kontrol et
  Wire.beginTransmission(_address);
  if (Wire.endTransmission() == 0) {
     return true; // Cihaz bulundu
  }
  return false; // Cihaz bulunamadı
}

/**
  * @brief  Tüm ölçüm mantığını içeren merkezi ve özel fonksiyon.
  * @note   Bu fonksiyon, sonsuz döngü hatasını çözer.
**/
bool TempHum::_performMeasurement(float &temperature, float &humidity) {
  // 1. Sensörü uyandır
  _sendCommand(SHTC3_CMD_WAKE);
  delay(1); // Uyanması için zaman tanı

  // 2. Ölçüm komutunu gönder
  _sendCommand(SHTC3_CMD_MEASURE);
  delay(15); // ÖLÇÜM İÇİN BEKLEME ZORUNLUDUR (Datasheet ~12.1ms)

  // 3. 6 byte veri iste (Sıcaklık, CRC, Nem, CRC)
  if (Wire.requestFrom(_address, (uint8_t)6) != 6) {
    _sendCommand(SHTC3_CMD_SLEEP); // Hata durumunda bile uykuya gönder
    return false; // Beklenen sayıda byte gelmedi
  }
  
  // 4. Verileri ve CRC'leri oku (CRC'ler kullanılmıyor, sadece okunup atlanıyor)
  uint8_t t_msb = Wire.read();
  uint8_t t_lsb = Wire.read();
  Wire.read(); // Sıcaklık CRC'sini atla

  uint8_t h_msb = Wire.read();
  uint8_t h_lsb = Wire.read();
  Wire.read(); // Nem CRC'sini atla

  // 5. Güç tasarrufu için sensörü tekrar uyut
  _sendCommand(SHTC3_CMD_SLEEP);
  
  // 6. Ham veriyi gerçek değerlere dönüştür
  uint16_t rawT = ((uint16_t)t_msb << 8) | t_lsb;
  uint16_t rawH = ((uint16_t)h_msb << 8) | h_lsb;
    
  temperature = -45.0f + 175.0f * (rawT / 65535.0f);
  humidity = 100.0f * (rawH / 65535.0f);
    
  return true; // Başarılı
}

/**
  * @brief  Sıcaklık ve Nem değerlerini tek seferde okur
**/
bool TempHum::read(float &temperature, float &humidity) {
  return _performMeasurement(temperature, humidity);
}

/**
  * @brief  Sadece sıcaklık değerini okur
**/
float TempHum::getTempValue(void) {
  float t, h;
  if (_performMeasurement(t, h)) {
    return t;
  }
  return 130.0f; // Hata durumunda varsayılan hata değerini döndür
}

/**
  * @brief  Sadece nem değerini okur
**/
float TempHum::getHumValue(void) {
  float t, h;
  if (_performMeasurement(t, h)) {
    return h;
  }
  return 100.0f; // Hata durumunda varsayılan hata değerini döndür
}

/**
  * @brief  Sensörün ID'sini okur
**/
uint16_t TempHum::getReadID(void) {
  uint8_t buffer[2];
  _sendCommand(SHTC3_CMD_READ_ID);
  delay(1);
  if(Wire.requestFrom(_address, (uint8_t)2) != 2) return 0;
  buffer[0] = Wire.read();
  buffer[1] = Wire.read();
  return ((uint16_t)buffer[0] << 8) | buffer[1];
}

/**
  * @brief  Sensörü uyku moduna alır
**/
void TempHum::sleep(void) {
  _sendCommand(SHTC3_CMD_SLEEP); 
}

/**
  * @brief  Sensörü uyku modundan çıkarır
**/
void TempHum::wakeup(void) {
  _sendCommand(SHTC3_CMD_WAKE); 
  delay(1); // Uyanması için bekle
}

/**
  * @brief  Sensörü yazılımsal olarak resetler
**/
void TempHum::reset(void) {
  _sendCommand(SHTC3_CMD_SFT_RST);
  delay(1); // Reset sonrası kendine gelmesi için bekle
}

/**
  * @brief  Sensöre 16-bit komut gönderen özel fonksiyon
**/
void TempHum::_sendCommand(uint16_t cmd) {
  // Tüm I2C işlemleri, en stabil yöntem olan global 'Wire' üzerinden yapılır.
  Wire.beginTransmission(_address);
  Wire.write(cmd >> 8);
  Wire.write(cmd & 0xFF);
  Wire.endTransmission();
}