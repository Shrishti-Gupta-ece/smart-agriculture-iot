% ThingSpeak MATLAB Analysis: hours until soil reaches the pump-ON level
CH = 0;            % your channel ID
KEY = '';          % read API key
[soil, t] = thingSpeakRead(CH,'Fields',3,'NumMinutes',180,'ReadKey',KEY);
ok = ~isnan(soil); soil = soil(ok); t = t(ok);
% use only readings since the last watering (last big rise)
i = find(diff(soil) > 5, 1, 'last'); if ~isempty(i), soil = soil(i+1:end); t = t(i+1:end); end
if numel(soil) < 10, disp('Not enough data'); return; end
p = polyfit(hours(t - t(1)), soil, 1);   % p(1) = % per hour
if p(1) >= 0, disp('Soil is not drying'); else
  fprintf('Irrigation in about %.1f h\n', max(0,(soil(end)-35)/-p(1))); end
