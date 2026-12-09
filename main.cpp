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

// ADC1 (esquerdo)
#define JOY1_X_PIN 34
#define JOY1_Y_PIN 35

// ADC1 (direito)
#define JOY2_X_PIN 32
#define JOY2_Y_PIN 33

#define BTN_MODO     25
#define PIN_LED_MODO 2
#define PIN_BUZZER   13

const int ADC_MAX = 4095;
const int ZONA_MORTA = 15;

const int AXIS_MIN = 0;
const int AXIS_MAX = 32767;
const int AXIS_CENTRO = (AXIS_MIN + AXIS_MAX) / 2;

const int NUM_BTN = 4;
const int btnPins[NUM_BTN]  = {18, 19, 26, 27};
const int btnCodes[NUM_BTN] = {1, 2, 3, 4};

Adafruit_SSD1306 display(LARGURA_TELA, ALTURA_TELA, &Wire, -1);

BleCompositeHID compositeHID("Multipad", "Maker", 100);
GamepadDevice* gamepad;
MouseDevice*   mouse;

char modoAtual = 'G';
bool ultimoEstadoBtn = HIGH;
bool ultimoEstadoBLE = false;

unsigned long ultimoDebounce = 0;
unsigned long ultimaAtualizacaoTela = 0;
unsigned long ultimoScroll = 0;

int centroX1 = ADC_MAX / 2, centroY1 = ADC_MAX / 2;
int centroX2 = ADC_MAX / 2, centroY2 = ADC_MAX / 2;

bool mouseClicando[3] = {false, false, false};

/** Modulo: Controle do Estado
* Atualiza o modo e da o feedback pro usuário pelo led ligado (mouse) ou desligado (gamepad) e tambem pelo som do buzzer alterando a frequência do som
* Normaliza o eixo dos analógicos na inicialização ou na troca de modos
**/
int ultX1 = 0, ultY1 = 0;
int ultX2 = 0, ultY2 = 0;
uint8_t ultBotoesMask = 0;

void atualizarLedModo() {
  digitalWrite(PIN_LED_MODO, (modoAtual == 'M') ? HIGH : LOW);
}

void feedbackSonoro(int freq, int duracaoMs) {
  noTone(PIN_BUZZER);
  tone(PIN_BUZZER, freq, duracaoMs);
}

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
  mouseClicando[0] = mouseClicando[1] = mouseClicando[2] = false;
  ultX1 = ultY1 = ultX2 = ultY2 = 0;
  ultBotoesMask = 0;

  if (!compositeHID.isConnected()) return;

  for (int i = 0; i < NUM_BTN; i++) gamepad->release(btnCodes[i]);
  gamepad->setLeftThumb(AXIS_CENTRO, AXIS_CENTRO);
  gamepad->setRightThumb(AXIS_CENTRO, AXIS_CENTRO);
  gamepad->sendGamepadReport();

  mouse->mouseRelease(MOUSE_LOGICAL_LEFT_BUTTON);
  mouse->mouseRelease(MOUSE_LOGICAL_RIGHT_BUTTON);
  mouse->mouseRelease(MOUSE_LOGICAL_MIDDLE_BUTTON);
  mouse->sendMouseReport();
}

void definirModo(char novo) {
  if (novo == modoAtual) return;
  modoAtual = novo;
  soltarTudo();
  atualizarLedModo();
  feedbackSonoro(modoAtual == 'M' ? 1800 : 1000, 90);

  Serial.print(F("[MODO] Alterado para: "));
  Serial.println(modoAtual == 'M' ? F("MOUSE") : F("GAMEPAD"));
}

// Modulo: oLed -> Basicamente atualiza a tela mostrando o modo ativo, se ta conectado
void atualizarTela(int x1, int y1, int x2, int y2, bool conectado) {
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
  display.printf("L: %d, %d", x1, y1);
  display.setCursor(0, 46);
  display.printf("R: %d, %d", x2, y2);

  display.display();
}

void setup() {
  Serial.begin(115200);
  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);

  pinMode(BTN_MODO, INPUT_PULLUP);
  pinMode(PIN_LED_MODO, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  for (int i = 0; i < NUM_BTN; i++) pinMode(btnPins[i], INPUT_PULLUP);

  atualizarLedModo();

  analogReadResolution(12);
  analogSetPinAttenuation(JOY1_X_PIN, ADC_11db);
  analogSetPinAttenuation(JOY1_Y_PIN, ADC_11db);
  analogSetPinAttenuation(JOY2_X_PIN, ADC_11db);
  analogSetPinAttenuation(JOY2_Y_PIN, ADC_11db);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("Falha ao iniciar o OLED."));
    for (;;) ;
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  centroX1 = lerCentro(JOY1_X_PIN);
  centroY1 = lerCentro(JOY1_Y_PIN);
  centroX2 = lerCentro(JOY2_X_PIN);
  centroY2 = lerCentro(JOY2_Y_PIN);

  GamepadConfiguration cfg;
  cfg.setAutoReport(false);
  cfg.setButtonCount(NUM_BTN);
  cfg.setWhichAxes(true, true, false, true, true, false, false, false); // X, Y, Rx, Ry
  gamepad = new GamepadDevice(cfg);
  mouse   = new MouseDevice();

  compositeHID.addDevice(gamepad);
  compositeHID.addDevice(mouse);
  compositeHID.begin();

  feedbackSonoro(1400, 60);
  Serial.println(F("Multipad iniciado! Teste com o joystick e os botoes de acao."));
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = toupper(Serial.read());
    if (cmd == 'M' || cmd == 'G') definirModo(cmd);
  }

  // troca de estados do gamepad -> mouse
  bool estadoBtn = digitalRead(BTN_MODO);
  if (ultimoEstadoBtn == HIGH && estadoBtn == LOW &&
      millis() - ultimoDebounce > 200) {
    definirModo(modoAtual == 'G' ? 'M' : 'G');
    ultimoDebounce = millis();
  }
  ultimoEstadoBtn = estadoBtn;

  int x1 = normalizarEixo(analogRead(JOY1_X_PIN), centroX1);
  int y1 = normalizarEixo(analogRead(JOY1_Y_PIN), centroY1);
  int x2 = normalizarEixo(analogRead(JOY2_X_PIN), centroX2);
  int y2 = normalizarEixo(analogRead(JOY2_Y_PIN), centroY2);
  bool conectado = compositeHID.isConnected();

  if (conectado != ultimoEstadoBLE) {
    feedbackSonoro(conectado ? 2000 : 600, 70);
    if (!conectado) soltarTudo();
    ultimoEstadoBLE = conectado;
  }

  if (conectado) {
    // MODO GAMEPAD
    if (modoAtual == 'G') {
      uint8_t botoesMask = 0;
      for (int i = 0; i < NUM_BTN; i++) {
        bool apertado = (digitalRead(btnPins[i]) == LOW);
        if (apertado) {
          gamepad->press(btnCodes[i]);
          botoesMask |= (1 << i);
        } else {
          gamepad->release(btnCodes[i]);
        }
      }

      if (x1 != ultX1 || y1 != ultY1 || x2 != ultX2 || y2 != ultY2 || botoesMask != ultBotoesMask) {
        gamepad->setLeftThumb(map(x1, -127, 127, AXIS_MIN, AXIS_MAX),
                              map(y1, -127, 127, AXIS_MIN, AXIS_MAX));
        gamepad->setRightThumb(map(x2, -127, 127, AXIS_MIN, AXIS_MAX),
                               map(y2, -127, 127, AXIS_MIN, AXIS_MAX));
        gamepad->sendGamepadReport();

        ultX1 = x1; ultY1 = y1;
        ultX2 = x2; ultY2 = y2;
        ultBotoesMask = botoesMask;
      }
    } else {
      // MODO MOUSE
      bool atualizarMouse = false;

      // analógico esquerdo: cursor precisao
      int dx = x1 / 8;
      int dy = y1 / 8;
      if (dx || dy) {
        mouse->mouseMove(dx, dy);
        atualizarMouse = true;
      }

      // analogico direito: scroll
      if ((y2 != 0 || x2 != 0) && millis() - ultimoScroll >= 80) {
        int scrollV = (y2 != 0) ? -(y2 / 40) : 0;
        int scrollH = (x2 != 0) ?  (x2 / 40) : 0;
        if (scrollV == 0 && y2 != 0) scrollV = (y2 > 0) ? -1 : 1;
        if (scrollH == 0 && x2 != 0) scrollH = (x2 > 0) ?  1 : -1;

        mouse->mouseWheel(scrollV, scrollH);
        atualizarMouse = true;
        ultimoScroll = millis();
      }

      // Botões 1, 2 e 3: cliques esquerdo, direito e meio
      const uint8_t botoesMouse[3] = {
        MOUSE_LOGICAL_LEFT_BUTTON,
        MOUSE_LOGICAL_RIGHT_BUTTON,
        MOUSE_LOGICAL_MIDDLE_BUTTON
      };

      for (int i = 0; i < 3; i++) {
        bool pressionado = (digitalRead(btnPins[i]) == LOW);
        if (pressionado && !mouseClicando[i]) {
          mouse->mousePress(botoesMouse[i]);
          atualizarMouse = true;
        }
        if (!pressionado && mouseClicando[i]) {
          mouse->mouseRelease(botoesMouse[i]);
          atualizarMouse = true;
        }
        mouseClicando[i] = pressionado;
      }

      if (atualizarMouse) {
        mouse->sendMouseReport();
      }
    }
  }

  if (millis() - ultimaAtualizacaoTela >= 100) {
    atualizarTela(x1, y1, x2, y2, conectado);
    ultimaAtualizacaoTela = millis();
  }

  delay(10);
}