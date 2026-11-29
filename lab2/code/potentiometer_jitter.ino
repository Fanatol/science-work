#include <Arduino.h>

// --- Пины и параметры схемы ---
const uint8_t POT_PIN = A0;     // средний вывод потенциометра
const float V_REF = 5.0;        // опорное напряжение АЦП, В
const uint16_t ADC_MAX = 1023;  // разрядность 10 бит: 0..1023
const float R_MAX_KOHM = 10.0;  // номинал потенциометра, кОм

// --- Параметры серии ---
const uint16_t SAMPLES_PER_SERIES = 100;  // замеров в серии
const uint16_t SAMPLE_INTERVAL_MS = 100;  // 10 Гц, как договаривались

uint16_t sampleNum = 0;
unsigned long tStart = 0;

void setup() {
    Serial.begin(9600);
    Serial.println(F("=== Эксперимент: джиттер потенциометра ==="));
    Serial.println(F("Серия начинается через 3 с после старта."));
    Serial.println(F("N | t (мс) | n (ед. АЦП) | U (В) | R (кОм)"));
    Serial.println(F("----------------------------------------------------"));
    delay(3000);  // пауза, чтобы успеть занять позицию (статика/ступень)
    tStart = millis();
}

void loop() {
    if (sampleNum >= SAMPLES_PER_SERIES) {
        return;  // серия закончена — данные дальше не пишем
    }

    // Сырой отсчёт без усреднения: объект исследования — сам шум АЦП
    uint16_t n = analogRead(POT_PIN);

    float u = n * V_REF / ADC_MAX;        // напряжение на средней ножке, В
    float r = R_MAX_KOHM * n / ADC_MAX;   // сопротивление плеча, кОм
    unsigned long t = millis() - tStart;  // время от начала серии, мс

    sampleNum++;

    Serial.print(sampleNum);
    Serial.print(F(" | "));
    Serial.print(t);
    Serial.print(F(" | "));
    Serial.print(n);
    Serial.print(F(" | "));
    Serial.print(u, 3);
    Serial.print(F(" | "));
    Serial.println(r, 2);

    delay(SAMPLE_INTERVAL_MS);
}
