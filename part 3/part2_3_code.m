clc
clear

%% part 2

U_in=48;
C=0.83e-3;
L=3.8e-3;
U_out=20;
I_out_max=8;
R=U_out/I_out_max;
miu=1;
duty_cycle=0.416;
f_sw=1500;

C_part=830e-6;
L_part=3.8e-3;

%% for part 3

A=[0 , -1/L ; 1/C , -1/(R*C)];
B=[U_in/L ; 0];
C_matrix=[0 1];
D=[0];

ss_model=ss(A,B,C_matrix,D);

[num,den]=ss2tf(A,B,C_matrix,D);
Hp=tf(num,den);

tr=0.01; % the settling time from part 2 = 0.01482, overshoot=22.4%
% for PWM period/10 the lowest settling time is 0.007, overshoot~0
% for PWM period the lowest settling time is 0.01, overshoot~0
xi=1;
sigma=0;
w=4/xi/tr;

s=tf('s');
Ho=w^2/(s^2+2*xi*w*s+w^2);

Hc=1/Hp*Ho/(1-Ho);

%% for part 5

Ts=1/f_sw;
Hc_dis=c2d(Hc,Ts,'zoh')