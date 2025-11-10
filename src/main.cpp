#include <Arduino.h>
#include <NimBLEDevice.h>
#include <esp_bt.h>
#include <set>

static const uint32_t SCAN_SECONDS = 15;

void dumpDev(const NimBLEAdvertisedDevice* dev) {
  if (!dev) return;
  Serial.printf("Adresse: %s, RSSI: %d dBm", dev->getAddress().toString().c_str(), dev->getRSSI());
  if (dev->haveName()) Serial.printf(", Name: %s", dev->getName().c_str());
  Serial.println();

  int svcCount = dev->getServiceUUIDCount();
  if (svcCount > 0) {
    Serial.print("  Services: ");
    for (int i=0;i<svcCount;i++) Serial.printf("%s ", dev->getServiceUUID(i).toString().c_str());
    Serial.println();
  }
  if (dev->haveManufacturerData()) {
    const std::string& md = dev->getManufacturerData();
    Serial.print("  MfgData: ");
    for (unsigned char c : md) Serial.printf("%02X ", c);
    Serial.println();
  }
}

bool doScan(bool active) {
  Serial.printf("\n==> Scan %s (%lus)\n", active ? "AKTIV" : "PASSIV", (unsigned long)SCAN_SECONDS);
  NimBLEScan *scan = NimBLEDevice::getScan();
  scan->setActiveScan(active);   // nur dieser Aufruf – maximal kompatibel

  bool ok = scan->start(SCAN_SECONDS, /*is_continue*/ false);
  if (!ok) {
    Serial.println("Scan start fehlgeschlagen.");
    return false;
  }

  NimBLEScanResults results = scan->getResults();
  int count = results.getCount();
  Serial.printf("Ergebnisse: %d\n", count);

  // einfache Deduplizierung
  std::set<std::string> seen;
  int printed = 0;
  for (int i=0;i<count;i++) {
    const NimBLEAdvertisedDevice* d = results.getDevice(i);
    if (!d) continue;
    std::string mac = d->getAddress().toString();
    if (seen.insert(mac).second) {
      dumpDev(d);
      printed++;
    }
  }
  Serial.printf("Ausgegeben: %d Geräte\n", printed);
  scan->clearResults();
  return true;
}

void setup() {
  Serial.begin(115200);
  delay(600);
  Serial.println("\n--- NimBLE Diagnose-Scanner ---");

  Serial.printf("Chip: %s, Cores: %d, Rev: %d\n", ESP.getChipModel(), ESP.getChipCores(), ESP.getChipRevision());
  Serial.printf("BT Controller Status (vorher): %d\n", (int)esp_bt_controller_get_status());

  // Safety reset des BT-Controllers
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED) {
    btStop();
    delay(200);
  }
  // Falls Classic-BT Speicher blockiert: (NimBLE macht das normalerweise selbst)
  // esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);

  // NimBLE neu initialisieren
  NimBLEDevice::deinit(true);  // hart resetten
  NimBLEDevice::init("");
  NimBLEDevice::setPower(ESP_PWR_LVL_P7);

  Serial.printf("BT Controller Status (nach init): %d\n", (int)esp_bt_controller_get_status());
}

void loop() {
  // erst passiv, dann aktiv probieren
  doScan(false);
  delay(1500);
  doScan(true);
  delay(4000);
}
