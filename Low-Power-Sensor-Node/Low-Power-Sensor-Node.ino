/*
 * Ultra-Low Power Sensor Node v1.0
 * Chip: ATtiny1616
 * Author: Miguel San Martin
 * * Dependencies (Install via Library Manager):
 * 1. Adafruit BME280 Library
 * 2. Adafruit Unified Sensor
 */

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>

// --- Configuración de Pines (Hardware Mapping) ---
//
// Wire (I2C) usa por defecto PA1(SDA) y PA2(SCL)

#define BT_ENABLE_PIN   PIN_PB3  // Pin EN del HM-10
#define BT_STATE_PIN    PIN_PB2  // Pin STATE del HM-10 

// --- Configuración del BME280 ---
Adafruit_BME280 bme; // I2C

// --- Variables de Tiempo ---
// 
// 
// 
// 19 ciclos de 32s ~= 608 segundos (~10 minutos)
const int SLEEP_CYCLES = 19; 
volatile int cycles_count = 0;

void setup() {
  // 1. Configurar Pines
  pinMode(BT_ENABLE_PIN, OUTPUT);
  pinMode(BT_STATE_PIN, INPUT);
  
  // Apagar BT al inicio para configurar
  digitalWrite(BT_ENABLE_PIN, LOW);

  // 2. Iniciar Serial (Comunicación con Bluetooth)
  // El HM-10 suele venir por defecto a 9600 baudios
  Serial.begin(9600);
  
  // 3. Iniciar I2C y Sensor
  Wire.begin(); // Usa PA1 y PA2 automáticamente en ATtiny1616
  
  // Esperar un momento a que el sensor arranque
  delay(100);
  
  unsigned status;
  // Dirección 0x76 (SDO a GND)
  status = bme.begin(0x76);  

  if (!status) {
    // Si falla, encendemos el BT para avisar y nos quedamos en bucle
    digitalWrite(BT_ENABLE_PIN, HIGH);
    delay(500);
    Serial.println("Error: BME280 not found.");
    while (1);
  }

  // 4. Configurar el Temporizador de Sueño (RTC PIT)
  // Habilitamos el reloj interno de 32KHz para el RTC
  RTC.CLKSEL = RTC_CLKSEL_INT32K_gc; 
  
  // Esperamos a que el oscilador se estabilice
  while (RTC.STATUS > 0);
  
  // Configuramos el periodo del PIT a 32 segundos (Cycles 32768)
  // 
  RTC.PITCTRLA = RTC_PIT_PERIOD_CYC32768_gc | RTC_PIT_PITEN_bm; 
}

void loop() {

  // 1. Encender Bluetooth
  digitalWrite(BT_ENABLE_PIN, HIGH);
  
  // Dar tiempo al módulo HM-10 para despertar y reconectar (si hay algo cerca)
  // 500ms suele ser suficiente para que esté listo para recibir comandos UART
  delay(500); 

  // 2. Leer Sensores
  float temp = bme.readTemperature();
  float hum = bme.readHumidity();
  float pres = bme.readPressure() / 100.0F;

  // 3. Enviar Datos
  // Formato CSV simple: T:25.4,H:50.2,P:1013.2
  Serial.print("T:");
  Serial.print(temp);
  Serial.print(",H:");
  Serial.print(hum);
  Serial.print(",P:");
  Serial.println(pres);

  // Esperar a que salgan todos los datos del buffer Serial antes de cortar energía
  Serial.flush(); 
  
  // 4. Apagar Bluetooth
  digitalWrite(BT_ENABLE_PIN, LOW);

  // --- LÓGICA DE SUEÑO PROFUNDO ---
  // 
  cycles_count = 0;
  while (cycles_count < SLEEP_CYCLES) {
    goToSleep(); 
    // Al despertar (por la interrupción del PIT), el código sigue aquí
    cycles_count++;
  }
}

// Rutina para dormir el procesador
void goToSleep() {
  set_sleep_mode(SLEEP_MODE_PWR_DOWN); // Modo de máximo ahorro
  sleep_enable();
  
  // Habilitar interrupción del PIT
  RTC.PITINTCTRL = RTC_PI_bm;
  
  sei(); // Asegurar que las interrupciones globales estén activas
  
  sleep_cpu(); // ¡A dormir!
  
  // --- Zzzzz ---
  
  // Al despertar:
  sleep_disable();
  // Deshabilitar interrupción del PIT para que no moleste durante el trabajo
  RTC.PITINTCTRL = 0;
}

// Vector de Interrupción del RTC PIT (Necesario para despertar)
ISR(RTC_PIT_vect) {
  // Limpiar la bandera de interrupción para permitir la siguiente
  RTC.PITINTFLAGS = RTC_PI_bm;
}