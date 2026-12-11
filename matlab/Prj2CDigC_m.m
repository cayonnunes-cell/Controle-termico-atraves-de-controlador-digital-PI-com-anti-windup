% Prj2CDigC_m
%
% ITEM 1 do roteiro: Controle PI no Espaço de Estados + Observador de
% Perturbações Senoidais, totalmente CONTÍNUO (Figura 1 do roteiro).
% Como no roteiro: sem atraso de transporte e sem anti-windup/saturação.
% Por ser linear, simula direto com lsim (não precisa de .slx).
%
% Estados da malha fechada: [x1 x2 | xi | x1e x2e xs1 xs2]
% Entradas: [r  W  Ta]      Saídas: [y  u]

clear; clc;

%% Parâmetros (Prj1CDig, Grupo 3)
Kp=0.091039; Tp1=314.51; Tp2=41.541; Tz=205.17; Td=4.923;
w0=0.06544984694979;    % rad/s (período 96 s)
Ta=28; PO=55;

Am=(Tz-Tp1)/(Tp2-Tp1);  Bm=1-Am;

%% Modelo modal contínuo (sem atraso)
%  x1' = -x1/Tp1 + Kp*u ,  x2' = -x2/Tp2 + Kp*u ,  y = Am/Tp1*x1 + Bm/Tp2*x2
A=[-1/Tp1 0; 0 -1/Tp2];  B=[Kp; Kp];  C=[Am/Tp1 Bm/Tp2];
disp('Conferência: a FT abaixo deve ser Kp(Tz s+1)/((Tp1 s+1)(Tp2 s+1))')
zpk(ss(A,B,C,0))

%% Controlador aumentado pelo canal I (3 estados -> K(1:3) do roteiro)
%  xi' = r - y ;  u = Nb*r + Ki*xi - K*x
Aa=[A zeros(2,1); -C 0];  Ba=[B; 0];

% pc(1) = -1/Tz  : sobre o zero do processo (cancelado por ele)
% pc(2) = -1/Tp2 : cancelado pelo zero de (Nb s + Ki)/s  (eq. 1 do roteiro)
% pc(3) = pr     : único polo que sobra -> FT global de 1a ORDEM no contínuo
%                  Tr(10-90%) = 2.2*tau  ->  pr = -2.2/Tr
Tr_esp = 25;
pr = -2.2/Tr_esp;
pc = [-1/Tz, -1/Tp2, pr];

Ka  = place(Aa,Ba,pc);
Kc  = Ka(1:2);
Kic = -Ka(3);
Nbc = -Kic/pc(2);        % zero em s = -Kic/Nbc = pc(2)

%% Observador aumentado contínuo (4 estados -> L(1:4) do roteiro)
%  gerador de senoide: xs1' = xs2 , xs2' = -w0^2*xs1 ; perturbação na entrada
As  = [0 1; -w0^2 0];
Aoa = [A  B*[1 0]; zeros(2) As];
Boa = [B; 0; 0];
Coa = [C 0 0];
oc  = [-2 -2.5 -3 -3.5]/Tp2;      % ~2-4x mais rápido que o controlador
Lc  = place(Aoa',Coa',oc)';

fprintf('Kc = [%g %g]  Kic = %g  Nbc = %g\n', Kc, Kic, Nbc);
fprintf('Lc = [%g %g %g %g]\n', Lc);

%% Sinais de teste (iguais aos da simulação digital)
dt = 0.5;  t = (0:dt:3600)';
r  = PO + 5*(2*mod(floor(t/400),2) - 1);      % 50 / 60 ºC a cada 400 s
W  = zeros(size(t));  W(t>=1000) = -20;        % ventilador constante
k  = (t>=1800) & (t<3000);
% Onda triangular de frequência w0 e amplitude 20 (mesma fase inicial do sin)
W(k) = -20 + 20 * (2/pi) * asin(sin(w0 * (t(k) - 1800)));
TaV = Ta*ones(size(t));
% Ta e W entram no processo pela mesma dinâmica de G(s), com ganho DC 1 (ºC)

%% Malha fechada e simulação: com e sem compensação de We
titulos = {'Contínuo - com ObsW', 'Contínuo - sem ObsW'};
for sw = [1 0]
    Ku  = [0 0  Kic  -Kc  -sw 0];               % u = Nb r + Ki xi - K xe - sw*We
    Acl = [ [A zeros(2,5)] + B*Ku ;
            [-C zeros(1,5)] ;
            [Lc*C zeros(4,1) Aoa-Lc*Coa] + Boa*Ku ];
    Bcl = [ B*Nbc    B/Kp        B/Kp ;
            1        0           0    ;
            Boa*Nbc  zeros(4,1)  zeros(4,1) ];
    Ccl = [ C zeros(1,5) ; Ku ];
    Dcl = [ 0 0 0 ; Nbc 0 0 ];

    fprintf('\n%s: max Re(polos MF) = %.4f (deve ser < 0)\n', titulos{2-sw}, max(real(eig(Acl))));

    yy = lsim(ss(Acl,Bcl,Ccl,Dcl), [r W TaV], t);
    y = yy(:,1);  u = yy(:,2);

    % métricas no degrau de t = 2800 s (50 -> 60 ºC)
    i0 = find(t>=2800,1);  i1 = find(t>=2995,1);
    n  = (y(i0:i1)-50)/10;
    Mp_c = 100*(max(n)-1);
    Tr_c = t(i0-1+find(n>=0.9,1)) - t(i0-1+find(n>=0.1,1));
    fprintf('   Mp = %.1f %%   Tr = %.1f s   desvio máx. 2600-2795 s = %.3f ºC\n', ...
            Mp_c, Tr_c, max(abs(y(t>=2600 & t<2795)-50)));

    figure('Name',titulos{2-sw});
    subplot(2,1,1); plot(t,u); grid on; ylabel('U / PWM'); title(titulos{2-sw});
    subplot(2,1,2); plot(t,r,'k',t,y,'r',t,TaV,t,W); grid on;
    ylabel('ºC'); xlabel('t / s'); legend('R','Y','Ta','W','Location','best');
end
