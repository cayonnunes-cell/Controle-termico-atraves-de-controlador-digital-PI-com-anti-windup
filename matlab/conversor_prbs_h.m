% Conversor de vetor PRBS binario (0/1) para cabecalho C/C++ (prbs_data.h)
clear; clc;

N_amostras = 31500;
b = 9;
m = 1; % Ajuste se o roteiro especificar retencao de bit m > 1 (ex: m = 15 ou 20)

u_op = 540;       % Ponto de operacao (~55 C)
excursao = 150;   % Degrau de excitacao (+150 -> 690)

% Chama o prbs.m do Prof. Aguirre (ajuste a ordem dos argumentos se sua versao diferir)
u_bin = prbs(N_amostras, b, m);
u_bin = u_bin(:);

% Normaliza caso o prbs.m retorne -1/+1 em vez de 0/1
if min(u_bin) < 0
    u_bin = (u_bin > 0);
end

if length(u_bin) < N_amostras
    error('O vetor gerado tem %d amostras (menor que %d).', length(u_bin), N_amostras);
end
u_bin = u_bin(1:N_amostras);

% Mapeamento estritamente binario: 540 ou 690
pwm_vec = uint16(u_op + excursao * double(u_bin));

disp('Valores unicos no vetor PWM:');
disp(unique(pwm_vec)');

fid = fopen('prbs_data.h', 'w');
fprintf(fid, '#ifndef PRBS_DATA_H\n#define PRBS_DATA_H\n\n#include <stdint.h>\n\n');
fprintf(fid, 'const unsigned long PRBS_LENGTH = %dUL;\n', N_amostras);
fprintf(fid, 'const uint16_t prbs_signal[%d] = {\n', N_amostras);

for idx = 1:N_amostras
    if mod(idx - 1, 15) == 0
        fprintf(fid, '  ');
    end
    if idx < N_amostras
        fprintf(fid, '%u,', pwm_vec(idx));
    else
        fprintf(fid, '%u', pwm_vec(idx));
    end
    if mod(idx, 15) == 0 || idx == N_amostras
        fprintf(fid, '\n');
    else
        fprintf(fid, ' ');
    end
end

fprintf(fid, '};\n\n#endif // PRBS_DATA_H\n');
fclose(fid);
fprintf('prbs_data.h gerado com sucesso (%d amostras).\n', N_amostras);