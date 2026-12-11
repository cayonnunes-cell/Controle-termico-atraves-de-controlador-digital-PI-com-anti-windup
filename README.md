# Controle-termico-atraves-de-controlador-digital-PI-com-anti-windup
Simulacao, desenvolvimento e prototipagem de circuito de aquecimento controlado de sensor de temperatura, atraves de controlador digital PI com anti-windup implementado em ESP32 e observador para rejeicao de perturbacoes por ventoinha de ar.
Sistema de controle em malha fechada desenvolvido para a disciplina de **Controle Digital** (Engenharia de Controle e Automação – UnB). O projeto realiza a identificação experimental de uma planta térmica e o controle de temperatura via microcontrolador ESP32, com rejeição de perturbações externas geradas por fluxo de ar forçado.

## Arquitetura do Sistema
* **Microcontrolador:** ESP32
* **Atuação e Planta:** Resistores de potência (aquecimento por efeito Joule via PWM) e ventoinha para geração de perturbações térmicas
* **Sensoriamento:** Sensor de temperatura analógico (LM35DZ)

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
* [`/docs`](./docs) — Relatório técnico em PDF (LaTeX) e diagramas
* [`/imagens`](./imagens) — Fotos da bancada e gráficos de resposta temporal
* [`/elétrica`](./elétrica) — Fotos do circuito e esquemáticos eletricos

## Documentação e Links Relacionados
* [Relatório Técnico Completo (PDF)](./docs/relatorio_controle_digital.pdf)
