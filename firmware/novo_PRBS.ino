#include <Arduino.h>
#include "prbs_data.h" // Vetor pre-gerado no MATLAB (valores 540 e 690)

// --- PINAGEM ---
const int pinoPWM = 32; // Gate do MOSFET / transistor dos resistores
const int pinoTp  = 34; // Sensor LM35DZ - Temperatura do Processo (Tp)
const int pinoTa  = 35; // Sensor LM35DZ - Temperatura Ambiente (Ta)

// --- CONFIGURACAO PWM (12 bits) ---
const int pwmFreq      = 5000; // 5 kHz
const int pwmResolucao = 12;   // 0 a 4095

// --- TEMPORIZACAO E OVERSAMPLING ---
const unsigned long Ts_ms = 1000UL; // 1 segundo exato conforme roteiro
const int NUM_AMOSTRAS_ADC = 64;    // Oversampling para rejeitar ruido interno do ADC SAR

unsigned long tempoAnterior = 0;
unsigned long prbsIndex = 0;
bool ensaioConcluido = false;

float lerTemperaturaFiltrada(int pino) {
  unsigned long somaMv = 0;
  for (int i = 0; i < NUM_AMOSTRAS_ADC; i++) {
    somaMv += analogReadMilliVolts(pino);
    delayMicroseconds(500); // 64 * 0.5 ms = 32 ms por canal (espaca leituras sobre multiplos ciclos PWM)
  }
  float mediaMv = (float)somaMv / (float)NUM_AMOSTRAS_ADC;
  return mediaMv / 10.0f; // LM35DZ: 10 mV / °C
}

void setup() {
  Serial.begin(115200);

  // Atenuacao 0 dB (~1,1 V fundo de escala) para maxima resolucao na faixa de 0 a 1 V do LM35DZ
  analogSetAttenuation(ADC_0db);

  // Configura PWM e mantem desligado no boot
  ledcAttach(pinoPWM, pwmFreq, pwmResolucao);
  ledcWrite(pinoPWM, 0);

  delay(2000); // Estabilizacao inicial
  tempoAnterior = millis();
}

void loop() {
  if (ensaioConcluido) {
    ledcWrite(pinoPWM, 0);
    delay(1000);
    return;
  }

  unsigned long tempoAtual = millis();

  if (tempoAtual - tempoAnterior >= Ts_ms) {
    tempoAnterior += Ts_ms;

    if (prbsIndex < PRBS_LENGTH) {
      // 1. Aplica o PWM pre-calculado (540 ou 690)
      uint16_t pwmVal = prbs_signal[prbsIndex];
      ledcWrite(pinoPWM, pwmVal);

      // 2. Leitura com oversampling de 64 amostras (total ~64 ms dentro do ciclo de 1000 ms)
      float tempTp = lerTemperaturaFiltrada(pinoTp);
      float tempTa = lerTemperaturaFiltrada(pinoTa);

      // 3. Envio Serial: "PWM,Tp,Ta"
      Serial.print(pwmVal);
      Serial.print(",");
      Serial.print(tempTp, 3);
      Serial.print(",");
      Serial.println(tempTa, 3);

      prbsIndex++;
    } else {
      ledcWrite(pinoPWM, 0);
      ensaioConcluido = true;
      Serial.println("FIM_DO_ENSAIO");
    }
  }
}