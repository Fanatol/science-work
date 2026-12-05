#include <Arduino.h>

// Пины и параметры схемы
const uint8_t POT_PIN = A0;     // Средний вывод потенциометра
const float V_REF = 5.0;        // Опорное напряжение АЦП, В
const uint16_t ADC_MAX = 1023;  // 10 бит
const float R_MAX_KOHM = 10.0;  // Номинал потенциометра, кОм

// Параметры серии
const uint16_t SAMPLES_PER_SERIES = 100;
const uint16_t SAMPLE_INTERVAL_MS = 100;  // 10 Гц

uint16_t sampleNum = 0;
unsigned long tStart = 0;

void setup() {
    Serial.begin(9600);
    Serial.println(F("=== Эксперимент: джиттер потенциометра ==="));
    Serial.println(F("Серия начинается через 3 с после старта."));
    Serial.println(F("N | t (мс) | n (ед. АЦП) | U (В) | R (кОм)"));
    Serial.println(F("----------------------------------------------------"));

    delay(3000);  // Пауза, чтобы успеть подготовить потенциометр
    tStart = millis();
}

void loop() {
    if (sampleNum >= SAMPLES_PER_SERIES) {
        return;  // Серия закончена
    }

    uint16_t n = analogRead(POT_PIN);  // Читаем чистый сигнал АЦП

    // Пересчет в физические величины для наглядности
    float u = n * V_REF / ADC_MAX;
    float r = R_MAX_KOHM * n / ADC_MAX;
    unsigned long t = millis() - tStart;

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