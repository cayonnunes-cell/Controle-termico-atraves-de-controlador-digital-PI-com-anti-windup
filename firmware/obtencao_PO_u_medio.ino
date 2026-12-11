// Definição de pinos atualizada
const int pinoPWM = 32;  // Pino D32 ligado ao transistor dos resistores
const int pinoTp = 34;   // Pino D34 (AD1 - Temperatura do Processo)
const int pinoTa = 35;   // pino D35 (AD2 - Temperatura Ambiente)

const int freq = 5000;
const int resolucaoBits = 12; // 0 a 4096 (12 bits)

int u_teste = 540; // Valor de teste atual

void setup() {
  Serial.begin(115200);
  
  // CONFIGURAÇÃO OBRIGATÓRIA DO ROTEIRO: 
  // Configura o ADC para atenuação de 0 dB (Leitura ideal para 0V até ~1.1V do LM35)
  analogSetAttenuation(ADC_0db);

  // Inicializa o PWM (ESP32 Core 3.x)
  ledcAttach(pinoPWM, freq, resolucaoBits);
}

void loop() {
  // Aplica o PWM com trava de segurança de 20% (819 max)
  int u_aplicado = u_teste;
  if (u_aplicado > 819) u_aplicado = 819; 
  ledcWrite(pinoPWM, u_aplicado);

  // Leitura dos ADCs em Milivolts calibrados de fábrica
  // (A função analogReadMilliVolts respeita perfeitamente o ADC_0db definido no setup)
  int mvTp = analogReadMilliVolts(pinoTp);
  int mvTa = analogReadMilliVolts(pinoTa);
  
  // Converte os milivolts diretamente para °C (o LM35 tem ganho de 10 mV por °C)
  float tempTp = mvTp / 10.0; 
  float tempTa = mvTa / 10.0;

  // Monitor Serial para validação em tempo real
  Serial.print("PWM: "); Serial.print(u_aplicado);
  Serial.print(" | Tp (°C): "); Serial.print(tempTp);
  Serial.print(" | Ta (°C): "); Serial.println(tempTa);

  delay(1000); // Atualiza a cada 1 segundo
}