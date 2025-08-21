#include <WiFi.h>
#include <WebServer.h>

// ====================== WiFi cấu hình ======================
const char* ssid     = "YourWiFi";       // Tên WiFi
const char* password = "YourPassword";   // Mật khẩu WiFi

// ====================== Chân phần cứng ======================
const int irPins[4]  = {33, 32, 35, 34}; // 4 cảm biến hồng ngoại (PIR)
const int ledPins[4] = {4, 5, 16, 17};   // 4 đèn LED điều khiển

// ====================== Biến trạng thái ======================
bool ledState[4] = {false, false, false, false}; // Trạng thái LED
bool autoMode    = true;                         // Mặc định: Auto Mode

// ====================== Web Server ======================
WebServer server(80);

// ====================== Giao diện Web ======================
void handleRoot() {
  String html = "<h1>IoT Lighting System</h1>";
  html += "<p><b>Chế độ hiện tại:</b> " + String(autoMode ? "Tự động" : "Thủ công") + "</p>";
  html += "<a href='/toggleMode'>Chuyển chế độ</a><br><br>";

  for (int i = 0; i < 4; i++) {
    html += "LED " + String(i + 1) + ": " + (ledState[i] ? "ON" : "OFF");
    html += " <a href='/led" + String(i) + "'>Toggle</a><br>";
  }

  server.send(200, "text/html", html);
}

// Chuyển đổi chế độ Auto ↔ Manual
void handleToggleMode() {
  autoMode = !autoMode;
  server.sendHeader("Location", "/");
  server.send(303);
}

// Bật/Tắt LED thủ công
void handleToggleLED(int index) {
  if (!autoMode) { // Chỉ cho phép khi Manual Mode
    ledState[index] = !ledState[index];
    digitalWrite(ledPins[index], ledState[index]);
  }
  server.sendHeader("Location", "/");
  server.send(303);
}

// ====================== Setup ======================
void setup() {
  Serial.begin(115200);

  // Cấu hình chân
  for (int i = 0; i < 4; i++) pinMode(irPins[i], INPUT);
  for (int i = 0; i < 4; i++) pinMode(ledPins[i], OUTPUT);

  // Test LED sáng trong 1 giây
  for (int i = 0; i < 4; i++) digitalWrite(ledPins[i], HIGH);
  delay(1000);
  for (int i = 0; i < 4; i++) digitalWrite(ledPins[i], LOW);

  // Kết nối WiFi
  WiFi.begin(ssid, password);
  Serial.print("Đang kết nối WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nĐã kết nối WiFi!");
  Serial.print("Địa chỉ IP: ");
  Serial.println(WiFi.localIP());

  // Khai báo route Web
  server.on("/", handleRoot);
  server.on("/toggleMode", handleToggleMode);
  for (int i = 0; i < 4; i++) {
    server.on("/led" + String(i), [i]() { handleToggleLED(i); });
  }

  // Bắt đầu WebServer
  server.begin();
}

// ====================== Loop ======================
void loop() {
  server.handleClient();

  if (autoMode) {
    for (int i = 0; i < 4; i++) {
      int sensorValue = digitalRead(irPins[i]);

      Serial.print("Cảm biến IR "); 
      Serial.print(i + 1);
      Serial.print(": "); 
      Serial.println(sensorValue);

      // PIR thường LOW = phát hiện chuyển động
      if (sensorValue == LOW) {
        digitalWrite(ledPins[i], HIGH);
        ledState[i] = true;
      } else {
        digitalWrite(ledPins[i], LOW);
        ledState[i] = false;
      }
    }
  }
}
