#include <Arduino.h>
#include <M5Unified.h>
#include <SPI.h>

// Core2 SPI Pins
const int PIN_SPI_SCK  = 18;
const int PIN_SPI_MISO = 38;
const int PIN_SPI_MOSI = 23;

// User Wiring
const int PIN_ETH_CS   = 33; // ワイヤー接続
const int PIN_ETH_RST  = 0;  // ジャンパ接続

// ★追加: USBモジュールのCSピン
const int PIN_USB_CS   = 19; 

// W5500 Commands
const uint8_t W5500_COMMON_REG_BLOCK = 0x00;
const uint8_t W5500_READ_OP          = 0x00; // Read Access
const uint8_t W5500_VERSIONR_ADDR_H  = 0x00;
const uint8_t W5500_VERSIONR_ADDR_L  = 0x39; // Version Register Address

void setup() {
    auto cfg = M5.config();
    
    // 内蔵機能の無効化（スピーカーG0, マイクG34の使用を解除）
    cfg.internal_spk = false;
    cfg.internal_mic = false;
    M5.begin(cfg);

    // 外部電源のONと待機（すでに解決済みのアプローチ）
    M5.Power.setExtOutput(true);
    delay(2000); 

    M5.Display.setTextSize(2);
    M5.Display.println("SPI Raw Test");
    M5.Display.println("----------------");
    
    Serial.println("\n\n=== W5500 SPI Raw Test ===");

    // 1. SPIバス開始
    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, -1);
    
    // 2. ピン設定
    pinMode(PIN_ETH_CS, OUTPUT);
    digitalWrite(PIN_ETH_CS, HIGH); // Disable LAN CS initially

    // ★追加: USBモジュールのCSをHIGHにして通信ラインを妨害させない★
    pinMode(PIN_USB_CS, OUTPUT);
    digitalWrite(PIN_USB_CS, HIGH); // Disable USB CS initially

    pinMode(PIN_ETH_RST, OUTPUT);
    
    // 3. リセット動作
    Serial.print("Resetting W5500... ");
    digitalWrite(PIN_ETH_RST, LOW);
    delay(100);
    digitalWrite(PIN_ETH_RST, HIGH);
    delay(200); // 起動待ち
    Serial.println("Done.");

    // 4. 生のSPI通信でバージョンレジスタ(0x0039)を読む
    // W5500 Frame: [Addr H][Addr L][Control] -> [Data Read]
    
    // トランザクション開始
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0)); // 安全のため1MHzでテスト
    digitalWrite(PIN_ETH_CS, LOW); // CS Select

    // アドレス送信 (0x0039)
    SPI.transfer(W5500_VERSIONR_ADDR_H);
    SPI.transfer(W5500_VERSIONR_ADDR_L);
    
    // コントロールバイト送信
    // Block Select: 00000 (Common)
    // R/W: 0 (Read)
    // OpMode: 00 (VDM)
    // -> Binary: 00000 0 00 -> Hex: 0x00
    SPI.transfer(W5500_COMMON_REG_BLOCK); 

    // データ読み取り (ダミーデータを送って受信)
    uint8_t version = SPI.transfer(0x00);

    digitalWrite(PIN_ETH_CS, HIGH); // CS Deselect
    SPI.endTransaction();

    // 5. 結果表示
    Serial.printf("Read Value: 0x%02X\n", version);
    M5.Display.printf("Val: 0x%02X\n", version);

    if (version == 0x04) {
        M5.Display.setTextColor(GREEN);
        M5.Display.println("\n[SUCCESS]");
        M5.Display.println("W5500 Found!");
        Serial.println("SUCCESS: Chip is W5500 (ID=0x04). Wiring is correct.");
    } else if (version == 0x00 || version == 0xFF) {
        M5.Display.setTextColor(RED);
        M5.Display.println("\n[FAIL]");
        M5.Display.println("No Response");
        Serial.println("FAIL: Bus dead (0x00 or 0xFF). Check wiring/power.");
    } else {
        M5.Display.setTextColor(YELLOW);
        M5.Display.println("\n[UNKOWN]");
        Serial.println("WARNING: Something responded, but not W5500 ID.");
    }
}

void loop() {
    delay(1000);
}