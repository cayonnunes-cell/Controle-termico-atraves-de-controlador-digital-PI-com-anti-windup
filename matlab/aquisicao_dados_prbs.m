% Captura serial do ensaio PRBS (31500 amostras, Ts = 1 s) -> ma31500.mat
clear; clc;

porta = "COM4";          % Ajuste para a porta da ESP32
baudrate = 115200;
num_amostras = 31500;
intervalo_backup = 1000;

try
    objs_antigos = serialportfind;
    if ~isempty(objs_antigos)
        delete(objs_antigos);
    end
catch
end

s = serialport(porta, baudrate);
s.Timeout = 5;
configureTerminator(s, "LF");
flush(s);

dados_coletados = zeros(num_amostras, 3); % [PWM, Tp, Ta]

figure('Name', 'Coleta PRBS - Processo Termico');
subplot(2,1,1);
h_tp = plot(NaN, NaN, 'r', 'LineWidth', 1.1);
title('Temperatura do Processo Tp (°C)');
ylabel('Tp (°C)'); grid on;

subplot(2,1,2);
h_ta = plot(NaN, NaN, 'b', 'LineWidth', 1.1);
title('Temperatura Ambiente Ta (°C)');
xlabel('Amostra k (Ts = 1 s)'); ylabel('Ta (°C)'); grid on;

disp('Aguardando dados da ESP32...');

i = 1;
while i <= num_amostras
    try
        linha = strtrim(readline(s));

        if contains(linha, "FIM_DO_ENSAIO")
            disp('ESP32 sinalizou FIM_DO_ENSAIO.');
            break;
        end

        partes = split(linha, ",");
        if numel(partes) >= 3
            u_val  = str2double(partes(1));
            tp_val = str2double(partes(2));
            ta_val = str2double(partes(3));

            if ~isnan(u_val) && ~isnan(tp_val) && ~isnan(ta_val)
                dados_coletados(i, :) = [u_val, tp_val, ta_val];

                if mod(i, 5) == 0 || i == 1
                    set(h_tp, 'XData', 1:i, 'YData', dados_coletados(1:i, 2));
                    set(h_ta, 'XData', 1:i, 'YData', dados_coletados(1:i, 3));
                    drawnow limitrate;
                end

                if mod(i, intervalo_backup) == 0
                    dados_parciais = dados_coletados(1:i, :);
                    save('ma31500_backup.mat', 'dados_parciais', 'i');
                    fprintf('[Backup] Amostra %d/%d salva.\n', i, num_amostras);
                end

                i = i + 1;
            end
        end
    catch ME
        warning('Aviso na leitura serial: %s', ME.message);
    end
end

qtd_validas = i - 1;
dados_finais = dados_coletados(1:qtd_validas, :);

um  = dados_finais(:, 1);
ym  = dados_finais(:, 2);
tam = dados_finais(:, 3);

ma = struct();
ma.signals(1).values = ym;
ma.signals(2).values = um;

save('ma31500.mat', 'ma', 'um', 'ym', 'tam');
fprintf('Concluido! %d amostras salvas em ma31500.mat.\n', qtd_validas);