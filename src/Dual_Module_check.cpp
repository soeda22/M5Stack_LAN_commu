#include <M5Unified.h>
#include <SPI.h>

// --- ピン設定 ---
// LANモジュール (W5500)
const int LAN_CS_PIN = 33;
const int LAN_RST_PIN = 0;

// USBモジュール (MAX3421E)
const int USB_CS_PIN = 19;

void setup() {
    auto cfg = M5.config();
    
    // --- 競合する内蔵機能の無効化 ---
    cfg.internal_spk = false; // G0 (LAN RST)
    cfg.internal_mic = false; // G34 (USB INT)
    M5.begin(cfg);

    // --- Core2の外部電源(5V)を明示的にONにし、チップ起動を待つ ---
    M5.Power.setExtOutput(true);
    delay(2000); 

    M5.Display.setTextSize(2);
    M5.Display.println("Dual Module Test");
    M5.Display.println("----------------");

    // --- SPIバスの初期化 (Core2の外部ピン) ---
    SPI.begin(18, 38, 23, -1);

    // --- 【超重要】両方の通信を確実にオフ(HIGH)にしておく ---
    pinMode(LAN_CS_PIN, OUTPUT);
    digitalWrite(LAN_CS_PIN, HIGH);
    pinMode(USB_CS_PIN, OUTPUT);
    digitalWrite(USB_CS_PIN, HIGH);

    // ==========================================
    // 1. LANモジュール(W5500)の確認 (Raw SPI方式)
    // ==========================================
    // リセット動作
    pinMode(LAN_RST_PIN, OUTPUT);
    digitalWrite(LAN_RST_PIN, LOW);
    delay(100);
    digitalWrite(LAN_RST_PIN, HIGH);
    delay(200);

    M5.Display.print("LAN(W5500): ");
    
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(LAN_CS_PIN, LOW); // LANを選択
    SPI.transfer(0x00); // アドレスH
    SPI.transfer(0x39); // アドレスL
    SPI.transfer(0x00); // コントロール(Read)
    uint8_t eth_rev = SPI.transfer(0x00); // データ受信
    digitalWrite(LAN_CS_PIN, HIGH); // LAN選択解除
    SPI.endTransaction();

    if (eth_rev == 0x04) {
        M5.Display.setTextColor(TFT_GREEN);
        M5.Display.println("OK! (0x04)");
    } else {
        M5.Display.setTextColor(TFT_RED);
        M5.Display.printf("NG... (0x%02X)\n", eth_rev);
    }
    M5.Display.setTextColor(TFT_WHITE);

    // ==========================================
    // 2. USBモジュール(MAX3421E)の確認 (Raw SPI方式)
    // ==========================================
    M5.Display.print("USB(MAX3421E): ");
    
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    digitalWrite(USB_CS_PIN, LOW);   // USBを選択
    SPI.transfer((18 << 3) | 0x00);  // レジスタ18 Readコマンド               
    uint8_t usb_rev = SPI.transfer(0x00); 
    digitalWrite(USB_CS_PIN, HIGH);  // USB選択解除
    SPI.endTransaction();

    if (usb_rev == 0x12 || usb_rev == 0x13) {
        M5.Display.setTextColor(TFT_GREEN);
        M5.Display.printf("OK! (Rev:%02X)\n", usb_rev);
    } else {
        M5.Display.setTextColor(TFT_RED);
        M5.Display.printf("NG... (0x%02X)\n", usb_rev);
    }
    M5.Display.setTextColor(TFT_WHITE);
}

void loop() {
    delay(1000);
}