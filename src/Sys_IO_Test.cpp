#include <Arduino.h>
#include <M5Unified.h>

int count = 0;

void setup() {
    // M5Unifiedの初期化設定
    auto cfg = M5.config();
    M5.begin(cfg);

    // 画面の初期設定
    M5.Display.setTextSize(3);       // 文字サイズ
    M5.Display.setTextColor(WHITE);  // 文字色
    M5.Display.fillScreen(BLUE);     // 背景色（青）
    
    // 画面への表示
    M5.Display.setCursor(10, 10);
    M5.Display.println("Core2 v1.1");
    M5.Display.println("Write Test OK!");

    // シリアルモニタへの出力（PC側で確認）
    Serial.println("--- Setup Complete ---");
}

void loop() {
    // ボタンやタッチの状態を更新（必須）
    M5.update();

    // 1秒ごとにカウントを表示
    static unsigned long lastTime = 0;
    if (millis() - lastTime > 1000) {
        lastTime = millis();
        count++;
        
        // 画面の部分書き換え（ちらつき防止のためfillRectで消してから書く）
        M5.Display.fillRect(10, 100, 200, 40, M5.Display.getBaseColor());
        M5.Display.setCursor(10, 100);
        M5.Display.printf("Count: %d", count);
        
        // シリアルへも送信
        Serial.printf("Loop count: %d\n", count);
    }

    // 画面がタッチされたら背景色を変更
    if (M5.Touch.getDetail().wasPressed()) {
        M5.Display.fillScreen(BLACK);
        M5.Display.setCursor(10, 10);
        M5.Display.println("Touched!");
        Serial.println("Screen Touched!");
        
        // 少し待ってから元の色に戻すなど
        delay(200);
        M5.Display.fillScreen(BLUE);
        M5.Display.setCursor(10, 10);
        M5.Display.println("Core2 v1.1");
    }
}