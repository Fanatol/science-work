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

    Serial.println("Time_ms;Distance_cm");  // Заголовок для CSV
    delay(1000);
}

float getDistance() {
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long duration = pulseIn(ECHO_PIN, HIGH, 30000);
    if (duration == 0) return -1;
    return duration * 0.0343 / 2.0;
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
        digitalWrite(LED_GREEN, HIGH);  // Если далеко - зеленый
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
    float dist = getDistance();

    // Вывод в Serial (для сохранения в CSV)
    Serial.print(millis());
    Serial.print(";");
    Serial.println(dist, 2);

    updateIndicators(dist);

    delay(100);  // Замер 10 раз в секунду
}