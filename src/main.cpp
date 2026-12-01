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

// Pin del sensor DS18B20 (Alimentado a 3.3V)
const int ONE_WIRE_BUS = 25; 
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Pines de Actuadores (Relés - Lógica activa en LOW)
const int RELAY_FOCO = 26;    // IN1 - Calentamiento
const int RELAY_PELTIER = 27; // IN2 - Enfriamiento
const int RELAY_VENT1 = 14;   // IN3 - Ventilador 1
const int RELAY_VENT2 = 12;   // IN4 - Ventilador 2
const int RELAY_VENT3 = 13;   // IN5 - Ventilador 3 (Acompaña a la Peltier)

// Pines para los LEDs Indicadores (Ubicados en TX2 y RX2)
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
char tipoConfig = ' '; // 'A' para HT, 'B' para LT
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