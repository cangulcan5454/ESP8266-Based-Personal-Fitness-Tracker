#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecureBearSSL.h>
#include <WiFiManager.h>
#include <ArduinoJson.h>
#include <time.h>
#include <config.h>

extern "C" {
#include "user_interface.h"
}

// --- EKRAN AYARLARI ---
#define EKRAN_GENISLIK 128
#define EKRAN_YUKSEKLIK 64
Adafruit_SSD1306 ekran(EKRAN_GENISLIK, EKRAN_YUKSEKLIK, &Wire, -1);

// --- PIN TANIMLAMALARI ---
#define ENCODER_CLK 14  // D5 - İsim seçimi ve ağırlık ayarı için
#define ENCODER_DT 12   // D6 - Yön okuma
#define ENCODER_SW  13  // D7 (GPIO 13) - Senkronizasyon
#define BTN_SEC 0       // D3 (GPIO 0) - Seçme / Girme / Kaydetme (Uzun Basma: Senkronizasyon)
#define BTN_MENUGERI 1  // TX (GPIO 1) - Bir üst menüye dönme / Çıkış
#define BTN_GERI 2      // D4 (GPIO 2) - Menü içi GERİ / Önceki eleman
#define BTN_ILERI 3     // RX (GPIO 3) - Menü içi İLERİ / Sonraki eleman

// --- EEPROM YAPILANDIRMASI ---
#define KISI_BASINA_ALAN 30 // Her kullanıcı için 30 adet kayıt alanı (0-29: Can, 30-59: Gürkan)

// --- UYKU AYARLARI ---
const unsigned long UYKU_SURESI = 18000;  // 18 Saniye
unsigned long sonIslemZamani = 0;
bool ekranUykuda = false;

// --- SİSTEM DURUMLARI ---
enum Durum {
  ISIM_SECIMI,
  KATEGORI_SECIMI,
  EGZERSIZ_SECIMI,
  AGIRLIK_DUZENLEME,
  SENKRONIZASYON
};

Durum mevcutDurum = ISIM_SECIMI;

// --- İSİMLER VE KATEGORİLER ---
const char* isimler[2] = { "Can", "Gurkan" };
int seciliIsim = 0;  // 0: Can, 1: Gurkan

const char* kategoriler[] = {
  "Body Stats",
  "Chest",
  "Back",
  "Shoulder",
  "Biceps",
  "Triceps"
};
const int TOPLAM_KATEGORI = sizeof(kategoriler) / sizeof(kategoriler[0]);
int seciliKategori = 0;

// --- EGZERSIZ VERİ YAPISI ---
struct Egzersiz {
  uint8_t id;          // Sabit EEPROM Adres ID'si
  uint8_t kategoriID;  // 0: Vücut, 1: Göğüs, 2: Sırt, 3: Omuz, 4: Biceps, 5: Triceps
  const char* ad;
  bool isKilo;         // kg veya cm gösterimi
};

const Egzersiz egzersizListesi[] = {
  // Vücut Ölçüleri (Kategori 0)
  { 0, 0, "Weight", true },
  { 1, 0, "Arm", false },

  // Göğüs (Kategori 1)
  { 2, 1, "Inc DB Press", true },
  { 3, 1, "Pec Deck", true },
  { 4, 1, "Inc Press Mach", true },

  // Sırt (Kategori 2)
  { 5, 2, "Lat Pulldown", true },
  { 6, 2, "Seated Row", true },
  { 7, 2, "Barbell Row", true },
  { 8, 2, "Rvrs Pec Deck", true },

  // Omuz (Kategori 3)
  { 9,  3, "Press Machine", true },
  { 10, 3, "Dumbell Press", true },
  { 11, 3, "Lateral Raise", true },

  // Biceps (Kategori 4)
  { 12, 4, "Spider Curl", true },
  { 13, 4, "Hammer Curl", true },
  { 14, 4, "Curl Machine", true },

  // Triceps (Kategori 5)
  { 15, 5, "Pushdown", true },
  { 16, 5, "Skullcrush", true },
  { 17, 5, "Extension", true }
};

const int TOPLAM_EGZERSIZ = sizeof(egzersizListesi) / sizeof(egzersizListesi[0]);
int seciliKategoriEgzersizIndex = 0;

// EEPROM Bellek Dizisi
uint8_t agirliklar[2][TOPLAM_EGZERSIZ];

// Yanıp Sönme Zamanlayıcısı
unsigned long sonFlasZamani = 0;
bool metinGorunsun = true;

// Zamanlayıcı değişkenler
int sonCLK;
unsigned long sonButonZamani = 0;

// Ekran Mesaj Yardımcısı
void ekranMesajGoster(const char* satir1, const char* satir2 = "") {
  ekran.clearDisplay();
  ekran.setTextSize(1);
  ekran.setTextColor(SSD1306_WHITE);
  ekran.setCursor(0, 10);
  ekran.println(satir1);
  ekran.println();
  ekran.println(satir2);
  ekran.display();
}

// --- YARDIMCI FONKSİYONLAR ---
int getKategoriEgzersizSayisi(int katID) {
  int count = 0;
  for (int i = 0; i < TOPLAM_EGZERSIZ; i++) {
    if (egzersizListesi[i].kategoriID == katID) count++;
  }
  return count;
}

int getGlobalEgzersizIndex(int katID, int relativeIndex) {
  int currentRel = 0;
  for (int i = 0; i < TOPLAM_EGZERSIZ; i++) {
    if (egzersizListesi[i].kategoriID == katID) {
      if (currentRel == relativeIndex) return i;
      currentRel++;
    }
  }
  return 0;
}

// --- EEPROM İŞLEMLERİ ---
void hafizadanYukle() {
  for (int kisi = 0; kisi < 2; kisi++) {
    for (int i = 0; i < TOPLAM_EGZERSIZ; i++) {
      uint8_t hareketID = egzersizListesi[i].id;
      int eepromAdres = (kisi * KISI_BASINA_ALAN) + hareketID;
      
      uint8_t val = EEPROM.read(eepromAdres);
      if (val == 255) {
        agirliklar[kisi][i] = 0;
      } else {
        agirliklar[kisi][i] = val;
      }
    }
  }
}

void hafizayaKaydet(int kisi, int globalIndeks) {
  uint8_t hareketID = egzersizListesi[globalIndeks].id;
  int eepromAdres = (kisi * KISI_BASINA_ALAN) + hareketID;

  EEPROM.write(eepromAdres, agirliklar[kisi][globalIndeks]);
  EEPROM.commit();
}

// --- SENKRONİZASYON (WIFI & GOOGLE SHEETS) ---
void senkronizasyonBaslat() {
  mevcutDurum = SENKRONIZASYON;
  ekranMesajGoster("WiFi Baglaniyor...", "Portal: SporTakip-AP");

  WiFi.forceSleepWake();
  delay(10);
  WiFi.mode(WIFI_STA);

  WiFiManager wifiManager;
  wifiManager.setConfigPortalTimeout(120); // 2 dakika kurulamazsa pes et

  if (!wifiManager.autoConnect("SporTakip-AP")) {
    ekranMesajGoster("WiFi Baglanamadi!", "Islem Iptal Edildi.");
    delay(2000);
    WiFi.mode(WIFI_OFF);
    WiFi.forceSleepBegin();
    mevcutDurum = ISIM_SECIMI;
    return;
  }

  ekranMesajGoster("WiFi Baglandi!", "Tarih Aliniyor...");

  // NTP Tarih Senkronizasyonu (Türkiye UTC+3)
  configTime(3 * 3600, 0, "pool.ntp.org", "time.nist.gov");
  time_t now = time(nullptr);
  int deneme = 0;
  while (now < 8 * 3600 * 2 && deneme < 20) {
    delay(500);
    now = time(nullptr);
    deneme++;
  }

  struct tm* timeinfo = localtime(&now);
  char tarihStr[15];
  strftime(tarihStr, sizeof(tarihStr), "%Y-%m-%d", timeinfo);

  ekranMesajGoster("Veriler Aktariliyor...", "Google Sheets");

  // SSL Bağlantısı (Cert Insecure - Google Apps Script Yönlendirmeleri İçin)
  std::unique_ptr<BearSSL::WiFiClientSecure> client(new BearSSL::WiFiClientSecure);
  client->setInsecure();

  HTTPClient http;

  for (int kisi = 0; kisi < 2; kisi++) {
    DynamicJsonDocument doc(2048);
    doc["tarih"] = tarihStr;
    doc["kullanici"] = isimler[kisi];

    JsonArray veriler = doc.createNestedArray("veriler");
    for (int i = 0; i < TOPLAM_EGZERSIZ; i++) {
      JsonObject item = veriler.createNestedObject();
      item["ad"] = egzersizListesi[i].ad;
      item["deger"] = agirliklar[kisi][i];
    }

    String jsonOutput;
    serializeJson(doc, jsonOutput);

    http.begin(*client, GOOGLE_SCRIPT_URL);
    http.addHeader("Content-Type", "application/json");
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);

    int httpCode = http.POST(jsonOutput);
    http.end();
    delay(500);
  }

  ekranMesajGoster("SENKRONIZASYON", "BASARILI!");
  delay(2500);

  // Pil Tasarrufu İçin Wi-Fi Kapat
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();

  mevcutDurum = ISIM_SECIMI;
}

// --- EKRAN ÇİZİMİ ---
void ekraniGuncelle() {
  if (ekranUykuda || mevcutDurum == SENKRONIZASYON) return;

  ekran.clearDisplay();
  ekran.setTextColor(SSD1306_WHITE);

  if (mevcutDurum == ISIM_SECIMI) {
    ekran.setTextSize(1);
    ekran.setCursor(0, 0);
    ekran.print("--- KULLANICI SEC ---");
    ekran.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    ekran.setTextSize(2);
    ekran.setCursor(25, 22);
    ekran.print("Can");

    ekran.setCursor(25, 44);
    ekran.print("Gurkan");

    int yPos = (seciliIsim == 0) ? 24 : 46;
    ekran.fillTriangle(5, yPos, 5, yPos + 12, 15, yPos + 6, SSD1306_WHITE);
  } else if (mevcutDurum == KATEGORI_SECIMI) {
    ekran.setTextSize(1);
    ekran.setCursor(0, 0);
    ekran.print(isimler[seciliIsim]);
    ekran.print(" > MENULER");
    ekran.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    ekran.setTextSize(2);
    ekran.setCursor(0, 30);
    ekran.print(kategoriler[seciliKategori]);

  } else {
    int globalIdx = getGlobalEgzersizIndex(seciliKategori, seciliKategoriEgzersizIndex);

    ekran.setTextSize(1);
    ekran.setCursor(0, 0);
    ekran.print(isimler[seciliIsim]);
    ekran.print(" > ");
    ekran.print(kategoriler[seciliKategori]);
    ekran.drawLine(0, 10, 128, 10, SSD1306_WHITE);

    ekran.setCursor(0, 16);
    ekran.print(egzersizListesi[globalIdx].ad);

    ekran.setTextSize(3);
    ekran.setCursor(10, 36);

    bool cizilsin = true;
    if (mevcutDurum == AGIRLIK_DUZENLEME) {
      cizilsin = metinGorunsun;
    }

    if (cizilsin) {
      ekran.print(agirliklar[seciliIsim][globalIdx]);
      ekran.setTextSize(1);
      ekran.print(" ");
      ekran.print(egzersizListesi[globalIdx].isKilo ? "kg" : "cm");
    }
  }

  ekran.display();
}

bool uykuKontrolVeUyandir() {
  sonIslemZamani = millis();
  if (ekranUykuda) {
    ekranUykuda = false;
    ekraniGuncelle();
    return true;
  }
  return false;
}

void setup() {
  Serial.end();

  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  WiFi.forceSleepBegin();
  delay(1);

  EEPROM.begin(512);
  hafizadanYukle();

  pinMode(ENCODER_CLK, INPUT_PULLUP);
  pinMode(ENCODER_DT, INPUT_PULLUP);
  pinMode(ENCODER_SW, INPUT_PULLUP);
  pinMode(BTN_SEC, INPUT_PULLUP);
  pinMode(BTN_MENUGERI, INPUT_PULLUP);
  pinMode(BTN_GERI, INPUT_PULLUP);
  pinMode(BTN_ILERI, INPUT_PULLUP);

  Wire.begin(4, 5);
  ekran.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  sonCLK = digitalRead(ENCODER_CLK);
  sonIslemZamani = millis();
  ekraniGuncelle();
}

void loop() {
  if (mevcutDurum == AGIRLIK_DUZENLEME && !ekranUykuda) {
    if (millis() - sonFlasZamani > 350) {
      sonFlasZamani = millis();
      metinGorunsun = !metinGorunsun;
      ekraniGuncelle();
    }
  }

  // 1. ROTARY ENCODER ÇEVİRME KONTROLÜ
  int mevcutCLK = digitalRead(ENCODER_CLK);
  if (mevcutCLK != sonCLK && mevcutCLK == LOW) {
    if (!uykuKontrolVeUyandir()) {
      sonIslemZamani = millis();
      bool saatYonu = (digitalRead(ENCODER_DT) != mevcutCLK);

      if (mevcutDurum == AGIRLIK_DUZENLEME) {
        int globalIdx = getGlobalEgzersizIndex(seciliKategori, seciliKategoriEgzersizIndex);
        if (saatYonu) {
          if (agirliklar[seciliIsim][globalIdx] < 250) agirliklar[seciliIsim][globalIdx]++;
        } else {
          if (agirliklar[seciliIsim][globalIdx] > 0) agirliklar[seciliIsim][globalIdx]--;
        }
        metinGorunsun = true;
        ekraniGuncelle();
      }
    }
  }
  sonCLK = mevcutCLK;

  // 2. MENÜ İÇİ İLERİ BUTONU (GPIO 3 / RX Pin)
  if (digitalRead(BTN_ILERI) == LOW && (millis() - sonButonZamani > 200)) {
    if (!uykuKontrolVeUyandir()) {
      sonIslemZamani = millis();

      if (mevcutDurum == ISIM_SECIMI) {
        seciliIsim = (seciliIsim + 1) % 2;
      } else if (mevcutDurum == KATEGORI_SECIMI) {
        if (seciliKategori < TOPLAM_KATEGORI - 1) seciliKategori++;
      } else if (mevcutDurum == EGZERSIZ_SECIMI) {
        int maxEgzIndex = getKategoriEgzersizSayisi(seciliKategori) - 1;
        if (seciliKategoriEgzersizIndex < maxEgzIndex) seciliKategoriEgzersizIndex++;
      }

      ekraniGuncelle();
    }
    sonButonZamani = millis();
  }

  // 3. MENÜ İÇİ GERİ BUTONU (GPIO 2 / D4 Pin)
  if (digitalRead(BTN_GERI) == LOW && (millis() - sonButonZamani > 200)) {
    if (!uykuKontrolVeUyandir()) {
      sonIslemZamani = millis();
      if (mevcutDurum == ISIM_SECIMI) {
        seciliIsim = (seciliIsim - 1 + 2) % 2;
      } else if (mevcutDurum == KATEGORI_SECIMI) {
        if (seciliKategori > 0) seciliKategori--;
      } else if (mevcutDurum == EGZERSIZ_SECIMI) {
        if (seciliKategoriEgzersizIndex > 0) seciliKategoriEgzersizIndex--;
      }

      ekraniGuncelle();
    }
    sonButonZamani = millis();
  }

  // 4. SEÇME / GİRME / KAYDETME BUTONU (GPIO 0 / D3 Pin)
  if (digitalRead(BTN_SEC) == LOW && (millis() - sonButonZamani > 250)) {
    if (!uykuKontrolVeUyandir()) {

      sonIslemZamani = millis();

      if (mevcutDurum == ISIM_SECIMI) {
        mevcutDurum = KATEGORI_SECIMI;
        seciliKategori = 0;
      } else if (mevcutDurum == KATEGORI_SECIMI) {
        mevcutDurum = EGZERSIZ_SECIMI;
        seciliKategoriEgzersizIndex = 0;
      } else if (mevcutDurum == EGZERSIZ_SECIMI) {
        mevcutDurum = AGIRLIK_DUZENLEME;
        metinGorunsun = true;
        sonFlasZamani = millis();
      } else if (mevcutDurum == AGIRLIK_DUZENLEME) {
        int globalIdx = getGlobalEgzersizIndex(seciliKategori, seciliKategoriEgzersizIndex);
        hafizayaKaydet(seciliIsim, globalIdx);
        mevcutDurum = EGZERSIZ_SECIMI;
        metinGorunsun = true;
      }
      ekraniGuncelle();
    }
    sonButonZamani = millis();
  }

  // 5. MENÜDEN ÇIKIŞ / BİR ÜST MENÜYE DÖNME BUTONU (GPIO 1 / TX Pin)
  if (digitalRead(BTN_MENUGERI) == LOW && (millis() - sonButonZamani > 250)) {
    if (!uykuKontrolVeUyandir()) {
      sonIslemZamani = millis();

      if (mevcutDurum == KATEGORI_SECIMI) {
        mevcutDurum = ISIM_SECIMI;
      } else if (mevcutDurum == EGZERSIZ_SECIMI) {
        mevcutDurum = KATEGORI_SECIMI;
      } else if (mevcutDurum == AGIRLIK_DUZENLEME) {
        hafizadanYukle();  // Değişikliği iptal et
        mevcutDurum = EGZERSIZ_SECIMI;
        metinGorunsun = true;
      }

      ekraniGuncelle();
    }
    sonButonZamani = millis();
  }

  // 6. SENKRONİZASYON (GPIO 13)
  if (digitalRead(ENCODER_SW) == LOW) {
    if (!uykuKontrolVeUyandir()) {
      sonIslemZamani = millis();
      unsigned long baslangicZamani = millis();

      // Uzun basma tespiti (2 saniye)
      while (digitalRead(ENCODER_SW) == LOW && (millis() - baslangicZamani < 2000)) {
        delay(10);
      }

      if (millis() - baslangicZamani >= 2000) {
        // 2 Saniyeden uzun basıldı -> Senkronizasyonu Başlat
        senkronizasyonBaslat();
        while (digitalRead(ENCODER_SW) == LOW) { delay(10); }
      }    
    }
  }  
  // 7. OTOMATİK EKRAN UYKU KONTROLÜ (18 Saniye İletişimsizlikte)
  if (!ekranUykuda && (millis() - sonIslemZamani > UYKU_SURESI)) {
    ekranUykuda = true;
    ekran.clearDisplay();
    ekran.display();
  }

  delay(1);
}