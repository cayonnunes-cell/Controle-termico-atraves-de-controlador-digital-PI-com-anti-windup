% Prj2CDig_m_v6
%
% Controle PI Anti-WindUp de Processo Térmico
%
% @AB ENE/UnB Controle Digital


Ta=28;       % Temp. Ambiente - Entrada a ser medida em tempo-real
Tid=1;       % Taxa de amostragem da identificação em s
PO = 55;     % Ponto de Operação em ºC (Grupo 3)

% Frequência cooler Perturbação senoidal (Grupo 3: w0 = 0.065 rad/s -> Período = 96 seg)
w0=0.06544984694979; % rad/s. Período = 96 seg
AmpW0=0.02;

% PWM 12 bits (0 a 4095) limitado a 25% de duty cycle (1024/4096)
% Proteção térmica: 3x 150 Ohm (1/4 W) em paralelo sob 12 V -> P_res <= 0.24 W
Sat=1023;  % Saturação em 25% do PWM de 12 bits
           % (no P.O.: U = (PO-Ta)/Kp ~ 297 sem perturbação; ~520 com o ventilador ligado)

% Condições iniciais (ou deixar 0).
xs1i=0; xii=0; xs2i=0; x1i=0; x2i=0; x1ei=0; x2ei=0;

% <<<<<  Valores obtidos por identificação PRBS (fit 91%) >>>>>>>>>
Kp=0.091039;
Tp1=314.51;
Tp2=41.541;
Tz=205.17;
Td=4.923;

%%%%%%%%%%%%%%%%%%%%%%%
% Modelo do processo:
%                    1+Tz*s
%   G(s) = Kp * ------------------ * exp(-Td*s)
%               (1+Tp1*s)(1+Tp2*s)
%
% Função de Transferência Modal (Diagonal)
% T(s)/U(s)  = Kp*A/(Tp1.s +1) + Kp*B/(Tp2.s+1)

Am = (Tz-Tp1)/(Tp2-Tp1);
Bm = 1 - Am;

%%%%%%%%%%%%%%%%%%%%%%%%%
% Período de amostragem
Ts=Td/2;       % split delay time -> atraso = 2 amostras

% Forma Modal (diagonal) + atraso (Euler, igual aos blocos do Simulink: Ts/Tp1, Am*Ts/Tp1, ...)
ssE=ss([1-Ts/Tp1 0 0 0; 0 1-Ts/Tp2 0 0; Am*Ts/Tp1 Bm*Ts/Tp2 0 0;0 0 1 0],[Kp;Kp;0;0],[0 0 0 1],0,Ts);

%%%%%%%%%%%%%%%%%%%%%%%%%
% Projeto K - Controlador aumentado pelo canal I
Aa=[ssE.A(1,:) 0
    ssE.A(2,:) 0
    ssE.A(3,:) 0
    ssE.A(4,:) 0
   -ssE.C      1];  % xi
Ba=[ssE.B; 0];
Ca=[ssE.C  0];

% p(1) = -1/Tz  -> polo sobre o zero do processo (cancelado pelo zero da planta)
% p(2) = -1/Tp2 -> polo cancelado pelo zero introduzido por Nb
% p(3:4)        -> dinâmica dominante de 2a ordem (o que sobra na FT de malha fechada)
% p(5)  = 0     -> estado de atraso (deadbeat)
%
% Grupo 3: Mp = 15 %, Tr = 25 s, ts < 100 s
% Referência contínua: zeta = -log(Mp)/sqrt(pi^2+log(Mp)^2) = 0.517 ; Tr ~ 1.8/wn
% Ajuste fino feito em simulação (atraso + saturação deslocam um pouco os valores):
Mp   = 0.15;
zeta = 0.55;    % <<< v6 (era 0.6)  -> Mp ~ 12.7 %
wn   = 0.07;    % <<< v6 (era 0.042) -> Tr ~ 24.6 s, ts ~ 89 s
p_dom = [-zeta*wn + 1i*wn*sqrt(1-zeta^2), -zeta*wn - 1i*wn*sqrt(1-zeta^2)];

p = [-1/Tz, -1/Tp2, p_dom];
p = exp(Ts*p);
p(5) = 0;

Ka=acker(Aa,Ba,p);
Ki=-Ka(5); K=Ka(1:4);

% Fator de ajuste de ganho: zero de (Nb(z-1)+Ki)/(z-1) em z = 1 - Ki/Nb.
% Ele deve cancelar p(2) = exp(-Ts/Tp2).
% (p(1) = exp(-Ts/Tz) já é cancelado pelo zero do processo; cancelá-lo de novo
%  deixa um zero lento em 0.988 na FT de malha fechada -> sobrepasso de ~190 %.)
Nb=-Ki/(p(2)-1);   % <<< v6 (era p(1))

%%%%%%%%%%%%%%%%%%%%%%%
% Observador aumentado - Senoide

% Gerador de senóide contínuo - sistema autônomo (sem entrada)
As=[0 1;
    -w0^2 0];
C=[1 0];
At=[0 1;            % Perturbação Triangular - 3a harmônica
    -9*w0^2 0];

% Gerador de senóide w0 discreto
Phi=[2*cos(w0*Ts)   -1;
     1               0];
Pht=[2*cos(3*w0*Ts) -1;
     1               0];

% Phi aumentado discreto |zI - Phi + Gamma*K| |zI - Pha + LCa|
Pha=[ssE.A       ssE.B*C;
     zeros(2,4)  Phi];
Ba=[ssE.B;0;0]; Ca=[ssE.C 0 0];

% Polos do observador aumentado (6 polos: 4 do processo + 2 do gerador senoidal)
% <<< v6: 3x mais rápidos que na v5. Com os polos antigos (-2/Tp2 ... -4.5/Tp2) o
% descasamento entre o modelo de Euler e o processo contínuo deixava a malha fechada
% instável (max|z| = 1.012) e o controle divergia (U ~ 1e227).
o = 3*[-2/Tp2, -2.5/Tp2, -3.0/Tp2, -3.5/Tp2, -4.0/Tp2, -4.5/Tp2];
o = exp(Ts*o);

L=place(Pha',Ca',o)';
Lo = L(5:6);

disp('Autovalores do Observador (devem ter |z| < 1):')
disp(abs(eig(Pha - L*Ca))')

%%%%%%%%%%%%%%%%%%%%%%%
% <<< v6: Verificação da malha fechada completa com o processo "real"
% (P2DZ contínuo discretizado por ZOH exato + 2 amostras de atraso),
% controlador K/Ki e observador L exatamente como estão no Simulink.
% O separation principle só vale se modelo = processo; aqui testamos o descasamento.
Gd = c2d(ss(tf(Kp*[Tz 1], conv([Tp1 1],[Tp2 1]))), Ts, 'zoh');
[Ap_,Bp_,Cp_,~] = ssdata(Gd); n_=size(Ap_,1);
Apd = [Ap_ zeros(n_,2); Cp_ 0 0; zeros(1,n_) 1 0];   % + 2 atrasos
Bpd = [Bp_; 0; 0];
Cpd = [zeros(1,n_) 0 1];
Ku  = [zeros(1,n_+2)  Ki  -K  -1  0];   % u = Nb*r + Ki*xi - K*xe(1:4) - We  (r = 0 aqui)
Mcl = [ [Apd zeros(n_+2,7)] + Bpd*Ku ;
        [-Cpd 1 zeros(1,6)] ;
        [L*Cpd zeros(6,1) Pha-L*Ca] + Ba*Ku ];
fprintf('max|z| malha fechada c/ processo real = %.4f  (deve ser < 1)\n', max(abs(eig(Mcl))));
fprintf('K = [%g %g %g %g]   Ki = %g   Nb = %g\n', K, Ki, Nb);

%%%%%%%%%%%%%%%%%%%%%%%
open Prj2CDig_Obs
sim Prj2CDig_Obs

open Prj2CDig_EEPI
sim Prj2CDig_EEPI

open Prj2CDig

texto =['com Anti-WindUp, com ObsW'; ...
        'com Anti-WindUp, sem ObsW'; ...
        'sem Anti-WindUp; com ObsW'; ...
        'sem Anti-WindUp; sem ObsW'];

scopeConfig1=get_param('Prj2CDig/Prj2_Ta_W', 'ScopeConfiguration');
scopeConfig1.YLimits = [-25 35];
scopeConfig1.YLabel= 'Ta/ºC W/float';

scopeConfig2=get_param('Prj2CDig/Prj2CDig', 'ScopeConfiguration');
scopeConfig2.ActiveDisplay=1;
scopeConfig2.YLimits=[-400 1200];
scopeConfig2.YLabel= 'U, Us, We / float';

scopeConfig2=get_param('Prj2CDig/Prj2CDig', 'ScopeConfiguration');
scopeConfig2.ActiveDisplay=2;
scopeConfig2.YLimits=[PO-10 PO+10];
scopeConfig2.YLabel= 'R, Y /ºC';

ini=0;              % ini=1 -> 4 sims;    ini=0; % Quick = Only AW + Obs
for i=ini:-1:0
    for j=ini:-1:0
        scopeConfig2.Title= texto(2*i+j+1,:);
        set_param('Prj2CDig/Anti-WindUp', 'sw',int2str(i));
        set_param('Prj2CDig/ObsW', 'sw',int2str(j));
        sim Prj2CDig

        disp(['>> dbcont >> 4 simulações:  ', texto(2*i+j+1,:)])
        if (i==0 && j==0) break % Não precisa esperar na última iteração
        else keyboard
        end
    end
end