# Multipad — Controle Bluetooth Dual-Mode (Gamepad + Mouse)

Código-fonte em C++ para **ESP32 DevKit V1** na implementação do projeto Multipad, desenvolvido para cadeira de Computação Física em Sistemas e Mídias Digitais, que seria um dispositivo que poderia alternar entre modos de gamepad (controle de jogo) e modo precisão (cursor/mouse), com display OLED I2C de status e feedback sonoros e visuais pelo LED e também pelo buzzer, em modo completo.

## Funcionalidades

- **Modo Gamepad (`G`)**: 4 botões de ação e 2 analógicos completos (`X`, `Y` no esquerdo; `Z`, `Rz` no direito) com calibração automática de ponto neutro e zona morta configurável.
- **Modo Mouse (`M`)**: Controle proporcional do cursor pelo analógico esquerdo (`dX`, `dY`), rolagem vertical/horizontal pelo analógico direito (`Wheel`) e cliques esquerdo, direito e do meio mapeados nos três primeiros botões de ação.
- **Display OLED SSD1306 (128×64)**: Exibe o modo ativo, status de conexão BLE (`BLE:OK` / `BLE:--`) e leitura em tempo real dos dois analógicos (`X1/Y1` e `X2/Y2`).
- **Feedback Visual e Sonoro**: LED indicador de modo (`GPIO 2`) e buzzer (`GPIO 13`) com sinais distintos para troca de modo (`G`/`M`) e conexão Bluetooth.
- **Descritor HID Composto nativo**: Construído em tempo de compilação (`constexpr` via `HIDTypes.h`), sem dependências externas do GitHub.

## Sobre a modelagem

A modelagem foi feita inicialmente com OpenSCAD e foi sendo ajustada as métricas conforme os componentes físicos usando o Fusion.

![Modelo em forma aberta](https://github.com/ingrydf12/Multipad-CF/blob/master/docs/modelo_aberto.png)

Os modelos no formato `.stl` também estão na pasta `modelos_3d`.

## Hardware e Pinagem (ESP32 DevKit V1)

| Componente                        | Pino ESP32 (GPIO) | Observação                                         |
| :-------------------------------- | :---------------: | :------------------------------------------------- |
| **OLED SDA**                      |     `GPIO 21`     | Barramento I2C (400 kHz, endereço `0x3C`)          |
| **OLED SCL**                      |     `GPIO 22`     | Barramento I2C                                     |
| **Analógico 1 — Eixo X (`HORZ`)** |     `GPIO 34`     | Entrada ADC1 — Gamepad `X` / Mouse `dX`            |
| **Analógico 1 — Eixo Y (`VERT`)** |     `GPIO 35`     | Entrada ADC1 — Gamepad `Y` / Mouse `dY`            |
| **Analógico 2 — Eixo X (`HORZ`)** |     `GPIO 32`     | Entrada ADC1 — Gamepad `Z` / Mouse `Scroll H`      |
| **Analógico 2 — Eixo Y (`VERT`)** |     `GPIO 33`     | Entrada ADC1 — Gamepad `Rz` / Mouse `Scroll V`     |
| **Botão de Modo (`G`/`M`)**       |     `GPIO 25`     | `INPUT_PULLUP` (debounce de 200 ms)                |
| **Botão 1 (Ação / Clique Esq.)**  |     `GPIO 18`     | `INPUT_PULLUP`                                     |
| **Botão 2 (Ação / Clique Dir.)**  |     `GPIO 19`     | `INPUT_PULLUP`                                     |
| **Botão 3 (Ação / Clique Meio)**  |     `GPIO 26`     | `INPUT_PULLUP`                                     |
| **Botão 4 (Ação)**                |     `GPIO 27`     | `INPUT_PULLUP`                                     |
| **LED Indicador de Modo**         |     `GPIO 2`      | Apagado = Gamepad (`G`) \| Aceso = Mouse (`M`)     |
| **Buzzer (Feedback Sonoro)**      |     `GPIO 13`     | Bipes de confirmação na troca de modo e pareamento |

---

## Estrutura do Projeto

```text
├── platformio.ini          # Configuração da placa, flags C++17 e dependências
├── modelos_3d/             # Arquivos .stl da case impressa em 3D
├── docs/                   # Imagens e documentação da modelagem
├── include/
│   ├── Config.h            # Mapeamento de pinos, zona morta e intervalos
│   ├── HIDDescriptor.h     # Structs empacotadas e Builder constexpr do descritor HID
│   ├── AnalogStick.h       # Leitura ADC 12 bits, calibração e zona morta
│   ├── StatusOLED.h        # Renderização I2C no display SSD1306
│   ├── Feedback.h          # Controle do LED indicador de modo e tons do buzzer
│   └── Multipad
```
