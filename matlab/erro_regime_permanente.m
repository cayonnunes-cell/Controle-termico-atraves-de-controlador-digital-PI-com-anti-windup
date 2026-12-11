%% Leitura do CSV e análise do erro em regime permanente (Prj2CDig)
arquivo_csv = 'dados_Prj2CDig_Grupo3_20261203_075911.csv'; % Altere para o nome exato do seu .csv
T = readtable(arquivo_csv);

t  = T.t;
Ta = T.Ta;
Y  = T.Y;
R  = T.R;
W  = T.W_pwm;
Us = T.Us;
e_sin = T.e_sin;

erro = R - Y;

% Define janelas de regime permanente (ultimos 80 s antes de cada transicao de R a cada 400 s)
% Ajuste os limites conforme o tempo exato em que o sistema acomodou no seu ensaio
janelas = {
    'Patamar 1 (50 °C, s/ pert.)',      [320,  398];
    'Patamar 2 (60 °C, s/ pert.)',      [720,  798];
    'Patamar 3 (50 °C, pert. const.)',  [1120, 1198];
    'Patamar 4 (60 °C, pert. const.)',  [1520, 1598];
    'Patamar 5 (50 °C, sen. + obs.)',   [1920, 1998];
    'Patamar 6 (60 °C, sen. + obs.)',   [2320, 2398];
    'Patamar 7 (50 °C, sen. + obs.)',   [2720, 2798];
    'Patamar 8 (60 °C, sen. + obs.)',   [3120, 3198];
    'Patamar 9 (50 °C, const. final)',  [3520, 3598];
    };

fprintf('\n%-34s | %9s | %9s | %11s\n', 'Trecho', 'ErroMed', 'Max|Erro|', 'AmpPico2Pico');
fprintf('%s\n', repmat('-', 1, 74));

for i = 1:size(janelas, 1)
    nome = janelas{i, 1};
    t_ini = janelas{i, 2}(1);
    t_fim = janelas{i, 2}(2);

    idx = (t >= t_ini) & (t <= t_fim);
    if any(idx)
        e_trecho = erro(idx);
        e_med = mean(e_trecho);
        e_max = max(abs(e_trecho));
        e_p2p = max(e_trecho) - min(e_trecho);
        fprintf('%-34s | %+8.3f°C | %8.3f°C | %10.3f°C\n', nome, e_med, e_max, e_p2p);
    else
        fprintf('%-34s | %9s | %9s | %11s\n', nome, 'N/D', 'N/D', 'N/D');
    end
end

%% Gráfico auxiliar para conferir visualmente os trechos escolhidos
figure('Name', 'Erro em Regime Permanente - R - Y', 'Color', 'w');
subplot(2,1,1);
plot(t, R, 'k--', 'LineWidth', 1.3); hold on;
plot(t, Y, 'r-',  'LineWidth', 1.4);
ylabel('Temperatura [°C]');
legend('Referência R', 'Saída Y', 'Location', 'best');
grid on; title('Referência e Saída do Processo');

subplot(2,1,2);
plot(t, erro, 'b-', 'LineWidth', 1.1); hold on;
yline(0, 'k:');
for i = 1:size(janelas, 1)
    lim = janelas{i, 2};
    xregion(lim(1), lim(2), 'FaceColor', [0.2 0.8 0.4], 'FaceAlpha', 0.15);
end
ylabel('Erro R - Y [°C]');
xlabel('Tempo [s]');
grid on; title('Erro e Janelas Avaliadas em Regime Permanente');