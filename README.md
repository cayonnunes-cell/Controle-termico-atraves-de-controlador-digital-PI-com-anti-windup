# Controle-termico-atraves-de-controlador-digital-PI-com-anti-windup
Simulacao, desenvolvimento e prototipagem de circuito de aquecimento controlado de sensor de temperatura, atraves de controlador digital PI com anti-windup implementado em ESP32 e observador para rejeicao de perturbacoes por ventoinha de ar.
Sistema de controle em malha fechada desenvolvido para a disciplina de **Controle Digital** (Engenharia de Controle e Automação – UnB). O projeto realiza a identificação experimental de uma planta térmica e o controle de temperatura via microcontrolador ESP32, com rejeição de perturbações externas geradas por fluxo de ar forçado. O projeto e dividido em duas partes, a primeira onde foi projetado controlador PI com anti-windup para atendimento a especificações, sem rejeição de perturbação (apenas constante do canal integral), ja a segunda parte
do projeto, implementou-se observador senoidal e reestruturou o controlador PI para espaco de estados com canal integral, com objetivo de rejeitar oerturbacao triangular.

## Arquitetura do Sistema
* **Microcontrolador:** ESP32
* **Atuação e Planta:** Resistores de potência (aquecimento por efeito Joule via PWM) e ventoinha para geração de perturbações térmicas
* **Sensoriamento:** Sensor de temperatura analógico (LM35DZ)
## Requisitos do Sistema (Para sistema sem observador senoidal e com observador senoidal)
* P.O. [ºC] = 55 (Ambos)
* MP [%] = 15 (Para sistema sem observador senoidal) e 10 (Para sistema com observador senoidal)
* $T_P$ (Tempo de pico) [s] = 25 (Especificação apenas do sistema sem observador senoidal)
* $T_r$ (Tempo de resposta) [s] = 25 (Especificação apenas do sistema com observador senoidal)
* $\omega_0$ (Frequencia da perturbacao) [rad/s] = 0.065 (Ambos)
* $T_{se}$ (Tempo de acomodação) [s] < 100 (Apenas sistema com observador senoidal)
* $T_s = \frac{T_d}{2}$ [s] (Ambos)

## Etapas e Progresso
- [x] Montagem da bancada e condicionamento de sinal do sensor
- [x] Identificação da planta térmica via sinal PRBS (modelo P2DZ)
- [x] Projeto e implementação do controlador PI discreto com *anti-windup*
- [x] Testes de seguimento de referência e perturbação em degrau
- [x] Projeto e embarque de observador de estados e controlador com canal integral (sistema aumentado) para rejeição de perturbações senoidais e triangulares
- [x] Testes de seguimento de referência e perturbação em degrau com observador senoidal

## Estrutura do Repositório
* [`/firmware`](./firmware) — Código-fonte embarcado (C/C++ para ESP32)
* [`/matlab`](./matlab) — Scripts de identificação de sistemas (PRBS), discretização e simulação
* [`/docs`](./docs) — Relatório técnico em PDF (LaTeX), Datasheets e Roteiros
* [`/imagens`](./imagens) — Fotos da bancada e gráficos de resposta temporal
* [`/elétrica`](./elétrica) — Fotos do circuito e esquemáticos eletricos

## Documentação e Links Relacionados
* [Relatório Técnico Completo (PDF)](./docs/relatorio_controle_digital.pdf)
* [Roteiros (1 e 2)](./docs/roteiros)
* [Datasheets utilizados](./docs/datasheets)
## Referências Bibliográficas

* **FRANKLIN, G. F.; POWELL, J. D.; WORKMAN, M. L.** *Digital Control of Dynamic Systems*. 3rd ed. Menlo Park: Addison-Wesley, 1998. *(Controle Digital, discretização, espaço de estados e projeto de observadores)*
* **NISE, N. S.** *Engenharia de Sistemas de Controle*. 7ª ed. Rio de Janeiro: LTC, 2017. *(Modelagem de sistemas dinâmicos, resposta transitória e análise de estabilidade)*
* **ALEXANDER, C. K.; SADIKU, M. N. O.** *Fundamentos de Circuitos Elétricos*. 5ª ed. Porto Alegre: AMGH, 2013. *(Análise de circuitos, potência e transitórios)*
* **SEDRA, A. S.; SMITH, K. C.** *Microeletrônica*. 5ª ed. São Paulo: Pearson Prentice Hall, 2007. *(Condicionamento de sinais, amplificadores operacionais e eletrônica analógica)*
