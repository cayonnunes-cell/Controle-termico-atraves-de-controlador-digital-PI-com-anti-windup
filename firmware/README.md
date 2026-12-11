# Scripts de Ensaios na bancada C/C++ (Firmware ESP32)

Esta pasta contém os códigos utilizados para implementação dos controladores, observador, anti-windup, ponto de operacao e demais requerimentos no microcontrolador ESP32.
Todos os códigos de firmware utilizam atenuação 0 dB do ADC da ESP32 (resolução 12 bits distribuída em ~1.1 V, *analogSetAttenuation(ADC_0db);*) para acomodar a excursão de tensão do sensor de temperatura LM35DZ (0.0-1.0 V), ADC e PWM* configurados
para 12 bits. Todos os scripts foram desenvolvidos
utilizando a Arduino IDE e a placa ESP32 DevKit.
*exceção do código `CDig_controlador_aumentado_observador_16Bits.ino` uqe utiliza PWM de 16 Bits com o devido truncamento de variavel.
## Arquivos
* `obtencao_PO_u_medio.ino` — Firmware para tentativa e erro na definição no sinal de controle $u_{PO}$ para o ponto de operação especificado de 55 graus Celsius, o codigo aplica diretamente o sinal PWM nos resistores de aquecimento e o comportamento foi monitorado ate se obter o valor para manter
  sistema em 55 graus estavel.
* `novo_PRBS.ino` — Código utilizado para aplicação do sinal PRBS gerado pelo script MATLAB `prbs.m` e convertido em arquivo .h pelo script `conversor_prbs_h.m`, esse código aplica $u_{PO}$ com uma excursão de 150 bits no PWM, afim de se obter
 uma variação dentro do intervalo de \pm 5 graus em torno do P.O, com tempo de amostragem arbitrado em $T_s=1$ s e oversampling de 64 amostras durante período de amostragem.
* `teste_PI_Z_perturbacao_triangular_senoidal.ino` e `teste_PI_Z_referencia.ino` implementam o controlador PI com anti-windup SISO, o sistema segue referencia de 50 e 60 graus, efetivamente submetendo o sistema a resposta ao degrau ($10u(t)$), de onde as métricas de Sobrepasso (10%) e tempo de pico ($T_p=25$ s)
 são efetivamente medidas.
* `CDig_controlador_aumentado_observador.ino` e `CDig_controlador_aumentado_observador_16Bits.ino` implementam o controlador PI com anti-windup no espaço de estados com canal integral e o observador senoidal, o sistema segue a referencia de 50 a 60, perturbação constante e triangular durante
* todo o ensaio, como complemento, também foi feito uma simulação com sinais PWM de 16 bits para aquecimento dos resistores e chaveamento da ventoinha.
* Para visualização em tempo real foi utilizado o script python `import serial_Prj2Cdig_grupo3.py`, o código nessa pasta contem toda a estrutura básica, para alguns firmwares, algumas modificações foram feitas, mas não são pertinentes.
<table>
  <tr>
    <td align="center" valign="middle">
      <img src="./imagens/espressif_logo.png" alt="Espressif" height="50">
    </td>
    <td align="center" valign="middle">
      <img src="./imagens/arduino_ide_logo.png" alt="Arduino" height="45">
    </td>
  </tr>
</table>
