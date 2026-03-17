#include <Arduino.h>
#include <M5Unified.h>
#include <SPI.h>
#include <Ethernet.h>
#include <EthernetUdp.h> // UDP通信用

// -------------------------------------------------
// ハードウェア設定 (Core2 + LAN Module 13.2)
// -------------------------------------------------
const int PIN_SPI_SCK  = 18;
const int PIN_SPI_MISO = 38;
const int PIN_SPI_MOSI = 23;
const int PIN_ETH_CS   = 33; // ワイヤー接続 (G33)
const int PIN_ETH_RST  = 0;  // ジャンパ接続 (G0)
const int PIN_ETH_INT  = 35; 

// -------------------------------------------------
// ネットワーク設定 (固定IP)
// -------------------------------------------------
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 20);      // M5StackのIP
IPAddress myDns(192, 168, 1, 1);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

// 通信ポート
unsigned int localPort = 8888;
EthernetUDP Udp;
char packetBuffer[UDP_TX_PACKET_MAX_SIZE]; // 受信バッファ

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);

    // リセット動作
    pinMode(PIN_ETH_RST, OUTPUT);
    digitalWrite(PIN_ETH_RST, LOW);
    delay(100);
    digitalWrite(PIN_ETH_RST, HIGH);
    delay(200);

    SPI.begin(PIN_SPI_SCK, PIN_SPI_MISO, PIN_SPI_MOSI, -1);
    Ethernet.init(PIN_ETH_CS);

    M5.Display.setTextSize(2);
    M5.Display.println("Direct Link Test");
    
    // 固定IPで開始 (DHCPを使わない)
    Ethernet.begin(mac, ip, myDns, gateway, subnet);

    // UDP開始
    Udp.begin(localPort);

    // 自分のIPを表示
    M5.Display.println("\n[Ready]");
    M5.Display.print("My IP: ");
    M5.Display.println(Ethernet.localIP());
    M5.Display.printf("Port: %d\n", localPort);
}

void loop() {
    M5.update();

    // データが来ているか確認
    int packetSize = Udp.parsePacket();
    if (packetSize) {
        // バッファに読み込み
        // ※セキュリティのため、読み込む前にバッファを0でクリアしておくと安全です
        memset(packetBuffer, 0, UDP_TX_PACKET_MAX_SIZE);
        Udp.read(packetBuffer, UDP_TX_PACKET_MAX_SIZE);

        // --------------------------------------------------
        // 画面表示の更新処理 (ここを修正)
        // --------------------------------------------------
        
        // 1. 文字を表示するエリアを黒で塗りつぶして消す
        // 引数: (x, y, 幅, 高さ, 色)
        // Core2の横幅は320px。文字サイズ2なので高さ30pxほど確保すれば十分です
        M5.Display.fillRect(0, 100, 320, 30, BLACK); 

        // 2. カーソル位置をリセットして書き込む
        M5.Display.setCursor(0, 100);
        M5.Display.print("Received: ");
        M5.Display.println(packetSize);

        // 受信メッセージの表示エリアも同様にクリア
        M5.Display.fillRect(0, 130, 320, 30, BLACK);
        
        M5.Display.setCursor(0, 130);
        M5.Display.println(packetBuffer);
        // --------------------------------------------------

        // シリアルモニタへの出力
        Serial.printf("From %s : %s\n", Udp.remoteIP().toString().c_str(), packetBuffer);

        // 送り返す (Echo)
        Udp.beginPacket(Udp.remoteIP(), Udp.remotePort());
        Udp.write("M5: ");
        Udp.write(packetBuffer, packetSize);
        Udp.endPacket();
    }
}