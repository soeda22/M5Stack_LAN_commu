#include <Arduino.h>
#include <M5Unified.h>
#include <Wire.h>
#include "REG.h"
#include "wit_c_sdk.h"

// 発見されたI2Cアドレスを指定
#define I2C_ADDR 0x50

// 更新フラグ
static volatile char s_cDataUpdate = 0;

// プロトタイプ宣言
static int32_t I2C_Write(uint8_t addr, uint8_t reg, uint8_t *data, uint32_t len);
static int32_t I2C_Read(uint8_t addr, uint8_t reg, uint8_t *data, uint32_t len);
static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum);
static void Delayms(uint16_t ucMs);

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  M5.Display.setTextSize(2);
  M5.Display.println("WitMotion I2C Reader");
  M5.Display.printf("Addr: 0x%02X\n", I2C_ADDR);
  
  Serial.begin(115200);

  // I2Cバスの開始
  // ※M5Stack Basic/Gray/Core2等はデフォルト(SDA=21, SCL=22)でOK
  // ※AtomやStampなどピンが違う場合は Wire.begin(SDA_PIN, SCL_PIN) としてください
  Wire.begin(); 

  // SDK初期化：プロトコルをI2C、アドレスを0x05に設定
  WitInit(WIT_PROTOCOL_I2C, I2C_ADDR);
  
  // I2C用関数とコールバックを登録
  WitI2cFuncRegister(I2C_Write, I2C_Read);
  WitRegisterCallBack(SensorDataUpdata);
  WitDelayMsRegister(Delayms);

  Serial.println("WitMotion Initialized");
}

float fAcc[3], fGyro[3], fAngle[3];

void loop() {
  M5.update();

  // I2Cはポーリング方式なので、必要なデータを毎回リクエストします
  // 1. 加速度 (AX, AY, AZ) を要求
  WitReadReg(AX, 3);
  delay(5); // 通信安定のための短いウェイト

  // 2. 角速度 (GX, GY, GZ) を要求
  WitReadReg(GX, 3);
  delay(5);

  // 3. 角度 (Roll, Pitch, Yaw) を要求
  WitReadReg(Roll, 3);
  delay(5);

  // データが更新されていたら処理
  if (s_cDataUpdate) {
    
    // SDKのバッファ(sReg)から値を取り出して物理量に変換
    for (int i = 0; i < 3; i++) {
      fAcc[i] = sReg[AX + i] / 32768.0f * 16.0f;
      fGyro[i] = sReg[GX + i] / 32768.0f * 2000.0f;
      fAngle[i] = sReg[Roll + i] / 32768.0f * 180.0f;
    }

    // 画面表示 (角度更新時のみ更新してチラツキ防止)
    // Roll, Pitch, Yaw (Heading)
    M5.Display.setCursor(0, 60);
    M5.Display.printf("Roll : %6.2f\n", fAngle[0]);
    M5.Display.printf("Pitch: %6.2f\n", fAngle[1]);
    M5.Display.printf("Yaw  : %6.2f\n", fAngle[2]);
    
    // シリアルモニタ用 (デバッグ)
    // Serial.printf("Ang: %.2f, %.2f, %.2f\n", fAngle[0], fAngle[1], fAngle[2]);

    s_cDataUpdate = 0;
  }
}

// -------------------------------------------------------------------------
// SDKから呼び出される I2C 読み書き関数
// -------------------------------------------------------------------------

// 書き込み関数
static int32_t I2C_Write(uint8_t addr, uint8_t reg, uint8_t *data, uint32_t len) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(data, len);
  if (Wire.endTransmission() != 0) {
    return 0; // 失敗
  }
  return 1; // 成功
}

// 読み込み関数
static int32_t I2C_Read(uint8_t addr, uint8_t reg, uint8_t *data, uint32_t len) {
  // 1. レジスタアドレスを指定
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission() != 0) {
    return 0; // エラー
  }
  
  // 2. データを要求
  Wire.requestFrom(addr, (uint8_t)len);
  int i = 0;
  while (Wire.available() && i < len) {
    data[i++] = Wire.read();
  }
  
  if (i != len) return 0; // 要求数受信できなかった場合エラー
  return 1; // 成功
}

static void Delayms(uint16_t ucMs) {
  delay(ucMs);
}

static void SensorDataUpdata(uint32_t uiReg, uint32_t uiRegNum) {
  // データを受信するたびに呼ばれる。
  // ここではシンプルにフラグだけ立てて、メインループで処理させる。
  s_cDataUpdate = 1;
}