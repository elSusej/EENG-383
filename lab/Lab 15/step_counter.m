function distance = step_counter(stepLength, fileName)

%Converts MPU 6050 z-axis acceleration data into walking distance traveled by
%counting steps (based on # of peaks in data) 
%Data should be in csv format
%Assuming FSR of +/- 8 g's, Fs = 2000 Hz (T = 500 us), DLPF has 44 Hz BW

terminalOut = importdata(fileName);

accelData = terminalOut.data(83:end) * 2^(-12); 
t = (0:length(accelData)-1) * (1/2000);

figure; clf;
plot(t, accelData);
xlabel('Time (s)');
ylabel('Acceleration in Gs');
title('Acceleration Data Walking Down my Hallway');
grid on;

[pks, indxs] = findpeaks(accelData, 'MinPeakHeight', 0.9,'MinPeakDistance', 500);

numStrides = length(pks);
distance = strideLength * numStrides;

end
