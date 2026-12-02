#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BleGamepad.h>

#define LARGURA_TELA 128
#define ALTURA_TELA 64

#define AXIS1_PIN 34
#define AXIS2_PIN 35
#define BTN_MODO  25

const int btnPins[4] = {18, 19, 16, 17}; // botoes de acao pin
const int btnCodes[4] = {BUTTON_1, BUTTON_2, BUTTON_3, BUTTON_4};

Adafruit_SSD1306 display(LARGURA_TELA, ALTURA_TELA, &Wire, -1);
BleGamepad bleGamepad("Multipad", "Maker", 100);
// explicacao: Nome BT, marca, nivel de bateria (hardcoded por enquanto, falta verificar a questao de verificar nivel de bateria)

char modoAtual = 'G';
bool ultimoEstadoBtn = HIGH;

void atualizarTela(int a1, int a2, bool conectado) {
  display.clearDisplay();

  display.fillRect(0, 0, LARGURA_TELA, 14, SSD1306_WHITE);
  display.setTextSize(1);
  display.setTextColor(SSD1306_BLACK);
  display.setCursor(4, 3);
  display.print("CONTROLE DUAL-MODE");

  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 18);
  display.print(modoAtual == 'M' ? "M: MOUSE" : "G: GAMEPAD");
  display.setCursor(80, 18);
  display.print(conectado ? "BLE:OK" : "BLE:--");

  display.setCursor(0, 34);
  display.print("A1: ");
  display.print(a1);
  display.setCursor(0, 46);
  display.print("A2: ");
  display.print(a2);

  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_MODO, INPUT_PULLUP);
  for (int i = 0; i < 4; i++) pinMode(btnPins[i], INPUT_PULLUP);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha ao iniciar o OLED."));
    for (;;) ;
  }

  bleGamepad.begin();
}

void loop() {
// o controle de estados pela chave: (todo: compatibilizar o ligar/desligar o controle ainda)
  bool estadoBtn = digitalRead(BTN_MODO);
  if (ultimoEstadoBtn == HIGH && estadoBtn == LOW) {
    modoAtual = (modoAtual == 'G') ? 'M' : 'G';
    delay(30);
  }
  ultimoEstadoBtn = estadoBtn;

  int a1 = analogRead(AXIS1_PIN);
  int a2 = analogRead(AXIS2_PIN);
  bool conectado = bleGamepad.isConnected();

  if (conectado && modoAtual == 'G') {
    for (int i = 0; i < 4; i++) {
      if (digitalRead(btnPins[i]) == LOW) bleGamepad.press(btnCodes[i]);
      else bleGamepad.release(btnCodes[i]);
    }
    bleGamepad.setLeftThumb(map(a1, 0, 4095, 0, 32767),
                            map(a2, 0, 4095, 0, 32767));
  }

  atualizarTela(a1, a2, conectado);
  delay(20);
}