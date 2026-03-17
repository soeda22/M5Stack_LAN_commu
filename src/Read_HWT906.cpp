#include <M5Unified.h>
#include <SPI.h>
#include <Ethernet.h>

// --- USB Host ライブラリ ---
#include <Usb.h>
#include <usbhub.h>
#include <cdcch340.h>

const int LAN_CS_PIN = 33;
const int LAN_RST_PIN = 0;
const int USB_CS_PIN = 19;

USB Usb;
USBHub Hub(&Usb);

// 初期化は何もしない（メインループでスキャンするため）
class CH340Async : public CH340AsyncOper {
public:
    uint8_t OnInit(CH340 *pch340) { return 0; }
};
CH340Async ch340Async;
CH340 ch340(&Usb, &ch340Async);

uint8_t rx_buffer[64];
uint8_t wit_packet[11];
int wit_index = 0;

float latest_ax = 0, latest_ay = 0, latest_az = 0;
float latest_wx = 0, latest_wy = 0, latest_wz = 0;
uint32_t packet_count = 0;      
uint32_t total_bytes_rcvd = 0;  
unsigned long last_draw_time = 0;

// --- スキャナー用変数 ---
int test_baud[] = {921600, 115200, 9600};
int test_step = 0;
unsigned long last_step_time = 0;

void parse_witmotion_packet(uint8_t* packet) {
    if (packet[0] != 0x55) return;
    uint8_t checksum = 0;
    for (int i = 0; i < 10; i++) checksum += packet[i];
    if (checksum != packet[10]) return; 

    uint8_t type = packet[1];
    auto get_short = [](uint8_t* data, int idx) -> int16_t {
        return (int16_t)(data[idx] | (data[idx + 1] << 8));
    };

    if (type == 0x51) { 
        latest_ax = (get_short(packet, 2) / 32768.0f * 16.0f) * 9.80665f;
        latest_ay = (get_short(packet, 4) / 32768.0f * 16.0f) * 9.80665f;
        latest_az = (get_short(packet, 6) / 32768.0f * 16.0f) * 9.80665f;
        packet_count++;
    } else if (type == 0x52) { 
        latest_wx = (get_short(packet, 2) / 32768.0f * 2000.0f) * (PI / 180.0f);
        latest_wy = (get_short(packet, 4) / 32768.0f * 2000.0f) * (PI / 180.0f);
        latest_wz = (get_short(packet, 6) / 32768.0f * 2000.0f) * (PI / 180.0f);
        packet_count++;
    }
}

void setup() {
    auto cfg = M5.config();
    cfg.internal_spk = false; 
    cfg.internal_mic = false; 
    M5.begin(cfg);

    M5.Power.setExtOutput(true);
    delay(2000); 

    pinMode(LAN_CS_PIN, OUTPUT);
    digitalWrite(LAN_CS_PIN, HIGH);
    pinMode(USB_CS_PIN, OUTPUT);
    digitalWrite(USB_CS_PIN, HIGH);

    SPI.begin(18, 38, 23, -1);

    pinMode(LAN_RST_PIN, OUTPUT);
    digitalWrite(LAN_RST_PIN, LOW);
    delay(100);
    digitalWrite(LAN_RST_PIN, HIGH);
    delay(200);
    Ethernet.init(LAN_CS_PIN);

    M5.Display.setTextSize(2);
    M5.Display.println("HWT906 Auto Scanner");
    M5.Display.println("-----------------");

    if (Usb.Init() == -1) {
        M5.Display.setTextColor(TFT_RED);
        M5.Display.println("USB Host Init FAIL!");
        while (1) delay(100);
    }
}

void loop() {
    M5.update();
    Usb.Task(); 

    uint8_t usb_state = Usb.getUsbTaskState();

    if (usb_state == 0x90 && ch340.isReady()) { 
        
        // --- 3秒ごとに設定を切り替えてスキャン ---
        // (初回はすぐに実行されるように millis() との比較を行う)
        if (millis() - last_step_time > 3000 || last_step_time == 0) {
            last_step_time = millis();
            
            // 次の設定を計算
            int b_idx = (test_step / 4) % 3;
            uint32_t baud = test_baud[b_idx];
            
            uint8_t dtr = (test_step % 4) & 0x01;
            uint8_t rts = ((test_step % 4) >> 1) & 0x01;

            uint8_t mcr = 0;
            if (dtr) mcr |= CH340_BIT_DTR;
            if (rts) mcr |= CH340_BIT_RTS;

            // CH340に設定を送信
            linecoding lc;
            lc.baud_rate = baud;
            lc.mcr = mcr;
            lc.msr = 0;
            lc.lcr = CH340_LCR_CS8 | CH340_LCR_ENABLE_RX | CH340_LCR_ENABLE_TX;
            ch340.Configure(&lc);

            // ★ 設定が切り替わったので、前のゴミデータやカウントをリセット
            total_bytes_rcvd = 0;
            packet_count = 0;
            wit_index = 0;

            // 画面上部に現在のテスト設定を表示
            M5.Display.fillRect(0, 40, 320, 60, BLACK);
            M5.Display.setCursor(0, 40);
            M5.Display.setTextColor(TFT_YELLOW);
            M5.Display.printf("Testing [%d/12]\n", (test_step % 12) + 1);
            M5.Display.printf("Baud: %d bps\n", baud);
            M5.Display.printf("DTR: %d, RTS: %d\n", dtr, rts);
            M5.Display.setTextColor(TFT_WHITE);
            
            test_step++;
        }

        // --- データ受信 ---
        uint16_t rcvd = sizeof(rx_buffer);
        uint8_t rcode = ch340.RcvData(&rcvd, rx_buffer);

        // データが届いた場合のみパース処理
        if (rcode == 0 && rcvd > 0) {
            total_bytes_rcvd += rcvd; 
            for (int i = 0; i < rcvd; i++) {
                wit_packet[wit_index++] = rx_buffer[i];
                if (wit_index == 1 && wit_packet[0] != 0x55) {
                    wit_index = 0; 
                } else if (wit_index == 11) {
                    parse_witmotion_packet(wit_packet);
                    wit_index = 0; 
                }
            }
        }
    }

    // --- 描画処理 (100msに1回) ---
    if (millis() - last_draw_time > 100) {
        last_draw_time = millis();
        
        M5.Display.fillRect(0, 110, 320, 130, BLACK);
        M5.Display.setCursor(0, 110);
        
        // USBが抜けている時などの警告表示
        if (usb_state != 0x90 || !ch340.isReady()) {
            M5.Display.setTextColor(TFT_RED);
            M5.Display.println("CH340 NOT Ready!");
            M5.Display.setTextColor(TFT_WHITE);
        } else {
            M5.Display.setTextColor(TFT_GREEN);
            M5.Display.println("CH340 Connected.");
            M5.Display.setTextColor(TFT_WHITE);
        }
        
        M5.Display.printf("Bytes: %d\n", total_bytes_rcvd); 
        M5.Display.printf("Packets: %d\n", packet_count); 
        M5.Display.printf("Acc: %5.1f, %5.1f, %5.1f\n", latest_ax, latest_ay, latest_az);
        M5.Display.printf("Gyr: %5.1f, %5.1f, %5.1f\n", latest_wx, latest_wy, latest_wz);
    }
}