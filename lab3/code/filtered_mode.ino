const uint8_t TRIG_PIN = 9;
const uint8_t ECHO_PIN = 10;
const uint8_t BUZZER_PIN = 8;
const uint8_t LED_GREEN = 3;
const uint8_t LED_YELLOW = 4;
const uint8_t LED_RED = 5;

unsigned long lastBeepTime = 0;
bool buzzerState = false;

void setup() {
    Serial.begin(9600);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_RED, OUTPUT);

    Serial.println("Time_ms;Filtered_Distance_cm");  // Заголовок для CSV
    delay(1000);
}

float getRawDistance() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    if (duration == 0) return -1;
    return duration * 0.0343 / 2.0;
}

float getFilteredDistance() {
    float samples[5];
    int validCount = 0;

    for (int i = 0; i < 5; i++) {
        float d = getRawDistance();
        if (d > 0) {
            samples[validCount] = d;
            validCount++;
        }
        delay(10);
    }

    if (validCount == 0) return -1;

    // Сортировка пузырьком
    for (int i = 0; i < validCount - 1; i++) {
        for (int j = i + 1; j < validCount; j++) {
            if (samples[i] > samples[j]) {
                float temp = samples[i];
                samples[i] = samples[j];
                samples[j] = temp;
            }
        }
    }

    return samples[validCount / 2];  // Медиана
}

void updateIndicators(float dist) {
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, LOW);

    unsigned long currentMillis = millis();
    int beepInterval = 0;

    if (dist > 0 && dist < 30) {
        if (dist < 10) {
            digitalWrite(LED_RED, HIGH);
            beepInterval = 50;
        } else if (dist < 20) {
            digitalWrite(LED_YELLOW, HIGH);
            beepInterval = 200;
        } else {
            digitalWrite(LED_GREEN, HIGH);
            beepInterval = 0;
        }
    } else {
        digitalWrite(LED_GREEN, HIGH);
    }

    if (beepInterval > 0) {
        if (currentMillis - lastBeepTime >= beepInterval) {
            lastBeepTime = currentMillis;
            buzzerState = !buzzerState;
            if (buzzerState)
                tone(BUZZER_PIN, 1000);
            else
                noTone(BUZZER_PIN);
        }
    } else {
        noTone(BUZZER_PIN);
        buzzerState = false;
    }
}

void loop() {
    float dist = getFilteredDistance();

    Serial.print(millis());
    Serial.print(";");
    Serial.println(dist, 2);

    updateIndicators(dist);

    // Пауза не нужна, так как 5 замеров с паузами по 10мс сами дают задержку ~50-60мс
}