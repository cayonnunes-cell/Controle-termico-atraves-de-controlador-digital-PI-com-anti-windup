# Scripts MATLAB
Esta pasta contem os scripts presentes nesta pasta foram utilizados para projeto dos controladores, observadores e demais requisitos do processo, e validação simulacional do sistema, desde a obtenção do modelo aproximado P2DZ ate
simulação da resposta ao degrau dos controladores para satisfazer requisitos. O procedimento do projeto segue os seguintes passos:
* Geracao do vetor PRBS de 31500 amostras, para ensaio de em torno de ~9 horas para identificacao.
* Conversao do vetor gerado em formato .h para salvamento direto na memoria flash do microcontrolador, ja atribuindo a excursao de 150 no sinal obtido do P.O., ou seja ($u_{PO}+150), logo, atribuiu-se os 0 do PRBS, sinal PWM
  de 540, e 1 o sinal PWM de 690 que serao enviador para os resistores de aquecimento.
* Script MATLAB em tempo real de monitoramento da porta serial, ler dados de temperatura do sensor, temperatura ambiente e sinal aplicado, plotando grafico e geracao de arquivo `ma31500.mat`
* Script para identificação/fit por comando `procest` do MATLAB utilizando dados do arquivo `ma31500.mat`, modelo aproximado e parametros:
  
  $$\displaystyle
  \frac{Y(s)}{U(s)}=\frac{K_p(T_zs+1)e^{-T_ds}}{(T_{p1}s+1)(T_{p2}s+1)}
  $$
## Arquivos

