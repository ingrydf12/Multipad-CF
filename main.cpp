#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BleCompositeHID.h>
#include <GamepadDevice.h>
#include <MouseDevice.h>

#define LARGURA_TELA 128
#define ALTURA_TELA 64
#define PIN_SDA 21
#define PIN_SCL 22

#define AXIS1_PIN 34
#define AXIS2_PIN 35
#define BTN_MODO  25

const int ADC_MAX = 4095;
const int ZONA_MORTA = 15;

const int AXIS_MIN = 0;
const int AXIS_MAX = 32767;
const int AXIS_CENTRO = (AXIS_MIN + AXIS_MAX) / 2;

// botoes de acao - se der, 4
const int NUM_BTN = 4;
const int btnPins[NUM_BTN]  = {18, 19, 16, 17};
const int btnCodes[NUM_BTN] = {1, 2, 3, 4};

Adafruit_SSD1306 display(LARGURA_TELA, ALTURA_TELA, &Wire, -1);

BleCompositeHID compositeHID("Multipad", "Maker", 100);
GamepadDevice* gamepad;
MouseDevice*   mouse;

char modoAtual = 'G';
bool ultimoEstadoBtn = HIGH;
unsigned long ultimoDebounce = 0;

int centroX = ADC_MAX / 2;
int centroY = ADC_MAX / 2;

bool mouseClicando[2] = {false, false};

int lerCentro(int pino) {
  long soma = 0;
  for (int i = 0; i < 32; i++) {
    soma += analogRead(pino);
    delay(5);
  }
  return soma / 32;
}

int normalizarEixo(int raw, int centro) {
  int v;
  if (raw >= centro) v = map(raw, centro, ADC_MAX, 0, 127);
  else               v = map(raw, 0, centro, -127, 0);
  v = constrain(v, -127, 127);
  if (abs(v) < ZONA_MORTA) v = 0;
  return v;
}

void soltarTudo() {
  if (!compositeHID.isConnected()) return;

  for (int i = 0; i < NUM_BTN; i++) gamepad->release(btnCodes[i]);
  gamepad->setLeftThumb(AXIS_CENTRO, AXIS_CENTRO);
  gamepad->sendGamepadReport();

  mouse->mouseRelease(MOUSE_LOGICAL_LEFT_BUTTON);
  mouse->mouseRelease(MOUSE_LOGICAL_RIGHT_BUTTON);
  mouseClicando[0] = mouseClicando[1] = false;
}

void definirModo(char novo) {
  if (novo == modoAtual) return;
  modoAtual = novo;
  soltarTudo();
}

void atualizarTela(int x, int y, bool conectado) {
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
  display.print("X: ");
  display.print(x);
  display.setCursor(0, 46);
  display.print("Y: ");
  display.print(y);

  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);

  pinMode(BTN_MODO, INPUT_PULLUP);
  for (int i = 0; i < NUM_BTN; i++) pinMode(btnPins[i], INPUT_PULLUP);

  analogReadResolution(12);
  analogSetPinAttenuation(AXIS1_PIN, ADC_11db);
  analogSetPinAttenuation(AXIS2_PIN, ADC_11db);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha ao iniciar o OLED."));
    for (;;) ;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  centroX = lerCentro(AXIS1_PIN);
  centroY = lerCentro(AXIS2_PIN);

  // gamepad + mouse no mesmo dispositivo BLE
  GamepadConfiguration cfg;
  cfg.setButtonCount(NUM_BTN);
  gamepad = new GamepadDevice(cfg);
  mouse   = new MouseDevice();

  compositeHID.addDevice(gamepad);
  compositeHID.addDevice(mouse);
  compositeHID.begin();
}

void loop() {
  // debug
  if (Serial.available() > 0) {
    char cmd = toupper(Serial.read());
    if (cmd == 'M' || cmd == 'G') definirModo(cmd);
  }

  // troca de modos
  bool estadoBtn = digitalRead(BTN_MODO);
  if (ultimoEstadoBtn == HIGH && estadoBtn == LOW &&
      millis() - ultimoDebounce > 200) {
    definirModo(modoAtual == 'G' ? 'M' : 'G');
    ultimoDebounce = millis();
  }
  ultimoEstadoBtn = estadoBtn;

  int eixoX = normalizarEixo(analogRead(AXIS1_PIN), centroX);
  int eixoY = normalizarEixo(analogRead(AXIS2_PIN), centroY);
  bool conectado = compositeHID.isConnected();

  if (conectado) {
    if (modoAtual == 'G') {
      for (int i = 0; i < NUM_BTN; i++) {
        if (digitalRead(btnPins[i]) == LOW) gamepad->press(btnCodes[i]);
        else gamepad->release(btnCodes[i]);
      }
      gamepad->setLeftThumb(map(eixoX, -127, 127, AXIS_MIN, AXIS_MAX),
                            map(eixoY, -127, 127, AXIS_MIN, AXIS_MAX));
      gamepad->sendGamepadReport();
    } else {
      // sensib. do mouse
      int dx = eixoX / 8;
      int dy = eixoY / 8;
      if (dx || dy) mouse->mouseMove(dx, dy);

      const uint8_t botoesMouse[2] = {MOUSE_LOGICAL_LEFT_BUTTON,
                                      MOUSE_LOGICAL_RIGHT_BUTTON};
      for (int i = 0; i < 2; i++) {
        bool pressionado = digitalRead(btnPins[i]) == LOW;
        if (pressionado && !mouseClicando[i])  mouse->mousePress(botoesMouse[i]);
        if (!pressionado && mouseClicando[i])  mouse->mouseRelease(botoesMouse[i]);
        mouseClicando[i] = pressionado;
      }
    }
  }

  atualizarTela(eixoX, eixoY, conectado);
  delay(20);
}