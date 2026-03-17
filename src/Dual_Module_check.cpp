#include <M5Unified.h>
#include <SPI.h>
#include <Ethernet.h>

// --- ピン設定 ---
// LANモジュール (W5500)
const int LAN_CS_PIN = 33;
const int LAN_RST_PIN = 0;

// USBモジュール (MAX3421E)
const int USB_CS_PIN = 19;
// const int USB_INT_PIN = 34; // 今回の初期化確認ではINTは使用しませんが、結線はそのままにしてください

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Display.setTextSize(2);
    M5.Display.println("Dual Module Test");
    M5.Display.println("----------------");

    // --- SPIバスの初期化 (Core2の外部ピン) ---
    // Core2の標準SPIピン: SCK=18, MISO=38, MOSI=23
    SPI.begin(18, 38, 23, -1);

    // --- CSピンを初期化 (両方HIGHにして通信をオフにしておく) ---
    pinMode(LAN_CS_PIN, OUTPUT);
    digitalWrite(LAN_CS_PIN, HIGH);
    pinMode(USB_CS_PIN, OUTPUT);
    digitalWrite(USB_CS_PIN, HIGH);

    // --- 1. LANモジュール(W5500)の確認 ---
    // リセット処理
    pinMode(LAN_RST_PIN, OUTPUT);
    digitalWrite(LAN_RST_PIN, LOW);
    delay(10);
    digitalWrite(LAN_RST_PIN, HIGH);
    delay(100);

    // EthernetライブラリにCSピンを教えてハードウェアを確認
    Ethernet.init(LAN_CS_PIN);
    M5.Display.print("LAN(W5500): ");
    if (Ethernet.hardwareStatus() == EthernetW5500) {
        M5.Display.setTextColor(TFT_GREEN);
        M5.Display.println("OK!");
    } else {
        M5.Display.setTextColor(TFT_RED);
        M5.Display.println("NG...");
    }
    M5.Display.setTextColor(TFT_WHITE);

    // --- 2. USBモジュール(MAX3421E)の確認 ---
    M5.Display.print("USB(MAX3421E): ");
    
    // SPI通信の設定 (1MHz, MSBFIRST, SPI_MODE0)
    SPI.beginTransaction(SPISettings(1000000, MSBFIRST, SPI_MODE0));
    
    // MAX3421EのREVISIONレジスタ(Register 18)を読み込むコマンド
    // フォーマット: (Register_Number << 3) | 0x00(Read)
    uint8_t cmd = (18 << 3) | 0x00; // 0x90
    
    digitalWrite(USB_CS_PIN, LOW);   // USBモジュールを選択
    SPI.transfer(cmd);               // コマンド送信
    uint8_t rev = SPI.transfer(0x00); // 結果を受信
    digitalWrite(USB_CS_PIN, HIGH);  // 選択解除
    
    SPI.endTransaction();

    // MAX3421Eの正常なリビジョン番号は通常 0x12 または 0x13 です
    if (rev == 0x12 || rev == 0x13) {
        M5.Display.setTextColor(TFT_GREEN);
        M5.Display.printf("OK! (Rev:%02X)\n", rev);
    } else {
        M5.Display.setTextColor(TFT_RED);
        M5.Display.printf("NG... (0x%02X)\n", rev);
    }
    M5.Display.setTextColor(TFT_WHITE);
}

void loop() {
    delay(1000);
}