#include <Arduino.h>
#include <M5Unified.h>

// WT931のボーレート
// ※ まずは 9600 で試し、文字化けや無反応なら 115200 に変更してください
#define WT931_BAUD 9600

// ピン定義 (M5Stack Core2 Port A)
// 白(White)  = GPIO 32 = RX
// 黄(Yellow) = GPIO 33 = TX
#define RX_PIN 32
#define TX_PIN 33

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);

  // PCのシリアルモニタ表示用
  Serial.begin(115200);

  // WT931との通信用
  // 第3引数: RX (受信ピン/白)
  // 第4引数: TX (送信ピン/黄)
  Serial2.begin(WT931_BAUD, SERIAL_8N1, RX_PIN, TX_PIN);

  // 画面表示
  M5.Display.setTextSize(2);
  M5.Display.fillScreen(BLACK);
  M5.Display.setCursor(0, 0);
  M5.Display.println("WT931 Connection");
  M5.Display.printf("RX:%d, TX:%d\n", RX_PIN, TX_PIN);
  M5.Display.println("----------------");
  M5.Display.println("Waiting data...");
}

void loop() {
  M5.update();

  // WT931からデータが来ているかチェック
  if (Serial2.available()) {
    uint8_t data = Serial2.read();

    // 1. PCのシリアルモニタにHEX表示 (55 51 ... と見えるはず)
    Serial.printf("%02X ", data);

    // 2. 改行のタイミング (0x55 がパケットの頭)
    if (data == 0x55) {
      Serial.println(); 
    }

    // 3. M5Stackの画面に反応を表示
    // ヘッダ(0x55)が来た時だけドットを打つ
    if (data == 0x55) {
      M5.Display.print(".");
      
      // 画面がいっぱいになったらクリア
      if (M5.Display.getCursorY() > 220) {
        M5.Display.fillScreen(BLACK);
        M5.Display.setCursor(0, 0);
        M5.Display.println("Receiving...");
      }
    }
  }
}