function y = make_waveform_quantile_lod(x, lod_level, qs)

assert(isvector(x));
assert(isvector(qs));
assert(isscalar(lod_level));

step = 2^lod_level;
N = size(x, 1);
NN = N;
for i = 1:lod_level
    NN = ceil(NN / 2);
end

is = 1:NN;
js = (is - 1) * step + 1;
H = 4 * step - 1;
froms = js - H;

IX = froms + (0:2 * H)';

offset = 1 - IX(1,1);
IX = IX + offset;
maxix = max(max(IX));

x_pad = zeros(maxix, 1);
x_pad(1 + offset : 1 + offset + N - 1) = x;

B = x_pad(IX);

% w = ones(2 * H + 1, 1);
w = gausswin(2 * H + 1);
switch 3
    case 1
        y = quantile(B, qs)';
    case 2
        w = repmat(w, 1, size(B, 2));
        method = 'r-1';
        y = iosr.statistics.quantile(B, qs, [], method, w)';
    case 3
        type = 4;
        y = wprctile(B, qs*100, w, type)';
    otherwise
        assert(false);
end
