#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define ANCHO 128
#define ALTO 64

Adafruit_SSD1306 display(ANCHO, ALTO, &Wire, -1);

const uint8_t leds[5]     = {2, 3, 4, 5, 6};
const uint8_t botones[5]  = {7, 9, 10, 11, 12};
const int     tonos[5]    = {262, 330, 392, 440, 523};
const uint8_t botonInicio = A0;
const uint8_t buzzer      = 8;

const uint8_t TOTAL_NIVELES = 5;
const uint8_t longitudes[5] = {3, 4, 5, 6, 7};
const uint8_t MAX_SEC = 7;

uint8_t secuencia[MAX_SEC];
bool juegoActivo    = false;
bool inicioAnterior = HIGH;
unsigned long ultimoCambio = 0;
const unsigned long rebote  = 250;

// ---------- OLED ----------
void mostrarMensaje(const __FlashStringHelper* l1, const __FlashStringHelper* l2) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(0, 10);
  display.println(l1);
  display.setTextSize(1);
  display.setCursor(0, 42);
  display.println(l2);
  display.display();
}

// ---------- LED / Buzzer ----------
void reproducirColor(uint8_t idx) {
  digitalWrite(leds[idx], HIGH);
  tone(buzzer, tonos[idx]);
  delay(400);
  noTone(buzzer);
  digitalWrite(leds[idx], LOW);
  delay(150);
}

void apagarTodo() {
  for (uint8_t i = 0; i < 5; i++) digitalWrite(leds[i], LOW);
  noTone(buzzer);
}

void sonidoError() {
  tone(buzzer, 180); delay(300);
  tone(buzzer, 120); delay(300);
  noTone(buzzer);
}

void sonidoAcierto() {
  tone(buzzer, 660); delay(120);
  tone(buzzer, 880); delay(120);
  tone(buzzer, 1100); delay(220);
  noTone(buzzer);
}

// ---------- Entrada de botón ----------
int8_t esperarBoton() {
  // esperar que suelten (máx 1.5s)
  unsigned long t = millis();
  while (millis() - t < 1500) {
    bool alguno = false;
    for (uint8_t i = 0; i < 5; i++)
      if (digitalRead(botones[i]) == LOW) { alguno = true; break; }
    if (!alguno) break;
    delay(10);
  }

  unsigned long inicio = millis();
  while (millis() - inicio < 5000) {
    for (uint8_t i = 0; i < 5; i++) {
      if (digitalRead(botones[i]) == LOW) {
        delay(30);
        if (digitalRead(botones[i]) == LOW) {
          digitalWrite(leds[i], HIGH);
          tone(buzzer, tonos[i]);
          unsigned long pressStart = millis();
          while (digitalRead(botones[i]) == LOW) {
            if (digitalRead(botonInicio) == LOW) {
              noTone(buzzer); digitalWrite(leds[i], LOW); return -2;
            }
            if (millis() - pressStart > 5000) {
              noTone(buzzer); digitalWrite(leds[i], LOW); return -1;
            }
            delay(5);
          }
          noTone(buzzer);
          digitalWrite(leds[i], LOW);
          delay(100);
          return i;
        }
      }
    }
    if (digitalRead(botonInicio) == LOW) return -2;
    delay(5);
  }
  return -1;
}

void mostrarSecuencia(uint8_t longitud) {
  delay(400);
  for (uint8_t i = 0; i < longitud; i++) reproducirColor(secuencia[i]);
  delay(200);
}

// ---------- Juego ----------
void iniciarJuego() {
  unsigned long t = millis();
  while (digitalRead(botonInicio) == LOW && millis() - t < 2000) delay(10);

  juegoActivo = true;
  randomSeed(micros());
  Serial.println(F("=== JUEGO INICIADO ==="));

  mostrarMensaje(F("MEMORIA"), F("5 niveles, 5 colores"));
  delay(1500);

  for (uint8_t nivel = 0; nivel < TOTAL_NIVELES; nivel++) {
    uint8_t longitud = longitudes[nivel];

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(0, 8);
    display.print(F("NIVEL "));
    display.print(nivel + 1);
    display.setTextSize(1);
    display.setCursor(0, 42);
    display.print(F("Observa la secuencia"));
    display.display();
    delay(1000);

    for (uint8_t i = 0; i < longitud; i++) secuencia[i] = random(0, 5);

    mostrarSecuencia(longitud);

    mostrarMensaje(F("TU TURNO"), F("Repite el patron"));
    delay(300);

    bool acierto = true;
    for (uint8_t i = 0; i < longitud; i++) {
      int8_t btn = esperarBoton();
      if (btn == -2) {
        juegoActivo = false;
        apagarTodo();
        mostrarMensaje(F("CANCELADO"), F("Pulsa A0"));
        return;
      }
      if (btn == -1 || btn != secuencia[i]) {
        acierto = false;
        reproducirColor(secuencia[i]);
        break;
      }
    }

    if (!acierto) {
      sonidoError();
      apagarTodo();
      mostrarMensaje(F("FALLASTE"), F("Intenta de nuevo"));
      delay(2500);
      juegoActivo = false;
      return;
    }

    if (nivel < TOTAL_NIVELES - 1) {
      sonidoAcierto();
      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);
      display.setTextSize(2);
      display.setCursor(0, 18);
      display.print(F("NIVEL "));
      display.print(nivel + 1);
      display.setTextSize(1);
      display.setCursor(20, 45);
      display.print(F("COMPLETADO!"));
      display.display();
      delay(1500);
    }
  }

  tone(buzzer, 523); delay(150);
  tone(buzzer, 659); delay(150);
  tone(buzzer, 784); delay(150);
  tone(buzzer, 1047); delay(400);
  noTone(buzzer);
  mostrarMensaje(F("GANASTE!"), F("5 niveles superados"));
  delay(3000);
  juegoActivo = false;
}

// ---------- Setup ----------
void setup() {
  Serial.begin(9600);
  Serial.println(F("INICIANDO..."));

  for (uint8_t i = 0; i < 5; i++) {
    pinMode(leds[i], OUTPUT);
    pinMode(botones[i], INPUT_PULLUP);
  }
  pinMode(botonInicio, INPUT_PULLUP);
  pinMode(buzzer, OUTPUT);
  apagarTodo();

  delay(150);   // dejar que el OLED arranque

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("ERROR OLED"));
    while (true) {                 // pitido de error en vez de cuelgue mudo
      tone(buzzer, 800); delay(200);
      noTone(buzzer);    delay(200);
    }
  }

  Serial.println(F("OLED OK"));

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(3);
  display.setCursor(20, 5);
  display.print(F("JUEGO"));
  display.setTextSize(2);
  display.setCursor(10, 35);
  display.print(F("MEMORIA"));
  display.display();
  delay(1500);

  mostrarMensaje(F("Pulsa A0"), F("para jugar"));
  Serial.println(F("SISTEMA LISTO"));
}

// ---------- Loop ----------
void loop() {
  bool estadoInicio = digitalRead(botonInicio);

  if (estadoInicio == LOW && inicioAnterior == HIGH &&
      millis() - ultimoCambio > rebote) {
    ultimoCambio = millis();
    if (!juegoActivo) {
      iniciarJuego();
      ultimoCambio = millis();
    }
  }
  inicioAnterior = estadoInicio;
  delay(10);
}