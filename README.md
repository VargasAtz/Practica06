# 🌡️ Controlador de Temperatura ON-OFF con ESP32, Keypad 4×4, LCD I2C y DS18B20

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido de control térmico en lazo cerrado basado en **ESP32**, capaz de regular la temperatura de una cámara o recinto mediante un ciclo continuo de **calentamiento** y **enfriamiento** con **histéresis configurable por teclado matricial**.

A diferencia de las interfaces con botones individuales o potenciómetros, este sistema integra un **teclado matricial de membrana 4×4** que permite al usuario ingresar de forma directa y numérica los límites superior (`HT`) e inferior (`LT`), validando rangos e interbloqueos antes de aplicar los cambios. La temperatura es medida mediante un sensor digital **DS18B20** (*OneWire* en `GPIO 25`), visualizada en una **pantalla LCD 16×2 I2C**, y controlada mediante **5 módulos de relevadores** y **2 LEDs indicadores** que gobiernan un foco calefactor, una celda Peltier y tres ventiladores de disipación.

La práctica integra:
- 🌡️ Adquisición digital de temperatura mediante sensor **DS18B20** (*OneWire*).
- ⌨️ Interfaz de ingreso numérico mediante **Keypad matricial 4×4** (`Keypad.h`) con modo de configuración dedicado (`A`, `B`, `#`, `*`).
- 🔄 Control automático *On/Off* con banda de histéresis (`HT` y `LT`) y validación de seguridad.
- 🔌 Conmutación de 5 cargas mediante módulos de relevadores (*Active-Low*):
  - **Fase de calentamiento:** Foco calefactor + LED Rojo.
  - **Fase de enfriamiento:** Celda Peltier + Ventiladores 1, 2 y 3 + LED Azul.
- 📟 Visualización interactiva en **LCD 16×2 I2C**.
- ⏱️ Ejecución periódica no bloqueante mediante `millis()`.
- 🧪 Simulación mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un sistema de control de temperatura de doble etapa (calentamiento y enfriamiento) con ingreso digital de consignas (*setpoints*) mediante teclado matricial, utilizando un **ESP32**, un sensor **DS18B20**, una pantalla **LCD 16×2 I2C** y un banco de relevadores.

Al finalizar la práctica, el estudiante será capaz de:
1. Configurar y escanear un **teclado matricial 4×4** asignando pines GPIO seguros del ESP32 sin conflictos con el bus I2C ni el arranque.
2. Implementar una máquina de estados de interfaz (`modoConfig`) que pause la actualización de telemetría mientras el usuario digita y confirma nuevos límites térmicos (`#` para guardar, `*` para cancelar).
3. Adquirir temperatura digital mediante el bus **OneWire** con un sensor **DS18B20** (`GPIO 25`).
4. Gobernar bancos de relevadores con lógica activa en bajo (*Active-Low*) para el accionamiento coordinado de cargas térmicas y ventilación.
5. Validar rangos numéricos ingresados por el usuario para garantizar que `0 °C <= LT < HT <= 80 °C`.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) | 1 |
| **Sensor de Temperatura** | DS18B20 digital (Protocolo OneWire) | 1 |
| **Resistencia Pull-Up** | 4.7 kΩ (4700 Ω) para línea de datos `DQ` del DS18B20 | 1 |
| **Teclado Matricial** | Keypad de membrana 4×4 (16 teclas: `0–9`, `A–D`, `*`, `#`) | 1 |
| **Pantalla LCD 16×2** | Con módulo adaptador I2C (Dirección `0x27`) | 1 |
| **Módulos de Relevador** | 1 canal / banco de 5 canales (5 V, disparo *Active-Low*) | 5 |
| **Actuadores Térmicos** | Foco calefactor (120 V AC) y Celda Peltier (12 V DC) | 2 |
| **Ventiladores** | 12 V DC (3 unidades para disipación de la etapa de enfriamiento) | 3 |
| **LEDs Indicadores** | 1 LED Rojo (Calentamiento) y 1 LED Azul (Enfriamiento) | 2 |
| **Resistencias Limitadoras** | 1 kΩ (1000 Ω) para protección de los LEDs | 2 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

### 🌡️ Sensor de Temperatura DS18B20 (OneWire)

El sensor **DS18B20** se conecta al **GPIO 25** (liberando el GPIO 4 para el teclado matricial), requiriendo una resistencia *pull-up* externa de **4.7 kΩ** entre la línea `DQ` y **3.3 V**:

| Pin DS18B20 | Conexión | Observación |
| :--- | :--- | :--- |
| **VCC** | **3.3 V** | Alimentación del sensor |
| **DQ (DATA)** | **GPIO 25** | Bus OneWire con resistencia *pull-up* de **4.7 kΩ** a 3.3 V |
| **GND** | **GND** | Tierra común del sistema |

```text
                  3.3 V
                    │
                 [4.7 kΩ]
                    │
ESP32 GPIO 25 ──────┴──────── DQ (DS18B20)
```

### ⌨️ Teclado Matricial 4×4 (`Keypad`)

Se asignan 8 pines GPIO evitando el `GPIO 0` y los pines nativos del bus I2C (`GPIO 21` y `GPIO 22`):

| Pin Keypad | Tipo | Conexión ESP32 | Teclas asociadas |
| :--- | :--- | :---: | :--- |
| **R1** | Fila 1 | **GPIO 23** | `1`, `2`, `3`, `A` (Configurar `HT`) |
| **R2** | Fila 2 | **GPIO 19** | `4`, `5`, `6`, `B` (Configurar `LT`) |
| **R3** | Fila 3 | **GPIO 18** | `7`, `8`, `9`, `C` |
| **R4** | Fila 4 | **GPIO 5** | `*` (Cancelar), `0`, `#` (Confirmar), `D` |
| **C1** | Columna 1 | **GPIO 4** | `1`, `4`, `7`, `*` |
| **C2** | Columna 2 | **GPIO 2** | `2`, `5`, `8`, `0` |
| **C3** | Columna 3 | **GPIO 15** | `3`, `6`, `9`, `#` |
| **C4** | Columna 4 | **GPIO 32** | `A`, `B`, `C`, `D` |

### 📟 Pantalla LCD 16×2 con interfaz I2C

| Pin LCD I2C | Conexión ESP32 | Función |
| :--- | :--- | :--- |
| **GND** | **GND** | Referencia de tierra |
| **VCC** | **5 V** (`VIN`) | Alimentación de pantalla y luz de fondo |
| **SDA** | **GPIO 21** | Datos seriales I2C |
| **SCL** | **GPIO 22** | Reloj serial I2C |

### 🔌 Banco de Relevadores y LEDs Indicadores

Los cinco relevadores operan con **lógica activa en bajo (`LOW` = Encendido, `HIGH` = Apagado)** y los LEDs se trasladan a los pines **GPIO 16** y **GPIO 17**:

| Componente / Relevador | Pin ESP32 | Carga / Señal | Fase en la que se activa |
| :--- | :---: | :--- | :--- |
| **Relé 1 (`IN1`)** | **GPIO 26** | **Foco Calefactor** | Calentamiento (`calentando = true`) |
| **Relé 2 (`IN2`)** | **GPIO 27** | **Celda Peltier** | Enfriamiento (`calentando = false`) |
| **Relé 3 (`IN3`)** | **GPIO 14** | **Ventilador 1** (Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 4 (`IN4`)** | **GPIO 12** | **Ventilador 2** (Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 5 (`IN5`)** | **GPIO 13** | **Ventilador 3** (Peltier) | Enfriamiento (`calentando = false`) |
| **LED_ROJO** | **GPIO 16** | LED Rojo + R **1 kΩ** a GND | Calentamiento (`HIGH` = Encendido) |
| **LED_AZUL** | **GPIO 17** | LED Azul + R **1 kΩ** a GND | Enfriamiento (`HIGH` = Encendido) |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  DS18B20 DQ ───[4.7kΩ]─────►┤ GPIO 25             │
                             │                     │
  Keypad R1..R4 ────────────►┤ GPIO 23, 19, 18, 5  │
  Keypad C1..C4 ────────────►┤ GPIO 4, 2, 15, 32   │
                             │                     │
  LED Rojo (Calor) ◄─[1kΩ]───┤ GPIO 16     GPIO 21 ├────────► LCD SDA
  LED Azul (Frío)  ◄─[1kΩ]───┤ GPIO 17     GPIO 22 ├────────► LCD SCL
                             │                     │
  Relé 1 (Foco) ◄────────────┤ GPIO 26             │
  Relé 2 (Peltier) ◄─────────┤ GPIO 27             │
  Relé 3 (Vent 1) ◄──────────┤ GPIO 14             │
  Relé 4 (Vent 2) ◄──────────┤ GPIO 12             │
  Relé 5 (Vent 3) ◄──────────┤ GPIO 13             │
                             │                     │
  3.3V (Sensor) ◄────────────┤ 3V3             GND ├────────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    paulstoffregen/OneWire
    milesburton/DallasTemperature
    marcoschwartz/LiquidCrystal_I2C
    chris--a/Keypad
```

---

## 💻 Código

Archivo: `src/main.cpp`

```cpp
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <Keypad.h>

// === PROTOTIPOS DE FUNCIONES ===
void actualizarPantalla();
void procesarTeclado(char t);

// Configuración de la pantalla LCD (SDA: 21, SCL: 22)
LiquidCrystal_I2C lcd(0x27, 16, 2); 

const int ONE_WIRE_BUS = 25; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

const int RELAY_FOCO = 26;    // IN1 - Calentamiento
const int RELAY_PELTIER = 27; // IN2 - Enfriamiento
const int RELAY_VENT1 = 14;   // IN3 - Ventilador 1
const int RELAY_VENT2 = 12;   // IN4 - Ventilador 2
const int RELAY_VENT3 = 13;   // IN5 - Ventilador 3 

const int LED_ROJO = 16;  // GPIO 16 (Calentando)
const int LED_AZUL = 17;  // GPIO 17 (Enfriando)

// ==========================================
// CONFIGURACIÓN DEL TECLADO MATRICIAL (4x4)
// ==========================================
const byte FILAS = 4; 
const byte COLUMNAS = 4; 

char keys[FILAS][COLUMNAS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

// Pines seguros para el Teclado (Evitando el pin 0 y el bus I2C)
byte pinesFilas[FILAS] = {23, 19, 18, 5};   // R1, R2, R3, R4
byte pinesCols[COLUMNAS] = {4, 2, 15, 32};   // C1, C2, C3, C4

Keypad teclado = Keypad(makeKeymap(keys), pinesFilas, pinesCols, FILAS, COLUMNAS);

// Variables de Temperatura
float tempActual = 0.0;
int HT = 35; // High Temp inicial
int LT = 25; // Low Temp inicial

// Variables para el ingreso de datos por teclado
bool modoConfig = false;
char tipoConfig = ' '; 
String bufferTeclado = "";

// Variable de memoria para el ciclo continuo
bool calentando = true; 

unsigned long tiempoAnterior = 0;
const long intervaloMedicion = 1000;

void setup() {
  Serial.begin(115200);

  // Inicializar Pantalla LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...");
  delay(1500);
  lcd.clear();

  // Inicializar Sensor DS18B20
  sensors.begin();

  // Configurar Pines de Actuadores y LEDs como Salida
  pinMode(RELAY_FOCO, OUTPUT);
  pinMode(RELAY_PELTIER, OUTPUT);
  pinMode(RELAY_VENT1, OUTPUT);
  pinMode(RELAY_VENT2, OUTPUT);
  pinMode(RELAY_VENT3, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);

  // Relés Inician Apagados (HIGH) y LEDs Apagados (LOW)
  digitalWrite(RELAY_FOCO, HIGH); 
  digitalWrite(RELAY_PELTIER, HIGH);
  digitalWrite(RELAY_VENT1, HIGH);
  digitalWrite(RELAY_VENT2, HIGH);
  digitalWrite(RELAY_VENT3, HIGH);
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_AZUL, LOW);
  
  actualizarPantalla();
}

void loop() {
  // ==========================================
  // BLOQUE 1: LECTURA DEL TECLADO MATRICIAL
  // ==========================================
  char tecla = teclado.getKey();
  if (tecla) {
    procesarTeclado(tecla);
  }

  // ==========================================
  // BLOQUE 2: LECTURA DE SENSOR Y CONTROL TÉRMICO
  // ==========================================
  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnterior >= intervaloMedicion) {
    tiempoAnterior = tiempoActual; 

    sensors.requestTemperatures(); 
    float lectura = sensors.getTempCByIndex(0);

    if (lectura != DEVICE_DISCONNECTED_C) {
      tempActual = lectura;
    }

    // Si no estamos configurando por teclado, evaluamos histéresis
    if (!modoConfig) {
      if (tempActual >= HT) {
        calentando = false; // Cambia a modo Enfriamiento
      } 
      else if (tempActual <= LT) {
        calentando = true;  // Cambia a modo Calentamiento
      }

      // Control de Actuadores según el estado
      if (calentando) {
        digitalWrite(RELAY_FOCO, LOW);     // Encendido Foco
        digitalWrite(LED_ROJO, HIGH);      // Encendido LED Rojo
        digitalWrite(RELAY_PELTIER, HIGH); // Apagado Peltier
        digitalWrite(RELAY_VENT1, HIGH);   // Apagado Vent 1
        digitalWrite(RELAY_VENT2, HIGH);   // Apagado Vent 2
        digitalWrite(RELAY_VENT3, HIGH);   // Apagado Vent 3
        digitalWrite(LED_AZUL, LOW);       // Apagado LED Azul
      } else {
        digitalWrite(RELAY_FOCO, HIGH);    // Apagado Foco
        digitalWrite(LED_ROJO, LOW);       // Apagado LED Rojo
        digitalWrite(RELAY_PELTIER, LOW);  // Encendido Peltier
        digitalWrite(RELAY_VENT1, LOW);    // Encendido Vent 1
        digitalWrite(RELAY_VENT2, LOW);    // Encendido Vent 2
        digitalWrite(RELAY_VENT3, LOW);    // Encendido Vent 3 (Ayuda a la celda)
        digitalWrite(LED_AZUL, HIGH);      // Encendido LED Azul
      }
    }

    if (!modoConfig) {
      actualizarPantalla();
    }
  }
}

// ==========================================
// FUNCIÓN PARA GESTIONAR LAS TECLAS
// ==========================================
void procesarTeclado(char t) {
  if (t == 'A') {
    modoConfig = true;
    tipoConfig = 'A';
    bufferTeclado = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Nuevo HT (Max):");
    lcd.setCursor(0, 1);
    lcd.print("_");
    return;
  }

  if (t == 'B') {
    modoConfig = true;
    tipoConfig = 'B';
    bufferTeclado = "";
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Nuevo LT (Min):");
    lcd.setCursor(0, 1);
    lcd.print("_");
    return;
  }

  if (modoConfig) {
    if (t >= '0' && t <= '9') {
      if (bufferTeclado.length() < 2) {
        bufferTeclado += t;
        lcd.setCursor(0, 1);
        lcd.print(bufferTeclado + "C  ");
      }
    } 
    else if (t == '#') {
      int valorTemp = bufferTeclado.toInt();
      
      if (tipoConfig == 'A') { 
        if (valorTemp > LT && valorTemp <= 80) {
          HT = valorTemp;
          lcd.clear();
          lcd.print("HT Actualizado!");
          delay(1000);
        } else {
          lcd.clear();
          lcd.print("Error: Invalido");
          delay(1200);
        }
      } 
      else if (tipoConfig == 'B') { 
        if (valorTemp < HT && valorTemp >= 0) {
          LT = valorTemp;
          lcd.clear();
          lcd.print("LT Actualizado!");
          delay(1000);
        } else {
          lcd.clear();
          lcd.print("Error: Invalido");
          delay(1200);
        }
      }
      modoConfig = false;
      actualizarPantalla();
    } 
    else if (t == '*') {
      modoConfig = false;
      actualizarPantalla();
    }
  }
}

// ==========================================
// FUNCIÓN AUXILIAR: ACTUALIZAR PANTALLA LCD
// ==========================================
void actualizarPantalla() {
  lcd.setCursor(0, 0);
  lcd.print("HT:");
  lcd.print(HT);
  lcd.print("C  ");

  lcd.setCursor(8, 0);
  lcd.print("T:");
  lcd.print(tempActual, 1);
  lcd.print((char)223);
  lcd.print("C ");

  lcd.setCursor(0, 1);
  lcd.print("LT:");
  lcd.print(LT);
  lcd.print("C  ");

  lcd.setCursor(8, 1);
  if (calentando) {
    lcd.print("FOCO ON ");
  } else {
    lcd.print("COOL ON ");
  }
}
```

---

## 🖥️ Resultado esperado

### Pantalla LCD 16×2 y Navegación por Teclado

**1. Modo Operación Normal:**
```text
┌────────────────┐
│HT:35C  T:28.5°C│
│LT:25C  FOCO ON │
└────────────────┘
```

**2. Modo Configuración (al presionar tecla `A` o `B`):**
- Presionar **`A`**: Abre la captura del límite superior (`HT`), válido entre `LT + 1` y `80 °C`.
- Presionar **`B`**: Abre la captura del límite inferior (`LT`), válido entre `0` y `HT - 1 °C`.
- Teclas **`0`–`9`**: Ingresan hasta 2 dígitos en pantalla.
- Tecla **`#`**: Valida y guarda el nuevo límite (`"HT Actualizado!"` / `"Error: Invalido"`).
- Tecla **`*`**: Cancela la edición y regresa a la pantalla principal sin alterar los valores previos.

```text
┌────────────────┐
│Nuevo HT (Max): │
│42C             │
└────────────────┘
```

### Matriz de estados de salida

| Estado del Sistema | Relé 1 (Foco) | Relé 2 (Peltier) | Relés 3, 4 y 5 (Vent 1, 2 y 3) | LED Rojo (`GPIO 16`) | LED Azul (`GPIO 17`) |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Calentando (`FOCO ON`)** | **ON** (`LOW`) | OFF (`HIGH`) | OFF (`HIGH`) | **ON** (`HIGH`) | OFF (`LOW`) |
| **Enfriando (`COOL ON`)** | OFF (`HIGH`) | **ON** (`LOW`) | **ON** (`LOW`) | OFF (`LOW`) | **ON** (`HIGH`) |

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi:
- `board-esp32-devkit-c-v4`
- `wokwi-membrane-keypad`
- `wokwi-ds18b20`
- `wokwi-lcd1602` (`pins: "i2c"`)
- `wokwi-relay-module` (x5)
- `wokwi-led` (x2: azul y rojo)
- `wokwi-resistor` (x3: 4700 Ω para DS18B20, 1000 Ω x2 para LEDs)
- `wokwi-breadboard` (x2)

### Estructura de archivos recomendada

```text
controlador-temperatura-keypad-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard",
      "id": "bb1",
      "top": -145.8,
      "left": -53.2,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -145.8,
      "left": -254.8,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 57.6, "left": 120.04, "attrs": {} },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -24.85,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -44.05,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-lcd1602",
      "id": "lcd1",
      "top": -118.4,
      "left": 399.2,
      "attrs": { "pins": "i2c" }
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay1",
      "top": 447.8,
      "left": -16.4,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay2",
      "top": 447.8,
      "left": -83.6,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay3",
      "top": 447.8,
      "left": -150.8,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay4",
      "top": 447.8,
      "left": -218,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay5",
      "top": 447.8,
      "left": -285.2,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "wokwi-gnd", "id": "gnd2", "top": 0, "left": -135, "attrs": {} },
    {
      "type": "wokwi-ds18b20",
      "id": "temp1",
      "top": 162.07,
      "left": 455.28,
      "attrs": { "temperature": "82.8" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": 157.55,
      "left": 38.4,
      "attrs": { "value": "4700" }
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -90,
      "left": -101.8,
      "attrs": { "color": "blue", "flip": "" }
    },
    {
      "type": "wokwi-led",
      "id": "led2",
      "top": -42,
      "left": -92.2,
      "attrs": { "color": "red", "flip": "" }
    },
    { "type": "wokwi-membrane-keypad", "id": "keypad1", "top": 36.4, "left": 495.2, "attrs": {} }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "relay1:VCC", "bb2:tp.2", "red", [ "v-124.8", "h-105.6", "v9.6" ] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h-143.85" ] ],
    [ "relay1:GND", "bb2:tn.3", "black", [ "v-115.2", "h-105.2", "v-76.8" ] ],
    [ "relay2:VCC", "bb2:tp.4", "red", [ "v-105.6", "h-67.2", "v-96", "h9.6" ] ],
    [ "relay2:GND", "bb2:tn.5", "black", [ "v-96", "h-66.8", "v-115.2" ] ],
    [ "relay3:VCC", "bb2:tp.6", "red", [ "v-86.4", "h-19.2", "v-134.4" ] ],
    [ "relay3:GND", "bb2:tn.7", "black", [ "v-76.8", "h-18.8", "v-163.2" ] ],
    [ "relay4:VCC", "bb2:tp.8", "red", [ "v0" ] ],
    [ "relay4:GND", "bb2:tn.9", "black", [ "v-259.2", "h0.4" ] ],
    [ "relay5:VCC", "bb2:tp.10", "red", [ "v0" ] ],
    [ "relay5:GND", "bb2:tn.11", "black", [ "v-288", "h0.4" ] ],
    [ "relay1:IN", "bb2:10b.i", "violet", [ "v-134.4", "h77" ] ],
    [ "relay2:IN", "bb2:9b.h", "blue", [ "v-86.4", "h134.6" ] ],
    [ "relay3:IN", "bb2:8b.g", "green", [ "v-67.2", "h192.2", "v-9.6" ] ],
    [ "relay4:IN", "bb2:7b.f", "gold", [ "v-57.6", "h230.6", "v-153.6" ] ],
    [ "relay5:IN", "bb2:5b.f", "orange", [ "v-48", "h307.4" ] ],
    [ "lcd1:GND", "bb2:tn.30", "black", [ "v0" ] ],
    [ "esp:GND.1", "bb2:tn.1", "black", [ "h-124.65", "v28.8" ] ],
    [ "led2:A", "bb2:30t.a", "green", [ "v0", "h28.4", "v-19.2" ] ],
    [ "led1:A", "bb2:32t.b", "green", [ "v9.6", "h28.4" ] ],
    [ "led1:C", "gnd2:GND", "green", [ "v0", "h-38.4" ] ],
    [ "led2:C", "gnd2:GND", "green", [ "v0" ] ],
    [ "lcd1:SDA", "bb1:14t.e", "green", [ "h-67.2", "v0.2" ] ],
    [ "lcd1:SCL", "bb1:17t.e", "green", [ "h-124.8", "v0.3" ] ],
    [ "esp:3V3", "bb1:bp.17", "red", [ "h-9.45", "v-29.6" ] ],
    [ "esp:GND.3", "bb1:bn.10", "black", [ "h0" ] ],
    [ "temp1:GND", "bb1:bn.2", "black", [ "v0" ] ],
    [ "temp1:VCC", "bb1:bp.1", "red", [ "v38.4", "h-124.8" ] ],
    [ "temp1:DQ", "bb2:11b.h", "orange", [ "v-163.2", "h-19.2" ] ],
    [ "r3:1", "bb1:bp.19", "red", [ "v0" ] ],
    [ "keypad1:R1", "bb1:18t.e", "green", [ "v9.6", "h-278.4", "v-288", "h76.8" ] ],
    [ "keypad1:R2", "bb1:12t.e", "green", [ "v19.2", "h-298", "v-240", "h-28.8" ] ],
    [ "keypad1:R3", "bb1:11t.e", "green", [ "v28.8", "h-317.1", "v-9.6" ] ],
    [ "keypad1:R4", "bb1:10t.e", "green", [ "v38.4", "h-336.2", "v-9.6" ] ],
    [ "keypad1:C1", "bb1:7t.e", "green", [ "v48", "h-355.3", "v-9.6" ] ],
    [ "keypad1:C2", "bb1:5t.e", "green", [ "v57.6", "h-374.4", "v-211.2" ] ],
    [ "keypad1:C3", "bb1:4t.e", "green", [ "v67.2", "h-0.15" ] ],
    [
      "keypad1:C4",
      "bb2:13b.f",
      "green",
      [ "v76.8", "h-451.5", "v-115.2", "h0", "v-307.2", "h-134.4", "v115.2" ]
    ],
    [ "bb2:30b.j", "bb1:8t.b", "green", [ "h0" ] ],
    [ "bb2:32b.j", "bb1:9t.c", "green", [ "h0" ] ],
    [ "lcd1:VCC", "bb2:tp.29", "red", [ "h0" ] ],
    [ "esp:0", "bb1:6t.a", "", [ "$bb" ] ],
    [ "esp:2", "bb1:5t.a", "", [ "$bb" ] ],
    [ "esp:4", "bb1:7t.a", "", [ "$bb" ] ],
    [ "esp:5", "bb1:10t.a", "", [ "$bb" ] ],
    [ "esp:15", "bb1:4t.a", "", [ "$bb" ] ],
    [ "esp:16", "bb1:8t.a", "", [ "$bb" ] ],
    [ "esp:17", "bb1:9t.a", "", [ "$bb" ] ],
    [ "esp:18", "bb1:11t.a", "", [ "$bb" ] ],
    [ "esp:19", "bb1:12t.a", "", [ "$bb" ] ],
    [ "esp:21", "bb1:14t.a", "", [ "$bb" ] ],
    [ "esp:22", "bb1:17t.a", "", [ "$bb" ] ],
    [ "esp:23", "bb1:18t.a", "", [ "$bb" ] ],
    [ "esp:GND.2", "bb1:19t.a", "", [ "$bb" ] ],
    [ "esp:TX", "bb1:16t.a", "", [ "$bb" ] ],
    [ "esp:RX", "bb1:15t.a", "", [ "$bb" ] ],
    [ "esp:GND.3", "bb1:13t.a", "", [ "$bb" ] ],
    [ "esp:D1", "bb1:3t.a", "", [ "$bb" ] ],
    [ "esp:D0", "bb1:2t.a", "", [ "$bb" ] ],
    [ "esp:CLK", "bb1:1t.a", "", [ "$bb" ] ],
    [ "esp:12", "bb2:7b.j", "", [ "$bb" ] ],
    [ "esp:13", "bb2:5b.j", "", [ "$bb" ] ],
    [ "esp:14", "bb2:8b.j", "", [ "$bb" ] ],
    [ "esp:25", "bb2:11b.j", "", [ "$bb" ] ],
    [ "esp:26", "bb2:10b.j", "", [ "$bb" ] ],
    [ "esp:27", "bb2:9b.j", "", [ "$bb" ] ],
    [ "esp:32", "bb2:13b.j", "", [ "$bb" ] ],
    [ "esp:33", "bb2:12b.j", "", [ "$bb" ] ],
    [ "esp:34", "bb2:15b.j", "", [ "$bb" ] ],
    [ "esp:35", "bb2:14b.j", "", [ "$bb" ] ],
    [ "esp:3V3", "bb2:19b.j", "", [ "$bb" ] ],
    [ "esp:EN", "bb2:18b.j", "", [ "$bb" ] ],
    [ "esp:VP", "bb2:17b.j", "", [ "$bb" ] ],
    [ "esp:VN", "bb2:16b.j", "", [ "$bb" ] ],
    [ "esp:GND.1", "bb2:6b.j", "", [ "$bb" ] ],
    [ "esp:D2", "bb2:4b.j", "", [ "$bb" ] ],
    [ "esp:D3", "bb2:3b.j", "", [ "$bb" ] ],
    [ "esp:CMD", "bb2:2b.j", "", [ "$bb" ] ],
    [ "esp:5V", "bb2:1b.j", "", [ "$bb" ] ],
    [ "r1:1", "bb2:30t.c", "", [ "$bb" ] ],
    [ "r1:2", "bb2:30b.g", "", [ "$bb" ] ],
    [ "r2:1", "bb2:32t.c", "", [ "$bb" ] ],
    [ "r2:2", "bb2:32b.g", "", [ "$bb" ] ],
    [ "r3:1", "bb2:11t.c", "", [ "$bb" ] ],
    [ "r3:2", "bb2:11b.g", "", [ "$bb" ] ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **El sistema muestra `"Error: Invalido"` al confirmar con `#`** | Límite fuera de rango o cruce de consignas (`HT <= LT`) | Asegurar que `HT` sea mayor a `LT` (hasta `80 °C`) y que `LT` sea menor a `HT` (desde `0 °C`). |
| **Algunas teclas del Keypad no responden o marcan otra tecla** | Orden invertido de pines entre filas (`R1–R4`) y columnas (`C1–C4`) | Verificar el orden del conector físico de 8 pines del teclado respecto a `pinesFilas` y `pinesCols`. |
| **El ESP32 no entra en modo programación al subir código** | Tecla presionada en `GPIO 2`, `GPIO 15` o carga en `GPIO 12` | No presionar las teclas de la columna `C2` (`2, 5, 8, 0`) o `C3` (`3, 6, 9, #`) durante el flasheo por USB. |
| **La temperatura marca `0.0 °C` y no cambia** | Falta resistencia *pull-up* en `GPIO 25` o sensor desconectado | Confirmar la resistencia de **4.7 kΩ** entre `GPIO 25` (`DQ`) y `3.3 V`. |
| **Caída de voltaje al activar los relevadores** | Corriente insuficiente desde el puerto USB | Alimentar el banco de 5 relevadores y las cargas de 12 V con fuentes externas independientes compartiendo `GND`. |

---

## 🧠 Conceptos aprendidos

### 1. Barrido Matricial (*Key Scanning*) en 4×4
Para leer 16 teclas empleando únicamente 8 pines del microcontrolador, la librería `Keypad` configura las columnas (`C1–C4`) como salidas que se ponen en estado `LOW` secuencialmente mientras lee las filas (`R1–R4`) con resistencias *pull-up* internas activadas, identificando la intersección exacta $(R_i, C_j)$ presionada sin requerir 16 entradas independientes.

### 2. Interfaz de Edición Modal con Validación de Histéresis
Mientras `modoConfig` es `true`, el sistema congela la actualización periódica del LCD para evitar que la lectura de temperatura sobrescriba los dígitos que el usuario está introduciendo, manteniendo intacta la banda de histéresis:

```text
Temperatura (°C)
  80 °C ┼───────────────────────────────── (Máximo permitido por teclado)
   HT   ┼───────┐                 ┌───────► Apaga Foco │ Enciende Peltier + Vent 1, 2 y 3
        │       │                 │
        │  Calentando         Enfriando
        │  (FOCO ON)          (COOL ON)
        │       │                 │
   LT   ┼───────┴─────────────────┴───────► Apaga Peltier + Vents │ Enciende Foco
   0 °C ┼───────────────────────────────── (Mínimo permitido por teclado)
```

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
  Inicializar Serial, LCD I2C y DS18B20 (GPIO 25)
                 │
                 ▼
  Configurar Salidas (5 Relés y 2 LEDs) y Keypad 4×4
                 │
                 ▼
  ┌──────► Leer Teclado Matricial (teclado.getKey())
  │              │
  │         ¿Tecla pulsada? ── SÍ ──► Procesar A / B / 0-9 / # / *
  │              │                    (Activa modoConfig y valida rangos)
  │             NO
  │              │
  │              ▼
  │     ¿Pasaron 1000 ms (millis)? ── NO ──┐
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Leer DS18B20 (OneWire)              │
  │              │                         │
  │              ▼                         │
  │     ¿modoConfig == false? ─────── NO ──┤
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │     Evaluar Histéresis (HT / LT)       │
  │              │                         │
  │         ┌────┴────┐                    │
  │         │         │                    │
  │   ¿Calentando?    │                    │
  │         │         │                    │
  │        SÍ        NO                    │
  │         │         │                    │
  │         ▼         ▼                    │
  │    Foco ON     Peltier + 3 Vents ON    │
  │    LED Rojo    LED Azul                │
  │         │         │                    │
  │         └────┬────┘                    │
  │              ▼                         │
  │     Actualizar Pantalla LCD            │
  │              │                         │
  └──────────────┴─────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y el circuito para aprovechar las teclas disponibles del teclado matricial (`C` y `D`) y mejorar la seguridad operativa:

### Nivel 1 — Básico
1. Asignar la tecla **`C`** para mostrar temporalmente en el LCD el estado detallado de los actuadores (`"PELTIER+3VENTS"` o `"FOCO CALEFACTOR"`).
2. Asignar la tecla **`D`** como **Paro de Emergencia / Pausa del Sistema**, apagando inmediatamente los 5 relevadores (`HIGH`) y mostrando `"SISTEMA DETENIDO"` en el LCD hasta volver a presionar `D`.

### Nivel 2 — Intermedio
1. Agregar un **tiempo de espera (timeout) de 10 segundos** dentro de `modoConfig`: si el usuario presiona `A` o `B` pero no confirma con `#`, el sistema cancela automáticamente la edición y regresa a la pantalla principal.
2. Guardar los límites configurados (`HT` y `LT`) en la memoria flash no volátil del ESP32 utilizando la librería `Preferences.h`, conservando la configuración tras un corte de energía.

### Nivel 3 — Integración
1. Agregar un **buzzer piezoeléctrico** para emitir confirmación sonora corta (`beep`) en cada pulsación válida del teclado y una alarma intermitente si la temperatura supera `HT + 5 °C` o si el sensor DS18B20 se desconecta.
2. Implementar un **control de acceso por contraseña** (PIN de 4 dígitos mediante el teclado 4×4) antes de permitir modificar los parámetros críticos `HT` y `LT`.

---

## 📈 Extensión: Controlador térmico industrial con interfaz local protegida

A partir de esta arquitectura que combina entrada numérica directa (`Keypad 4×4`), sensado digital (`OneWire`) y control de potencia multicanal, el sistema puede escalarse hacia equipos de laboratorio e industria:

```text
  Keypad 4×4 (Ingreso HT/LT y PIN) ──┐
                                      ├──► ESP32 (Control Histéresis) ──► Banco de 5 Relés ──► Planta Térmica
  Sensor DS18B20 (Retroalimentación) ─┘             │
                                                    ▼
                                              LCD 16×2 I2C (HMI)
```

---

## 📌 Competencias desarrolladas

- Escaneo y decodificación de **teclados matriciales 4×4** en microcontroladores ESP32.
- Diseño de interfaces humano-máquina (HMI) modales con validación de entrada numérica y manejo de errores.
- Adquisición de temperatura digital mediante el bus **OneWire** y sensores **DS18B20**.
- Control coordinado de bancos de relevadores (*Active-Low*) y sistemas de disipación térmica.
- Programación concurrente no bloqueante mediante `millis()` en C/C++ para ESP32.

---

## 👨‍💻 Autores

**Ángel de Jesús Alaniz Guerrero**  
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**  

Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos para instrumentación, control térmico y automatización mecatrónica.
````[cite: 6]
