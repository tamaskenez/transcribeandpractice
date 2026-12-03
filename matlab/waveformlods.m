% Load audio file, make mono mix
[Y, fs] = audioread('/Users/tamas/Desktop/bubble chorus.mp3');
%[Y, fs] = audioread('/Users/tamas/Desktop/bubble1.mp3');

Y = Y(700000:800000, 1);

N = size(Y, 1);

lod = 1;
qs = [0:6]/6;
Q = length(qs);
x = make_waveform_quantile_lod(Y, lod, qs);
%x = sqrt(make_waveform_quantile_lod(Y.^2, lod, qs));
%x = make_waveform_quantile_lod(Y.^2, lod, qs);
%x = pow2db(make_waveform_quantile_lod(Y.^2, lod, qs));

M = size(x, 1);
hold off
clf
for j = 1:size(x, 2)
    plot(1:M, x(:, j), 'k');
    hold on
end
hold off

W = 1000;
if M > W
    x = x(round(M/2-W/2)+1:round(M/2+W/2), :);
    M = size(x, 1);
end

A = 300;

IX = max(min(floor((x + 1) / 2 * A) + 1, A), 1);
IX = [ones(M, 1) IX ones(M, 1) * A + 1];


S = nan(M, A);
IXC = size(IX, 2);
for tix = 1:M
    for pix = 1:IXC-1
        fromto = IX(tix, pix:pix+1);
        %S(tix, fromto(1):fromto(2)) = -abs(-pix + IXC/2);
        if pix == 1 || pix == IXC-1
            S(tix, fromto(1):fromto(2)) = 0;
        else
            d = fromto(2) - fromto(1);
            S(tix, fromto(1):fromto(2)) = log(1/d) + 5;
        end
    end
end
S = S';

[hh, ww] = size(S);
f = figure(1); clf(f);
set(f, 'units', 'pixels');
p = get(f, 'position');
set(f, 'position', [p(1) p(2) ww hh]);
ax = axes('parent', f, 'units', 'pixels', 'position', [1 1 ww hh]);
imagesc(ax, S);
axis(ax, 'off');

% Computing one column of the waveform:
% L = 51; x=Y(1:L); hold off, clf; for Q = [3 6 10 15 21]; qs = (0:Q)/Q; y = iosr.statistics.quantile(x, qs, [], 'r-4', gausswin(L))'; plot((y(1:end-1)+y(2:end))/2, mag2db(diff(y)*Q)), hold on; end; hold off; grid
% where the diff is very small there are more samples concentrated, diff(y) will be low (>0)
