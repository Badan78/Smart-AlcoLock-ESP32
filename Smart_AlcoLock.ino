#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Configurare Wi-Fi propriu (Access Point) ---
const char* ssid = "Etilotest_Darius";
const char* pass = "12345678";

WebServer server(80);

// --- Configurare OLED ---
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Configurare Pini si Praguri ---
const int mq3Pin = 34;
const int buzzerPin = 27;

// Ajusteaza valoareAerCurat daca in aer curat nu afiseaza 0.0%
const int valoareAerCurat = 1465;
const int valoareMaxima = 4095;

// Praguri de avertizare (%)
const float pragAtentie = 20.0; // Bip-bip intermitent
const float pragAlarma = 50.0;  // Sunet continuu

const bool buzzerActivLow = true;

// Durata de incalzire la pornire (30 secunde) - buzzer-ul ramane oprit
const unsigned long timpIncalzire = 120000;

// --- Stocare istoric in memoria ESP32 (ultimele 50 de masuratori) ---
// nivel: 0 = OK, 1 = ATENTIE (bip-bip), 2 = ALARMA (continuu)
struct Masuratoare {
  unsigned long timpSec;
  int brut;
  float procent;
  int nivel;
};

const int MAX_ISTORIC = 50;
Masuratoare istoric[MAX_ISTORIC];
int totalSalvate = 0;
int indexCurent = 0;

// --- Variabile live ---
int valoareBrutaLive = 0;
float procentLive = 0.0;
int nivelLive = 0; // 0 = OK, 1 = ATENTIE, 2 = ALARMA
bool inIncalzire = true;
unsigned long timpStart = 0;
unsigned long secundeRamase = 30;

// --- Timere non-blocante (cu millis) ---
unsigned long ultimUpdateOLED = 0;
unsigned long ultimaSalvare = 0;
unsigned long ultimBip = 0;
bool stareBip = false;
const unsigned long intervalBip = 250; // Durata unui bip / pauze (ms)

void opresteBuzzer() {
  digitalWrite(buzzerPin, buzzerActivLow ? HIGH : LOW);
}

void pornesteBuzzer() {
  digitalWrite(buzzerPin, buzzerActivLow ? LOW : HIGH);
}

// Controleaza buzzer-ul fara delay(), ca sa nu blocheze serverul web
void actualizeazaBuzzer(unsigned long acum) {
  // Cat timp senzorul se incalzeste, buzzer-ul ramane complet oprit
  if (inIncalzire) {
    stareBip = false;
    opresteBuzzer();
    return;
  }

  if (nivelLive == 2) {
    // Peste 35% -> sunet continuu
    pornesteBuzzer();
  } else if (nivelLive == 1) {
    // Intre 20% si 35% -> bip-bip intermitent
    if (acum - ultimBip >= intervalBip) {
      ultimBip = acum;
      stareBip = !stareBip;
      if (stareBip) {
        pornesteBuzzer();
      } else {
        opresteBuzzer();
      }
    }
  } else {
    // Sub 20% -> oprit
    stareBip = false;
    opresteBuzzer();
  }
}

const char* textStatus(int nivel) {
  if (nivel == 2) return "ALARMA";
  if (nivel == 1) return "ATENTIE";
  return "OK";
}

// --- Pagina Web afisata pe telefon ---
const char paginaHTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="ro">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Etilotest Live</title>
  <style>
    body { font-family: Arial, sans-serif; background: #121212; color: #fff; text-align: center; margin: 0; padding: 15px; }
    .card { background: #1e1e1e; border-radius: 12px; padding: 20px; max-width: 420px; margin: 0 auto 15px auto; box-shadow: 0 4px 10px rgba(0,0,0,0.4); }
    .valoare { font-size: 48px; font-weight: bold; margin: 10px 0; }
    .status { display: inline-block; padding: 8px 18px; border-radius: 20px; font-weight: bold; font-size: 18px; }
    .ok { background: #1b5e20; color: #a5d6a7; }
    .atentie { background: #e65100; color: #ffe0b2; }
    .alarma { background: #b71c1c; color: #ffcdd2; }
    .incalzire { background: #1565c0; color: #bbdefb; }
    .btn { display: inline-block; margin-top: 15px; padding: 10px 20px; background: #1976d2; color: #fff; text-decoration: none; border-radius: 8px; font-weight: bold; }
    table { width: 100%; border-collapse: collapse; margin-top: 10px; font-size: 14px; }
    th, td { border-bottom: 1px solid #333; padding: 8px 4px; }
    th { color: #90caf9; }
  </style>
</head>
<body>
  <div class="card">
    <h2>Etilotest Smart - Live</h2>
    <div id="procent" class="valoare">0.0 %</div>
    <div id="status" class="status ok">STATUS: OK</div>
    <br>
    <a href="/csv" class="btn">Descarca Istoric (.CSV)</a>
  </div>

  <div class="card">
    <h3>Istoric Masuratori (Stocate)</h3>
    <table>
      <thead>
        <tr><th>Timp (s)</th><th>Brut</th><th>Alcool</th><th>Status</th></tr>
      </thead>
      <tbody id="tabel"></tbody>
    </table>
  </div>

  <script>
    async function actualizeaza() {
      try {
        const r = await fetch('/data');
        const d = await r.json();
        const st = document.getElementById('status');
        if (d.incalzire) {
          document.getElementById('procent').innerText = d.secRamase + ' s';
          st.innerText = 'INCALZIRE SENZOR...';
          st.className = 'status incalzire';
        } else {
          document.getElementById('procent').innerText = d.procent.toFixed(1) + ' %';
          if (d.nivel === 2) {
            st.innerText = 'STATUS: ALARMA!';
            st.className = 'status alarma';
          } else if (d.nivel === 1) {
            st.innerText = 'STATUS: ATENTIE!';
            st.className = 'status atentie';
          } else {
            st.innerText = 'STATUS: OK';
            st.className = 'status ok';
          }
        }
        let rows = '';
        d.istoric.forEach(m => {
          let culoare = '#69f0ae';
          let txt = 'OK';
          if (m.n === 2) { culoare = '#ff5252'; txt = 'ALARMA'; }
          else if (m.n === 1) { culoare = '#ffb74d'; txt = 'ATENTIE'; }
          rows += `<tr><td>${m.t}s</td><td>${m.b}</td><td>${m.p.toFixed(1)}%</td><td style="color:${culoare}">${txt}</td></tr>`;
        });
        document.getElementById('tabel').innerHTML = rows;
      } catch (e) {}
    }
    setInterval(actualizeaza, 1000);
    actualizeaza();
  </script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.send(200, "text/html", paginaHTML);
}

void handleData() {
  String json = "{\"procent\":" + String(procentLive, 1) +
                ",\"nivel\":" + String(nivelLive) +
                ",\"incalzire\":" + (inIncalzire ? "true" : "false") +
                ",\"secRamase\":" + String(secundeRamase) +
                ",\"istoric\":[";
  int count = min(totalSalvate, MAX_ISTORIC);
  for (int i = 0; i < count; i++) {
    int idx = (indexCurent - 1 - i + MAX_ISTORIC) % MAX_ISTORIC;
    if (i > 0) json += ",";
    json += "{\"t\":" + String(istoric[idx].timpSec) +
            ",\"b\":" + String(istoric[idx].brut) +
            ",\"p\":" + String(istoric[idx].procent, 1) +
            ",\"n\":" + String(istoric[idx].nivel) + "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void handleCSV() {
  String csv = "Timp_s,Valoare_Bruta,Procent,Status\n";
  int count = min(totalSalvate, MAX_ISTORIC);
  int startIdx = (totalSalvate >= MAX_ISTORIC) ? indexCurent : 0;
  for (int i = 0; i < count; i++) {
    int idx = (startIdx + i) % MAX_ISTORIC;
    csv += String(istoric[idx].timpSec) + "," +
           String(istoric[idx].brut) + "," +
           String(istoric[idx].procent, 1) + "," +
           String(textStatus(istoric[idx].nivel)) + "\n";
  }
  server.sendHeader("Content-Disposition", "attachment; filename=date_etilotest.csv");
  server.send(200, "text/csv", csv);
}

void setup() {
  Serial.begin(115200);
  pinMode(buzzerPin, OUTPUT);
  opresteBuzzer();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("Eroare OLED!");
  }

  // Pornire Wi-Fi Access Point
  WiFi.softAP(ssid, pass);

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/csv", handleCSV);
  server.begin();

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 15);
  display.println("WiFi: Etilotest_Darius");
  display.setCursor(0, 35);
  display.println("IP: 192.168.4.1");
  display.display();
  delay(2500);

  // Pornim cronometrul pentru cele 30 de secunde de incalzire
  timpStart = millis();
}

void loop() {
  server.handleClient(); // Raspunde instant la telefon

  unsigned long acum = millis();

  // Verificam daca suntem inca in perioada de incalzire la pornire
  unsigned long timpScurs = acum - timpStart;
  if (timpScurs < timpIncalzire) {
    inIncalzire = true;
    secundeRamase = (timpIncalzire - timpScurs + 999) / 1000;
  } else {
    inIncalzire = false;
    secundeRamase = 0;
  }

  // Actualizare continua a buzzer-ului (oprit la incalzire, bip-bip sau continuu)
  actualizeazaBuzzer(acum);

  // Citire senzor si actualizare OLED la fiecare 400ms
  if (acum - ultimUpdateOLED >= 400) {
    ultimUpdateOLED = acum;

    valoareBrutaLive = analogRead(mq3Pin);
    int limitata = constrain(valoareBrutaLive, valoareAerCurat, valoareMaxima);
    procentLive = (float)(limitata - valoareAerCurat) * 100.0 / (valoareMaxima - valoareAerCurat);

    // Stabilire nivel de avertizare
    if (procentLive >= pragAlarma) {
      nivelLive = 2; // ALARMA (sunet continuu)
    } else if (procentLive >= pragAtentie) {
      nivelLive = 1; // ATENTIE (bip-bip)
    } else {
      nivelLive = 0; // OK (oprit)
    }

    display.clearDisplay();
    if (inIncalzire) {
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("INCALZIRE SENZOR...");

      display.setTextSize(2);
      display.setCursor(35, 22);
      display.print(secundeRamase);
      display.println(" s");

      display.setTextSize(1);
      display.setCursor(0, 50);
      display.println("Buzzer: OPRIT");
    } else {
      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("DETECTOR ALCOOL");

      display.setTextSize(2);
      display.setCursor(0, 18);
      display.print(procentLive, 1);
      display.println(" %");

      display.setTextSize(1);
      display.setCursor(0, 48);
      if (nivelLive == 2) {
        display.println("STATUS: ALARMA!");
      } else if (nivelLive == 1) {
        display.println("STATUS: ATENTIE!");
      } else {
        display.println("STATUS: OK");
      }
    }
    display.display();
  }

  // Salvare automata in istoric la fiecare 2 secunde (doar dupa incalzire)
  if (!inIncalzire && (acum - ultimaSalvare >= 2000)) {
    ultimaSalvare = acum;
    istoric[indexCurent] = { (acum - timpStart) / 1000, valoareBrutaLive, procentLive, nivelLive };
    indexCurent = (indexCurent + 1) % MAX_ISTORIC;
    totalSalvate++;
  }
}
