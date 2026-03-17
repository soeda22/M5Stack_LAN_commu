#include <Arduino.h>

#include <M5Unified.h>

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  M5.Display.setTextSize(2);
  M5.Display.fillScreen(BLACK);
  M5.Display.setCursor(0, 0);
  M5.Display.println("Loopback Test");
  M5.Display.println("Pin: 32(RX), 33(TX)");

  // 【修正点】Core2のPort Aに合わせてピンを変更
  // RX = 32 (白), TX = 33 (黄) と設定します
  Serial2.begin(9600);
}

void loop() {
  M5.update();
  
  // 1秒ごとに送信
  static uint32_t last_send = 0;
  if (millis() - last_send > 1000) {
    Serial2.print("A"); 
    // デバッグ用にPC側にも表示
    Serial.println("Sent: A");
    last_send = millis();
  }

  // 受信チェック
  if (Serial2.available()) {
    char c = Serial2.read();
    M5.Display.print(c); // 画面に A が出れば成功！
  }
}