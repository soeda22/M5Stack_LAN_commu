#include <Arduino.h>
#include <M5Unified.h>
#include <Wire.h>

void scanI2C() {
  byte error, address;
  int nDevices = 0;

  M5.Log.println("Scanning...");
  M5.Display.println("Scanning...");

  // 1から126までのアドレスをスキャン
  for (address = 1; address < 127; address++) {
    // 指定したアドレスに送信開始
    Wire.beginTransmission(address);
    // 送信終了時のエラーコードを取得
    error = Wire.endTransmission();

    if (error == 0) {
      // エラー0はデバイスが存在することを意味します
      M5.Log.printf("I2C device found at address 0x%02X\n", address);
      M5.Display.printf("Found: 0x%02X", address);

      // Core2の内部デバイスの既知のアドレス注釈
      if (address == 0x34) M5.Display.print(" (PMIC)");
      else if (address == 0x38) M5.Display.print(" (Touch)");
      else if (address == 0x51) M5.Display.print(" (RTC)"); // Core2 v1.1のBM8563
      else if (address == 0x68) M5.Display.print(" (IMU)"); 
      
      M5.Display.println();
      nDevices++;
    } else if (error == 4) {
      M5.Log.printf("Unknown error at address 0x%02X\n", address);
      M5.Display.printf("Error at 0x%02X\n", address);
    }
  }

  if (nDevices == 0) {
    M5.Log.println("No I2C devices found\n");
    M5.Display.println("No devices found.");
  } else {
    M5.Log.println("done\n");
    M5.Display.println("Done.\n");
  }
  
  M5.Display.println("---");
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  // ディスプレイ設定
  M5.Display.setTextSize(2);
  M5.Display.setTextScroll(true);
  M5.Display.println("I2C Scanner");

  // M5Stack Core2のGroveポート(Port A)は SDA:32, SCL:33 です。
  // M5Unifiedの初期化ですでにWireが始まっている場合もありますが、
  // 念のためピンを明示してWireを開始します。
  Wire.begin(32, 33);
}

void loop() {
  M5.update();
  
  // 画面をタップするか、5秒ごとに再スキャン
  if (M5.Touch.getDetail().wasClicked() || millis() % 5000 < 50) {
    scanI2C();
    delay(100); // 連続実行防止のウェイト
  }
}