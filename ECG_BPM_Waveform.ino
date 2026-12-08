#define ECG_PIN A0

// Sampling frequency = 250 Hz
const unsigned long SAMPLE_INTERVAL = 4000;

// Signal processing
float baseline = 0;
float threshold = 50;

bool aboveThreshold = false;

unsigned long lastSample = 0;
unsigned long lastBeat = 0;
unsigned long previousBeat = 0;

int bpm = 0;

void setup() {
  Serial.begin(115200);
}

void loop() {

  unsigned long now = micros();

  if (now - lastSample >= SAMPLE_INTERVAL) {
    lastSample = now;

    int ecg = analogRead(ECG_PIN);

    // Track slow baseline changes
    if (baseline == 0) {
      baseline = ecg;
    }

    baseline = baseline * 0.99 + ecg * 0.01;

    float signal = ecg - baseline;

    // Detect upward R peak
    if (signal > threshold && !aboveThreshold) {

      unsigned long beatTime = millis();

      // Ignore peaks closer than 300 ms
      if (lastBeat == 0 ||
          beatTime - lastBeat >= 300) {

        previousBeat = lastBeat;
        lastBeat = beatTime;

        if (previousBeat != 0) {
          unsigned long interval =
              lastBeat - previousBeat;

          if (interval >= 300 && interval <= 2000) {
            bpm = 60000 / interval;
          }
        }
      }

      aboveThreshold = true;
    }

    if (signal < threshold * 0.5) {
      aboveThreshold = false;
    }

    // Print ECG and BPM
    Serial.print("ECG:");
    Serial.print(ecg);

    Serial.print("\tBPM:");
    Serial.println(bpm);
  }
}