
#define TINY_GSM_MODEM_SIM800

#include <SoftwareSerial.h>
#include <TinyGsmClient.h>

// Підключення GSM-модуля
SoftwareSerial gsmSerial(7, 8);
TinyGsm modem(gsmSerial);

// Номер отримувача (демонстраційний)
const char PHONE[] = "+380991234567";

// Підключення компонентів
const int PIR_PIN = 2;
const int TRIG_PIN = 3;
const int ECHO_PIN = 4;
const int GREEN_LED = 5;
const int RED_LED = 6;
const int BUZZER_PIN = 9;

// Налаштування системи
const float DISTANCE_LIMIT = 50.0;
const unsigned long SMS_INTERVAL = 30000;

unsigned long lastSMS = 0;
bool smsSent = false;
bool gsmReady = false;
bool alarmActive = false;

// Вимірювання відстані
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

void setup() {
  Serial.begin(9600);
  gsmSerial.begin(9600);

  pinMode(PIR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(GREEN_LED, LOW);
  digitalWrite(RED_LED, LOW);
  noTone(BUZZER_PIN);

  delay(1000);

  Serial.println("================================");
  Serial.println("ОХОРОННА СИСТЕМА ARDUINO");
  Serial.println("Столяр Олег | МТ-41");
  Serial.println("Варіант 4");
  Serial.println("================================");

  Serial.println("Ініціалізація GSM...");
  gsmReady = modem.init();

  if (gsmReady) {
    Serial.println("GSM: підключено");
  } else {
    Serial.println("GSM: помилка підключення");
  }

  digitalWrite(GREEN_LED, HIGH);
  Serial.println("Система під охороною");
}

void loop() {
  bool motion = digitalRead(PIR_PIN);
  float distance = getDistance();

  bool proximity =
    distance > 0 && distance < DISTANCE_LIMIT;

  bool danger = motion || proximity;

  Serial.print("Рух: ");
  Serial.print(motion ? "ТАК" : "НІ");

  Serial.print(" | Відстань: ");

  if (distance > 0) {
    Serial.print(distance, 1);
    Serial.print(" см");
  } else {
    Serial.print("немає сигналу");
  }

  Serial.print(" | Стан: ");
  Serial.println(danger ? "ТРИВОГА" : "ОХОРОНА");

  if (danger) {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER_PIN, 1800);

    if (!alarmActive) {
      Serial.println("УВАГА! Виявлено загрозу!");
      alarmActive = true;
    }

    if (gsmReady &&
        (!smsSent || millis() - lastSMS >= SMS_INTERVAL)) {

      Serial.println("Надсилання SMS...");

      bool success = modem.sendSMS(
        PHONE,
        "ALARM! Intrusion detected!"
      );

      if (success) {
        Serial.println("SMS відправлено!");
      } else {
        Serial.println("Помилка надсилання SMS");
      }

      lastSMS = millis();
      smsSent = true;
    }

  } else {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER_PIN);

    if (alarmActive) {
      Serial.println("Загроза усунена.");
      Serial.println("Система під охороною");
      alarmActive = false;
    }
  }

  delay(500);
}
