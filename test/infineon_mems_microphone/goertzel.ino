#include <PDM.h>
#include <math.h>

constexpr int FS = 24000;
constexpr int N = FS * 2;

constexpr int NF = 5;
const float freq[NF] = {6, 10, 20, 50, 100};

float coeff[NF];
float s1[NF] = {};
float s2[NF] = {};

int16_t samples[256];

int count = 0;
double sum = 0;
double sumSq = 0;

void setup() {
  Serial.begin(115200);
  delay(2000);

  PDM.setCLK(10);
  PDM.setDIN(11);

  for (int k = 0; k < NF; k++) {
    coeff[k] = 2.0f * cosf(2.0f * PI * freq[k] / FS);
  }

  if (PDM.begin(1, FS) <= 0) {
    Serial.println("PDM ERROR");
    while (true) delay(1000);
  }
}

void loop() {
  if (PDM.available() <= 0) return;

  int bytes = PDM.read(samples, sizeof(samples));
  int n = bytes / sizeof(int16_t);

  for (int i = 0; i < n; i++) {

    float x = samples[i] / 32768.0f;

    sum += x;
    sumSq += x * x;

    for (int k = 0; k < NF; k++) {
      float s0 = x + coeff[k] * s1[k] - s2[k];
      s2[k] = s1[k];
      s1[k] = s0;
    }

    count++;

    if (count >= N) {

      double mean = sum / N;
      double rms = sqrt(fmax(0.0, sumSq / N - mean * mean));

      Serial.print("RMS:");
      Serial.print(rms * 32768.0, 3);

      for (int k = 0; k < NF; k++) {

        float power = s1[k] * s1[k]
                    + s2[k] * s2[k]
                    - coeff[k] * s1[k] * s2[k];

        float amplitude = 2.0f * sqrtf(fmaxf(0, power)) / N;

        Serial.print("\t");
        Serial.print(freq[k], 0);
        Serial.print("Hz:");
        Serial.print(amplitude * 32768.0f, 3);

        s1[k] = 0;
        s2[k] = 0;
      }

      Serial.println();

      count = 0;
      sum = 0;
      sumSq = 0;
    }
  }
}
