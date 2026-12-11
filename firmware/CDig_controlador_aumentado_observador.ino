#include <Arduino.h>
#include <math.h>

// ============================================================================
// PINAGEM E HARDWARE (ESP32)
// ============================================================================
const int PIN_TEMP_PROC = 34; // D34 - Saída LM35DZ Processo (Y)
const int PIN_TEMP_AMB  = 35; // D35 - Saída LM35DZ Ambiente (Ta)
const int PIN_PWM_HEAT  = 32; // D32 - PWM Resistores de Aquecimento
const int PIN_PWM_FAN   = 22; // D22 - PWM Ventoinha (Perturbação W)

const int PWM_FREQ      = 5000; // 5 kHz
const int PWM_RES       = 12;   // 12 bits (0 a 4095)
const int PWM_HEAT_MAX  = 1023; // Saturação em 25% (Proteção térmica: 0.24 W < 0.25 W)

// Ajuste físico da ventoinha 4x4 cm (12V) em 12 bits (0..4095)
// Mantém sinal sempre positivo e acima da tensão mínima de rotação/arranque (~5V)
const int PWM_FAN_OFF   = 0;
const int PWM_FAN_BASE  = 2400; // Degrau constante em t=1000s (~58.6% duty -> ~7.0V)
const int PWM_FAN_AMP   = 600;  // Amplitude senoidal em t=1800s (varia de 1700 a 3100)

// ============================================================================
// PARÂMETROS DO PROCESSO E CONTROLE (GRUPO 3)
// ============================================================================
const float PO   = 55.0f;              // Ponto de Operação (°C)
const float W0   = 0.06544984694979f;  // Frequência da perturbação (rad/s, T = 96 s)
const float Kp   = 0.091039f;
const float Tp1  = 314.51f;
const float Tp2  = 41.541f;
const float Tz   = 205.17f;
const float Td   = 4.923f;
const float Ts   = Td / 2.0f;          // 2.4615 s (atraso = 2 amostras)

const float Am   = (Tz - Tp1) / (Tp2 - Tp1); //  0.40055831
const float Bm   = 1.0f - Am;                //  0.59944169

// Ganhos do Controlador (Alocação de Polos + Canal Integral + Pré-filtro Nb)
const float K1   = -0.66732841f;
const float K2   = -8.09800538f;
const float K3   = 222.03014676f;
const float K4   =  0.43843123f;
const float Ki   =  0.43843123f;
const float Nb   =  7.62047513f;

// Ganhos do Observador Aumentado (Polos amortecidos para bancada: mult = 1.8)
// Evita amplificação de ruído do LM35DZ e oscilação saturada ao ligar em t=1800s
const float L1   = 1199.55372177f;
const float L2   =  -70.07953142f;
const float L3   =    1.01993673f;
const float L4   =    0.50108702f;
const float Lo1  =    53.303f;
const float Lo2  =    -42.345f;

// Constantes pré-calculadas da discretização
const float A11_aux       = 1.0f - (Ts / Tp1);
const float A22       = 1.0f - (Ts / Tp2);
const float A31       = (Am * Ts) / Tp1;
const float A32       = (Bm * Ts) / Tp2;
const float TWO_COS_W = 2.0f * cosf(W0 * Ts);

// ============================================================================
// VARIÁVEIS DE ESTADO DO CONTROLADOR E OBSERVADOR
// ============================================================================
float x4  = 0.0f; // Estado do integrador (Canal I)
float x1e = 0.0f; // Estado observado 1 (polo Tp1)
float x2e = 0.0f; // Estado observado 2 (polo Tp2)
float x3e = 0.0f; // Estado observado 3 (atraso 1)
float x4e = 0.0f; // Estado observado 4 (atraso 2 -> saída estimada Ye)
float xs1 = 0.0f; // Estado observador senoidal 1 (We)
float xs2 = 0.0f; // Estado observador senoidal 2

unsigned long startTimeMs    = 0;
unsigned long lastSampleMs   = 0;
const unsigned long TS_MS    = (unsigned long)(Ts * 1000.0f + 0.5f); // 2462 ms
bool experimentoFinalizado   = false;

// ============================================================================
// LEITURA CALIBRADA DO LM35DZ (ADC 12 bits @ 0 dB -> Vref ~ 1100 mV)
// ============================================================================
float lerTemperaturaLM35(int pino) {
  const int N_AMOSTRAS = 64;
  uint32_t soma_mv = 0;
  for (int i = 0; i < N_AMOSTRAS; i++) {
    soma_mv += analogReadMilliVolts(pino);
    delayMicroseconds(250);
  }
  float tensao_mv = (float)soma_mv / (float)N_AMOSTRAS;
  return tensao_mv / 10.0f; // LM35DZ: 10 mV / °C
}

// ============================================================================
// GERAÇÃO DA REFERÊNCIA R(t) E PERTURBAÇÃO W(t) DO ENSAIO DE 3600 s
// ============================================================================
float calcularReferencia(float t) {
  // Inicia em 50°C e alterna entre 50°C e 60°C a cada 400 s:
  // t=0..400: 50°C | t=400..800: 60°C (Degrau 1: sem pert.)
  // t=800..1200: 50°C | t=1200..1600: 60°C (Degrau 2: pert. constante)
  // t=1600..2000: 50°C | t=2000..2400: 60°C | t=2400..2800: 50°C
  // t=2800..3200: 60°C (Degrau 3: pert. senoidal + observador) | t=3200..3600: 50°C
  int bloco = (int)(t / 400.0f);
  if (bloco % 2 == 0) {
    return PO - 5.0f; // 50 °C
  } else {
    return PO + 5.0f; // 60 °C
  }
}

int calcularPwmVentoinha(float t) {
  if (t < 1000.0f) {
    // Fase 1: Sem perturbação
    return PWM_FAN_OFF;
  } else if (t < 1800.0f) {
    // Fase 2: Perturbação constante (rejeição pelo canal integral)
    return PWM_FAN_BASE;
  } else if (t < 3000.0f) {
// Fase 3: Perturbação TRIANGULAR de mesma frequência W0 e amplitude PWM_FAN_AMP
    // (Rejeitada pelo observador senoidal sintonizado na fundamental W0)
    const float TWO_PI_aux = 6.28318530718f;
    float periodo = TWO_PI_aux / W0; // ~96.0 s
    float tau = fmodf(t - 1800.0f, periodo);
    if (tau < 0.0f) tau += periodo;
    float fase = tau / periodo; // Normalizada em [0, 1)

    // Onda triangular simétrica entre -1.0 e +1.0 (inicia em 0 subindo, igual ao sin)
    float tri;
    if (fase < 0.25f) {
      tri = 4.0f * fase;
    } else if (fase < 0.75f) {
      tri = 2.0f - 4.0f * fase;
    } else {
      tri = -4.0f + 4.0f * fase;
    }

    float w_tri = PWM_FAN_BASE + PWM_FAN_AMP * tri;
    return constrain((int)roundf(w_tri), 0, 4095);
  } else {
    // Fase 4 (3000s a 3600s): Retorna à perturbação constante
    return PWM_FAN_BASE;
  }
}

// ============================================================================
// SETUP
// ============================================================================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Configuração ADC: 12 bits, atenuação 0 dB (~1.1 V fundo de escala)
  analogReadResolution(12);
  analogSetAttenuation(ADC_0db);
  analogSetPinAttenuation(PIN_TEMP_PROC, ADC_0db);
  analogSetPinAttenuation(PIN_TEMP_AMB,  ADC_0db);

  // Configuração PWM: 5 kHz, 12 bits (compatível com ESP32 Arduino Core 2.x e 3.x)
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  ledcAttach(PIN_PWM_HEAT, PWM_FREQ, PWM_RES);
  ledcAttach(PIN_PWM_FAN,  PWM_FREQ, PWM_RES);
#else
  ledcSetup(0, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_PWM_HEAT, 0);
  ledcSetup(1, PWM_FREQ, PWM_RES);
  ledcAttachPin(PIN_PWM_FAN, 1);
#endif

  // Leitura inicial para inicializar estados do observador
  float Y0 = lerTemperaturaLM35(PIN_TEMP_PROC);
  x1e = 0.0f;
  x2e = 0.0f;
  x3e = Y0;
  x4e = Y0;
  xs1 = 0.0f;
  xs2 = 0.0f;

  // Inicializa integrador em zero para partida limpa com anti-windup ativo
  x4 = 0.0f;

  // Cabeçalho CSV para o script Python
  Serial.println("t,Ta,Y,R,W_pwm,Us,e_sin");

  startTimeMs  = millis();
  lastSampleMs = startTimeMs - TS_MS; // Executa a primeira amostra imediatamente
}

// ============================================================================
// LOOP DE CONTROLE DISCRETO (PERÍODO Ts = 2.4615 s)
// ============================================================================
void loop() {
  unsigned long nowMs = millis();

  if (experimentoFinalizado) {
    return;
  }

  if (nowMs - lastSampleMs >= TS_MS) {
    lastSampleMs += TS_MS;
    float t = (nowMs - startTimeMs) / 1000.0f;

    // Encerra com segurança após 1 hora (3600 s)
    if (t > 3600.0f) {
      experimentoFinalizado = true;
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
      ledcWrite(PIN_PWM_HEAT, 0);
      ledcWrite(PIN_PWM_FAN,  0);
#else
      ledcWrite(0, 0);
      ledcWrite(1, 0);
#endif
      Serial.println("# FIM_EXPERIMENTO");
      return;
    }

    // 1. Aquisição dos sensores
    float Y  = lerTemperaturaLM35(PIN_TEMP_PROC);
    float Ta = lerTemperaturaLM35(PIN_TEMP_AMB);

    // 2. Sinais de Referência e Perturbação
    float R     = calcularReferencia(t);
    int pwm_fan = calcularPwmVentoinha(t);

    // 3. Chave do Observador Senoidal (ObsW): ativa a partir de t = 1800 s
    bool obsW_ativo = (t >= 1800.0f);
    if (!obsW_ativo) {
      xs1 = 0.0f;
      xs2 = 0.0f;
    }
    float We = obsW_ativo ? xs1 : 0.0f;

    // 4. Cálculo da Lei de Controle: U = Nb*R + Ki*x4 - K*xe - We
    float Kxe = (K1 * x1e) + (K2 * x2e) + (K3 * x3e) + (K4 * x4e);
    float U   = (Nb * R) + (Ki * x4) - Kxe - We;

    // 5. Saturação física do atuador (0 a 1023 -> máx 25% duty cycle)
    float Us = constrain(U, 0.0f, (float)PWM_HEAT_MAX);
    int pwm_heat = (int)roundf(Us);

    // 6. Aplicação imediata nos pinos PWM (ZOH)
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
    ledcWrite(PIN_PWM_HEAT, pwm_heat);
    ledcWrite(PIN_PWM_FAN,  pwm_fan);
#else
    ledcWrite(0, pwm_heat);
    ledcWrite(1, pwm_fan);
#endif

    // 7. Envio dos dados via Serial para supervisão em Python
    Serial.print(t, 3);       Serial.print(",");
    Serial.print(Ta, 2);      Serial.print(",");
    Serial.print(Y, 2);       Serial.print(",");
    Serial.print(R, 2);       Serial.print(",");
    Serial.print(pwm_fan);    Serial.print(",");
    Serial.print(Us, 2);      Serial.print(",");
    Serial.println(We, 3);

    // 8. Atualização dos estados para k+1

    // 8a. Canal Integral com Anti-Windup (Clamping direcional: libera imediatamente se o erro opor-se à saturação)
    float Er = R - Y;
    bool saturado_sup = (U > (float)PWM_HEAT_MAX) && (Er > 0.0f);
    bool saturado_inf = (U < 0.0f) && (Er < 0.0f);
    if (!saturado_sup && !saturado_inf) {
      x4 = x4 + Er;
    }

    // 8b. Erro de estimação do observador: Ee = Y - Ye (onde Ye = x4e)
    float Ee = Y - x4e;

    // 8c. Atualização do Observador Aumentado (entrada do modelo = Us + We)
    float u_obs = Us + We;
    float x1e_next = A11_aux * x1e + Kp * u_obs + L1 * Ee;
    float x2e_next = A22 * x2e + Kp * u_obs + L2 * Ee;
    float x3e_next = A31 * x1e + A32 * x2e + L3 * Ee;
    float x4e_next = x3e + L4 * Ee;

    x1e = x1e_next;
    x2e = x2e_next;
    x3e = x3e_next;
    x4e = x4e_next;

    // 8d. Atualização do Observador Senoidal (se ativo)
    if (obsW_ativo) {
      float xs1_next = TWO_COS_W * xs1 + xs2 + Lo1 * Ee;
      float xs2_next = -xs1 + Lo2 * Ee;
      xs1 = xs1_next;
      xs2 = xs2_next;
    }
  }
}