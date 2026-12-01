%% ========================================================
%  IPFC KAPSAMLI VERİM VE THD ANALİZ KODU (Son 2 Periyot & 2500 Hz)
% =========================================================
clear; clc; close all;

% Model ismini tanımla
model = 'IPFC4';
fprintf('Simülasyon çalıştırılıyor, lütfen bekleyin...\n');

% 1. SİMÜLASYONU ÇALIŞTIR
try
    out = sim(model, 'StopTime', '0.3', 'MaxStep', '1e-6');
    fprintf('Simülasyon tamamlandı. Veriler işleniyor...\n');
catch
    error('HATA: Model çalıştırılamadı. İsmin doğru olduğundan emin ol.');
end

%% 2. VERİLERİ ÇEKME (Kırılmaz Yapı)
try
    if isa(out.get('sim_Vin'), 'timeseries')
        t_all     = out.get('sim_Vin').Time;
        Vin_all   = out.get('sim_Vin').Data;
        Iin_all   = out.get('sim_Iin').Data;
        Vout_all  = out.get('sim_Vout').Data;
        Iload_all = out.get('sim_Iload').Data;
    else
        t_all     = out.tout; 
        Vin_all   = out.get('sim_Vin');
        Iin_all   = out.get('sim_Iin');
        Vout_all  = out.get('sim_Vout');
        Iload_all = out.get('sim_Iload');
    end
catch
    error('HATA: Veriler okunamadı. To Workspace isimlerini (sim_Vin, vb.) kontrol et.');
end

%% 3. ZAMAN PENCERESİNİ AYARLAMA (Son 2 Periyot)
% 50 Hz için 1 periyot = 0.02s. İki periyot = 0.04s.
TotalTime = t_all(end);
AnalyzeWindow = 0.04; 
StartTime = TotalTime - AnalyzeWindow; % 0.3 - 0.04 = 0.26 saniye

% Sadece 0.26 ile 0.30 saniye arasını al (Sistemin oturduğu kısım)
Index = find(t_all >= StartTime);

t_cut     = t_all(Index);
Vin_cut   = Vin_all(Index);
Iin_cut   = Iin_all(Index);
Vout_cut  = Vout_all(Index);
Iload_cut = Iload_all(Index);

%% 4. VERİM HESABI (Gerçek Güç)
Pin_Instant = Vin_cut .* Iin_cut;
Pout_Instant = Vout_cut .* Iload_cut;

Pin_Average = mean(Pin_Instant);  
Pout_Average = mean(Pout_Instant); 
Efficiency = (Pout_Average / Pin_Average) * 100;

%% 5. THD HESABI (2500 Hz Powergui Uyumlu)
Fs = 100000; % 100 kHz örnekleme
dt = 1/Fs;
t_fixed = StartTime : dt : TotalTime;

Iin_fixed = interp1(t_cut, Iin_cut, t_fixed, 'linear');
valid_idx = ~isnan(Iin_fixed);
Iin_fixed = Iin_fixed(valid_idx);

L = length(Iin_fixed);

Y = fft(Iin_fixed);
P2 = abs(Y/L);
P1 = P2(1:floor(L/2)+1);
P1(2:end-1) = 2*P1(2:end-1);
f = Fs*(0:(L/2))/L; 

% 50 Hz (Temel Frekans) Genliğini Bul
[~, idx50] = min(abs(f - 50)); 
Fundamental = P1(idx50);

% 2500 Hz'e (50. Harmonik) kadar olan gürültüyü topla
[~, idxMax] = min(abs(f - 2500)); 
HarmonicsEnergy = sum(P1(idx50+1 : idxMax).^2);
THD_Value = (sqrt(HarmonicsEnergy) / Fundamental) * 100;

%% 6. RAPORU YAZDIR
fprintf('\n==========================================\n');
fprintf('       TAM KAPSAMLI ANALİZ RAPORU\n');
fprintf('==========================================\n');
fprintf('Analiz Edilen Aralık     : %.3f s - %.3f s (Son 2 Periyot)\n', StartTime, TotalTime);
fprintf('------------------------------------------\n');
fprintf('ORTALAMA GİRİŞ GÜCÜ      : %.2f Watt\n', Pin_Average);
fprintf('ORTALAMA ÇIKIŞ GÜCÜ      : %.2f Watt\n', Pout_Average);
fprintf('>>> GERÇEK VERİM         : %% %.2f <<<\n', Efficiency);
fprintf('------------------------------------------\n');
fprintf('Giriş Akımı Tepe Değeri  : %.2f Amper\n', max(Iin_cut));
fprintf('>>> HESAPLANAN THD       : %% %.2f <<<\n', THD_Value);
fprintf('==========================================\n');

%% 7. GRAFİK ÇİZİMİ
figure('Name', 'Giriş Akımı Harmonikleri', 'Color', 'white');
bar(f(1:idxMax), P1(1:idxMax), 'b');
grid on;
title(sprintf('Giriş Akımı FFT Analizi (THD = %% %.2f)', THD_Value));
xlabel('Frekans (Hz)');
ylabel('Genlik (Amper)');
xlim([0 2500]); % Eksen tam 2500 Hz'e kadar ayarlandı