#include <PDM.h>
#include <math.h>

int16_t samples[256];

void setup() {
  Serial.begin(115200);
  delay(2000);

  PDM.setCLK(10);
  PDM.setDIN(11);

  if (PDM.begin(1, 24000) <= 0) {
    while (true) delay(1000);
  }
}

void loop() {
  if (PDM.available() > 0) {
    int bytes = PDM.read(samples, sizeof(samples));
    int n = bytes / sizeof(int16_t);

    if (n < 2) return;

    double sum = 0;
    double sumSq = 0;

    for (int i = 0; i < n; i++) {
      double x = samples[i];
      sum += x;
      sumSq += x * x;
    }

    double mean = sum / n;
    double rms = sqrt(fmax(0.0, sumSq / n - mean * mean));

    Serial.println(rms);
  }
}
