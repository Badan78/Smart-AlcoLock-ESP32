# Etilotest---Smart_AlcoLock

<h1 align="center">Smart AlcoLock — Etilotest Smart cu ESP32</h1>

<p align="center">
  Prototip autonom de detecție a vaporilor de alcool bazat pe <strong>ESP32</strong>, senzor <strong>MQ-3</strong>, display <strong>OLED I2C</strong>, alertare sonoră și server web local cu export <strong>CSV</strong>.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Hardware-ESP32-111827?style=for-the-badge&logo=espressif&logoColor=white" alt="ESP32"/>
  <img src="https://img.shields.io/badge/Sensor-MQ--3-EA580C?style=for-the-badge" alt="MQ-3"/>
  <img src="https://img.shields.io/badge/Display-OLED%20I2C-2563EB?style=for-the-badge" alt="OLED"/>
  <img src="https://img.shields.io/badge/License-MIT-14B8A6?style=for-the-badge" alt="MIT License"/>
</p>

<p align="center">
  <img src="imagini/asamblare-alcolock.svg" alt="Animație auto-asamblare Smart AlcoLock ESP32" width="760">
</p>

---

## Demo Video

Poți urmări funcționarea completă a prototipului (detecția pe praguri, afișajul OLED, buzzerul și interfața web) în videoclipul demonstrativ:

▶ **[Vezi demonstrația pe YouTube](https://youtu.be/DVqJWLSn_CM)**

---

## Funcționalități principale

* **Preîncălzire senzor MQ-3:** Temporizator integrat pentru stabilizarea termică a senzorului înainte de măsurători.
* **Alertare pe 3 praguri (OLED + Buzzer):**
  | Nivel estimat | Stare | Răspuns sistem |
  | :---: | :---: | :--- |
  | **0 – 20%** | 🟢 **OK** | Aer curat, fără alertă sonoră |
  | **20 – 50%** | 🟡 **ATENȚIE** | Mesaj de avertizare pe OLED + bip intermitent pe buzzer |
  | **50 – 100%** | 🔴 **ALARMĂ** | Alertă vizuală pe OLED + semnal sonor continuu |
* **Autonomie completă (Wi-Fi Access Point):** ESP32 creează propria rețea Wi-Fi, fără a necesita conexiune la internet. Interfața web este accesibilă local la `http://192.168.4.1`.
* **Istoric live & export CSV:** Valorile măsurate pot fi urmărite în timp real din browser și descărcate direct în format `.csv`.

---

## Prototip real

<p align="center">
  <img src="imagini/circuit.png" alt="Prototip fizic Smart AlcoLock pe breadboard" width="600">
</p>

---

## Componente și conexiuni (Pinout)

| Componentă | Pin modul | Pin ESP32 | Rol |
| :--- | :--- | :--- | :--- |
| **ESP32 DevKit** | — | — | Microcontroler + server Wi-Fi AP |
| **Senzor MQ-3** | `A0` / `VCC` / `GND` | `GPIO [ex: 34]` / `5V` / `GND` | Citire analogică vapori de alcool |
| **Display OLED (SSD1306, `0x3C`)** | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | Afișare stare și procentaj în timp real |
| **Buzzer** | `+` / `-` | `GPIO [ex: 25]` / `GND` | Semnalizare acustică pe praguri |

---

## Instalare și rulare (Arduino IDE)

1. Clonează sau descarcă repository-ul și deschide fișierul **`Smart_AlcoLock.ino`** în **Arduino IDE**.
2. Instalează suportul pentru plăci **ESP32** (*Boards Manager → esp32 by Espressif Systems*).
3. Instalează bibliotecile necesare din *Library Manager*:
   * `Adafruit SSD1306`
   * `Adafruit GFX Library`
4. Selectează placa **ESP32 Dev Module** și portul COM corespunzător, apoi apasă **Upload**.
5. După pornire, conectează telefonul sau laptopul la rețeaua Wi-Fi creată de ESP32 și accesează `http://192.168.4.1` în browser.

---

## Notă tehnică (Limitări)

> Senzorul **MQ-3** oferă o estimare orientativă a concentrației relative de vapori de alcool pe o scală procentuală (`0–100%`), nu o măsurătoare exactă și omologată a alcoolemiei în `mg/L`. Rezultatele pot fi influențate de temperatură, umiditate și calibrarea senzorului. Proiectul are scop exclusiv educațional și demonstrativ.

---

## Licență

Acest proiect este distribuit sub licența **[MIT](LICENSE)**.
