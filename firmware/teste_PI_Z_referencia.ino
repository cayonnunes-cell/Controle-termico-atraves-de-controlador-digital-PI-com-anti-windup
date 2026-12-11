#include <Arduino.h>

// --- CONFIGURAÇÃO DE PINOS (Idêntica ao seu código de PO) ---
const int pinoAtuador = 32;  // Pino D32 ligado ao transistor dos resistores
const int pinoTp = 34;       // Pino D34 (AD1 - Temperatura do Processo)
const int pinoTa = 22;       // Pino D22 (AD2 - Temperatura Ambiente)

const int freq = 5000;
const int resolucaoBits = 12; // 0 a 4095 (12 bits)

// --- TEMPO DE AMOSTRAGEM ---
const unsigned long Ts_ms = 650; // Ts = 0.65 segundos (650 milissegundos)
unsigned long ultimoTempo = 0;

// --- VARIÁVEIS DO CONTROLADOR PI DISCRETO (INCREMENTAL / DELTA U) ---
float delta_u_k = 0.0, delta_u_k1 = 0.0;
float e_k = 0.0, e_k1 = 0.0;

// --- PONTO DE OPERAÇÃO E LIMITES DE SEGURANÇA ---
const float u_op = 540.0;    // PWM base para manter ~55°C (na escala de 12 bits)
const float u_min = 0.0;
const float u_max = 819.0;   // Limite máximo de segurança (20% de 4095)

void setup() {
  Serial.begin(115200);
  
  // CONFIGURAÇÃO OBRIGATÓRIA: 
  // Configura o ADC para atenuação de 0 dB (ideal para a excursão de ~1V do LM35)
  analogSetAttenuation(ADC_0db);

  // Inicializa o PWM utilizando o Core 3.x (exatamente como no seu código de PO)
  ledcAttach(pinoAtuador, freq, resolucaoBits);
}

void loop() {
  unsigned long tempoAtual = millis();

  // Executa o algoritmo estritamente a cada Ts_ms (0.65 s)
  if (tempoAtual - ultimoTempo >= Ts_ms) {
    ultimoTempo = tempoAtual;

    // 1. GERAÇÃO DA REFERÊNCIA
    // Oscila de 400 em 400 segundos entre 50°C e 60°C (800 segundos o ciclo total)
    unsigned long periodoTotal = 200000UL; 
    unsigned long tempoNoCiclo = tempoAtual % periodoTotal;
    float r_k = (tempoNoCiclo < 100000UL) ? 50.0f : 60.0f;

    // 2. LEITURA DOS SENSORES EM MILIVOLTS (Método seguro do PO)
    int mvTp = analogReadMilliVolts(pinoTp);
    int mvTa = analogReadMilliVolts(pinoTa);
    
    float y_k = mvTp / 10.0f;     // Converte milivolts para °C (10 mV por °C do LM35)
    float tempTa = mvTa / 10.0f;  // Temperatura ambiente (opcional para monitorar)

    // 3. CÁLCULO DO ERRO
    e_k = r_k - y_k;

    // 4. CÁLCULO DO INCREMENTO DA AÇÃO DE CONTROLE (Delta U)
    
    delta_u_k = delta_u_k1 + (52.846f * e_k) - (49.7154f * e_k1);

    // 5. COMPOSIÇÃO DO PWM TOTAL (Ponto de Operação + Incremento)
    float pwm_total = u_op + delta_u_k;

    // 6. SATURAÇÃO COM ANTI-WINDUP POR CLAMPING
    if (pwm_total > u_max) {
      pwm_total = u_max;
      delta_u_k = u_max - u_op; // Corrige o estado interno para evitar windup
    } else if (pwm_total < u_min) {
      pwm_total = u_min;
      delta_u_k = u_min - u_op; // Corrige o estado interno para evitar windup
// AMORTECIMENTO DE DESCIDA: Se estamos batendo no zero por falta de refrigeração,
      // amortecemos o erro anterior para evitar o tranco/chattering na recuperação.
      e_k1 = 0.0; 
    }

    // Atualização dos estados anteriores do erro e do incremento
    delta_u_k1 = delta_u_k; 
    if (pwm_total > u_min) { // Só atualiza o e_k1 normalmente se não estivermos soterrados no zero
        e_k1 = e_k;
    }
    // 7. ACIONAMENTO DO ATUADOR FÍSICO (Usando ledcWrite com 12 bits)
    ledcWrite(pinoAtuador, (int)pwm_total);

    // 8. MONITORAMENTO SERIAL (Ideal para acompanhar no Serial Plotter)
    Serial.print("Referencia:");     Serial.print(r_k);
    Serial.print(",Temperatura:");   Serial.print(y_k);
    Serial.print(",PWM_Total:");     Serial.println(pwm_total);
  }
}