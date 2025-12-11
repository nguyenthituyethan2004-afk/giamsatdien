/********* Thông tin Blynk *********/
#define BLYNK_TEMPLATE_ID "TMPL6s1CfCin9"
#define BLYNK_TEMPLATE_NAME "Điều khiển thiết bị"
#define BLYNK_AUTH_TOKEN "U53qWvJY7Mcev80a50Fs5mX-5aEGMgRp"

/********* Khai báo thư viện *********/
#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <SoftwareSerial.h>
#include <PZEM004Tv30.h>

/********* Thông tin WiFi *********/
char ssid[] = "Hana";
char pass[] = "vinhkien";

/********* Khai báo relay *********/
#define RELAY1 D1
#define RELAY2 D2
#define RELAY3 D5
#define RELAY4 D6

/********* Khai báo buzzer *********/
#define BUZZER D0   // Chân nối buzzer

/********* Khai báo PZEM *********/
// NodeMCU: D7 = RX, D8 = TX
SoftwareSerial pzemSW(D7, D8);
PZEM004Tv30 pzem(pzemSW);

WidgetLED LedConnect(V0);  // LED ảo Blynk báo trạng thái kết nối
unsigned long timeUpdate = 0;

// Biến ngưỡng năng lượng (Wh), mặc định 10 Wh
float energyThreshold = 10.0;

// Nhận ngưỡng từ Blynk (Slider/Numeric input V12)
BLYNK_WRITE(V12) {
  energyThreshold = param.asFloat();
  Serial.print("Ngưỡng năng lượng mới = ");
  Serial.print(energyThreshold);
  Serial.println(" Wh");
}

void setup() {
  Serial.begin(115200);
  delay(100);

  // Relay output
  pinMode(RELAY1, OUTPUT);
  pinMode(RELAY2, OUTPUT);
  pinMode(RELAY3, OUTPUT);
  pinMode(RELAY4, OUTPUT);

  // Tắt relay mặc định
  digitalWrite(RELAY1, HIGH);
  digitalWrite(RELAY2, HIGH);
  digitalWrite(RELAY3, HIGH);
  digitalWrite(RELAY4, HIGH);

  // Buzzer
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, HIGH);  // giả sử buzzer active low

  // Kết nối Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  Serial.println("ESP8266 + PZEM004T v3 + Blynk đã khởi động!");
}

void loop() {
  Blynk.run();

  // Cập nhật LED trạng thái 5 giây/lần
  if (millis() - timeUpdate > 1000) {
    if (LedConnect.getValue()) LedConnect.off();
    else LedConnect.on();
    timeUpdate = millis();

    // Đọc dữ liệu từ PZEM
    float voltage = pzem.voltage();
    float current = pzem.current();
    float power   = pzem.power();
    float energy  = pzem.energy();
    float freq    = pzem.frequency();
    float pf      = pzem.pf();

    // Debug Serial
    Serial.print("U="); Serial.print(voltage); Serial.print("V | I=");
    Serial.print(current); Serial.print("A | P=");
    Serial.print(power); Serial.print("W | E=");
    Serial.print(energy); Serial.print("Wh | f=");
    Serial.print(freq); Serial.print("Hz | PF=");
    Serial.println(pf);

    // Gửi dữ liệu lên Blynk
    Blynk.virtualWrite(V5, voltage);
    Blynk.virtualWrite(V6, current);
    Blynk.virtualWrite(V7, power);
    Blynk.virtualWrite(V8, energy);
    Blynk.virtualWrite(V9, freq);
    Blynk.virtualWrite(V10, pf);

    // ---- Kiểm tra cảnh báo năng lượng ----
    if (energy > energyThreshold) {
      digitalWrite(BUZZER, LOW); // bật còi (nếu buzzer active low)
      Blynk.logEvent("energy_alert", "⚡ Năng lượng tiêu thụ vượt ngưỡng!");
    } else {
      digitalWrite(BUZZER, HIGH); // tắt còi
    }
  }
}

/********* Sự kiện kết nối *********/
BLYNK_CONNECTED() {
  Blynk.syncAll();
}

/********* Xử lý nút bấm từ app *********/
BLYNK_WRITE(V1) { digitalWrite(RELAY1, param.asInt()); }
BLYNK_WRITE(V2) { digitalWrite(RELAY2, param.asInt()); }
BLYNK_WRITE(V3) { digitalWrite(RELAY3, param.asInt()); }
BLYNK_WRITE(V4) { digitalWrite(RELAY4, param.asInt()); }
