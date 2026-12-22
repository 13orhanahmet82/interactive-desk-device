#include "../DeskBuddy/DeskBuddy.ino"
#include <iostream>
using namespace desk;

void testFilter() {
  Tracker t;
  for (uint32_t us : {0U, 115U, 23201U, 65536U, 0xffffffffU})
    assert(t.sample(us).zone == Missing);
  assert(t.sample(116).mm == 20);
  assert(t.sample(0).mm == 0);
  assert(t.sample(23200).mm == 4000);
  assert(t.sample(1160).zone == Far); // one outlier
  assert(t.sample(1160).zone == Middle);
  assert(t.sample(0).zone == Missing);
  assert(t.sample(290).zone == Near);
  for (uint16_t us = 116; us <= 23200; ++us) {
    Tracker fresh;
    auto r = fresh.sample(us);
    assert(r.zone == (us < 580 ? Near : us < 1740 ? Middle : Far));
    assert(r.mm >= 20 && r.mm <= 4000);
  }
  assert(classify(521, Middle) == Near && classify(522, Middle) == Middle);
  assert(classify(637, Near) == Near && classify(638, Near) == Middle);
  assert(classify(1681, Far) == Middle && classify(1682, Far) == Far);
  assert(classify(1797, Middle) == Middle && classify(1798, Middle) == Far);
  assert(classify(116, Far) == Near && classify(23200, Near) == Far);
  assert(!elapsed(48, 0xffffffcdUL, 100) && elapsed(49, 0xffffffcdUL, 100));
}

void testOutputs() {
  setup();
  clockMs = 99;
  loop();
  assert(pings == 0);
  pulseUs = 2320;
  clockMs = 100;
  loop();
  assert(pings == 1 && pins[2] && !pins[3] && !pins[4] && !pins[13]);
  assert(Serial.data.str() == "DB1,100,2320,400,F\n");
  assert(angle == (USE_SERVO ? 30 : 0));
  pulseUs = 290;
  for (int i=2; i<=6; ++i) { clockMs = i*100; loop(); }
  assert(!pins[2] && !pins[3] && pins[4] && !pins[13]);
  assert(beeps == USE_PIEZO && angle == (USE_SERVO ? 150 : 0));
  clockMs = 700; loop();
  assert(beeps == 2*USE_PIEZO);
  pulseUs = 0; clockMs = 800; loop();
  assert(!pins[2] && !pins[3] && !pins[4] && pins[13]);
  assert(stops == USE_PIEZO && angle == (USE_SERVO ? 90 : 0));
  assert(Serial.data.str().find("DB1,800,0,0,X\n") != std::string::npos);
  pulseUs = 1160; clockMs = 900; loop();
  assert(!pins[2] && pins[3] && !pins[4] && !pins[13]);
}

int main() {
  testFilter();
  testOutputs();
  Tracker t;
  Zone before = Missing, after = Missing;
  int baseline = 0, stable = 0, medianOnly = 0;
  Zone priorMedian = Missing;
  std::cout << "sample,echo_us,raw_mm,filtered_mm,baseline,deskbuddy\n";
  for (int i=0; i<20; ++i) {
    const uint16_t us = i%2 ? 1711 : 1769; // 29.5 / 30.5 cm
    auto r = t.sample(us);
    const Zone z = classify(us, Missing);
    if (i) { baseline += before != z; stable += after != r.zone; }
    const Zone withoutMargin = r.mm >= 300 ? Far : Middle;
    if (i) medianOnly += priorMedian != withoutMargin;
    priorMedian = withoutMargin;
    before = z; after = r.zone;
    std::cout << i+1 << ',' << us << ',' << us*10/58 << ',' << r.mm << ','
              << "XNMF"[z] << ',' << "XNMF"[r.zone] << '\n';
  }
  assert(baseline == 19 && medianOnly == 17 && stable == 0);
  std::cerr << "PASS servo=" << USE_SERVO << " piezo=" << USE_PIEZO
            << " | synthetic transitions " << baseline << " -> " << medianOnly << " -> " << stable << '\n';
}
