// Contrast adaptive luma sharpening, modeled on AMD FidelityFX CAS.
//
// The sharpening weight is scaled by the local headroom (distance of the
// 3x3 cross neighbourhood from black/white) so flat or high-contrast areas
// get little sharpening, which avoids halos and clipping.
//
// c is the centre sample and n/s/e/w are the neighbouring luma samples one
// source texel away. sharpness is 0 (off) to 1 (max).
float casSharpen(float c, float n, float s, float e, float w, float sharpness)
{
    float mn = min(c, min(min(n, s), min(e, w)));
    float mx = max(c, max(max(n, s), max(e, w)));

    float amp = saturate(min(mn, 1.0 - mx) / max(mx, 1.0 / 1024.0));
    amp = sqrt(amp);

    // Peak weight ranges from -1/8 (subtle) to -1/5 (strong)
    float wgt = -amp / lerp(8.0, 5.0, sharpness);

    return saturate((c + wgt * (n + s + e + w)) / (1.0 + 4.0 * wgt));
}

// Returns the texcoord offsets of the 4 neighbouring texels, clamped so they
// never sample the alignment padding past texMax.
void casNeighbourCoords(float2 tex, float2 texelSize, float2 texMax,
                        out float2 n, out float2 s, out float2 e, out float2 w)
{
    n = float2(tex.x, max(tex.y - texelSize.y, 0.0));
    s = float2(tex.x, min(tex.y + texelSize.y, texMax.y));
    e = float2(min(tex.x + texelSize.x, texMax.x), tex.y);
    w = float2(max(tex.x - texelSize.x, 0.0), tex.y);
}
