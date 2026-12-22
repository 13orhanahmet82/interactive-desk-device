// DeskBuddy • 1. adım | Arduino Uno R3 ve HC-SR04
// VCC -> 5V, GND -> GND, TRIG -> D7, ECHO -> D8
const byte TRIG_PIN = 7;
const byte ECHO_PIN = 8;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
}

void loop() {
  // 1. Sensöre ölçümü başlatmasını söyle.
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 2. Sesin gidiş-dönüş süresini mikrosaniye olarak ölç.
  // 30 ms içinde darbe tamamlanmazsa pulseIn sıfır döndürür.
  unsigned long echoUs = pulseIn(ECHO_PIN, HIGH, 30000UL);
  float distanceCm = echoUs / 58.0f;

  // 3. Geçersiz ölçümü sıfır santimetre olarak yorumlama.
  if (distanceCm < 2 || distanceCm > 400) {
    Serial.println(F("Gecerli olcum yok"));
  } else {
    Serial.print(distanceCm, 1);
    Serial.println(F(" cm"));
  }
  delay(200);
}
