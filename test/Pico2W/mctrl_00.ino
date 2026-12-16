/*
 * Test 01: Pico 2 W response
 * Hardware: Raspberry Pi Pico 2 W
 * External components: None
 */

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
  delay(500);

  digitalWrite(LED_BUILTIN, LOW);
  delay(500);

  Serial.print("Pico OK | Time (ms): ");
  Serial.println(millis());
}
