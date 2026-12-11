#include <Arduino.h>

// --- CONFIGURAÇÃO DE PINOS ---
const int pinoAtuador = 32;       // D32: PWM do Aquecedor (Resistores)
const int pinoTp = 34;            // D34 (AD1): Leitura direta do LM35DZ (Processo - Entrada)
const int pinoPerturbacao = 22;   // D22: Saída PWM de perturbação para o MOSFET

const int freq = 5000;
const int resolucaoBits = 12;     // 0 a 4095 (12 bits)

// --- TEMPO DE AMOSTRAGEM ---
const unsigned long Ts_ms = 650;  // Ts = 0.65 segundos (650 milissegundos)
unsigned long ultimoTempo = 0;

// --- VARIÁVEIS DO CONTROLADOR PI DISCRETO (INCREMENTAL / DELTA U) ---
float delta_u_k = 0.0, delta_u_k1 = 0.0;
float e_k = 0.0, e_k1 = 0.0;

// --- PONTO DE OPERAÇÃO E LIMITES DE SEGURANÇA ---
const float u_op = 540.0;     // PWM base para manter ~55°C (na escala de 12 bits)
const float u_min = 0.0;
const float u_max = 819.0;    // Limite máximo de segurança mantido em 819 (20%)

void setup() {
  Serial.begin(115200);
  
  // CONFIGURAÇÃO OBRIGATÓRIA DO ADC:
  // Atenção de 0 dB ideal para a excursão de ~1V do LM35
  analogSetAttenuation(ADC_0db);

  // Inicializa os canais PWM utilizando o Core 3.x da ESP32
  ledcAttach(pinoAtuador, freq, resolucaoBits);
  ledcAttach(pinoPerturbacao, freq, resolucaoBits);
}

void loop() {
  unsigned long tempoAtual = millis();

  // Executa o algoritmo estritamente a cada Ts_ms (0.65 s)
  if (tempoAtual - ultimoTempo >= Ts_ms) {
    ultimoTempo = tempoAtual;

    // --- TESTE DE PERTURBAÇÃO (3600 segundos = 1 hora no total) ---
    // - Bloco 1 (0 a 1800s): Onda Triangular (6 ciclos de 300s)
    // - Bloco 2 (1800s a 3600s): Onda Senoidal (6 ciclos de 300s)
    unsigned long tempoTotalTeste = 3600000UL; 
    unsigned long tempoNoTeste = tempoAtual % tempoTotalTeste;

    float val_norm = 0.0; 
    unsigned long periodoOnda = 150000UL; // Período de 1 ciclo = 300 s (5 min)

    if (tempoNoTeste < 1800000UL) {
      // --- ETAPA 1: ONDA TRIANGULAR (0 a 1800s - 6 ciclos completos) ---
      unsigned long t_ciclo = tempoNoTeste % periodoOnda;
      float meioPeriodo = periodoOnda / 2.0f;
      if (t_ciclo < meioPeriodo) {
        val_norm = (float)t_ciclo / meioPeriodo;
      } else {
        val_norm = 2.0f - ((float)t_ciclo / meioPeriodo);
      }
    } else {
      // --- ETAPA 2: ONDA SENOIDAL (1800s a 3600s - 6 ciclos completos) ---
      unsigned long t_ciclo = (tempoNoTeste - 1800000UL) % periodoOnda;
      float omega = (2.0f * PI * (t_ciclo / 1000.0f)) / (periodoOnda / 1000.0f); 
      val_norm = (sin(omega) + 1.0f) / 2.0f; // Varia suavemente de 0.0 a 1.0
    }

    // --- FAIXA DE PERTURBAÇÃO SUAVIZADA (1.0V A 1.4V) ---
    float tensao_min = 1.0f;
    float tensao_max = 1.7f; 
    float tensao_perturbacao = tensao_min + val_norm * (tensao_max - tensao_min);

    // Converte a tensão calculada para o PWM de 12 bits da ESP32 (0 a 4095)
    float pwm_perturbacao = (tensao_perturbacao / 3.3f) * 4095.0f;
    ledcWrite(pinoPerturbacao, (int)pwm_perturbacao);

    // --- 1. GERAÇÃO DA REFERÊNCIA (600s em 50°C e 600s em 60°C -> Período Total = 1200s) ---
    unsigned long periodoRef = 600000UL; // 1200 segundos (20 min)
    unsigned long tempoNoCicloRef = tempoAtual % periodoRef;
    float r_k = (tempoNoCicloRef < 300000UL) ? 50.0f : 60.0f; // 600s para cada patamar

    // --- 2. LEITURA DIRETA DO LM35DZ (GPIO 34) ---
    int mvTp = analogReadMilliVolts(pinoTp);
    float y_k = mvTp / 10.0f;     // Converte milivolts para °C

    // --- 3. CÁLCULO DO ERRO ---
    e_k = r_k - y_k;

    // --- 4. CÁLCULO DO INCREMENTO DA AÇÃO DE CONTROLE (Delta U) ---
     delta_u_k = delta_u_k1 + (52.846f * e_k) - (49.7154f * e_k1);

    // --- 5. COMPOSIÇÃO DO PWM TOTAL (Ponto de Operação + Incremento) ---
    float pwm_total = u_op + delta_u_k;

    // --- 6. SATURAÇÃO COM ANTI-WINDUP POR CLAMPING ---
    if (pwm_total > u_max) {
      pwm_total = u_max;
      delta_u_k = u_max - u_op; 
    } else if (pwm_total < u_min) {
      pwm_total = u_min;
      delta_u_k = u_min - u_op; 
    }

    // Atualização dos estados anteriores
    delta_u_k1 = delta_u_k; 
    e_k1 = e_k;

    // --- 7. ACIONAMENTO DOS RESISTORES DE AQUECIMENTO (GPIO 32) ---
    ledcWrite(pinoAtuador, (int)pwm_total);

    // --- 8. MONITORAMENTO SERIAL ---
    Serial.print("Referencia:");       Serial.print(r_k);
    Serial.print(",Temperatura:");     Serial.print(y_k);
    Serial.print(",PWM_Aquecedor:");   Serial.print(pwm_total);
    Serial.print(",Perturbacao_V:");   Serial.println(tensao_perturbacao);
  }
}