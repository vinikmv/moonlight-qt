#include "d3d11_sharpen.hlsli"

Texture2D<min16float> luminancePlane : register(t0);
Texture2D<min16float2> chrominancePlane : register(t1);
SamplerState theSampler : register(s0);

struct ShaderInput
{
    float4 pos : SV_POSITION;
    float2 tex : TEXCOORD0;
};

cbuffer CSC_CONST_BUF : register(b0)
{
    min16float3x3 cscMatrix;
    min16float3 offsets;
    min16float2 chromaOffset;
    min16float2 chromaTexMax;
    float sharpness;
};

min16float4 main(ShaderInput input) : SV_TARGET
{
    float luma = luminancePlane.Sample(theSampler, input.tex);

    [branch]
    if (sharpness > 0.0) {
        uint width, height;
        luminancePlane.GetDimensions(width, height);

        float2 n, s, e, w;
        casNeighbourCoords(input.tex, float2(1.0 / width, 1.0 / height), chromaTexMax, n, s, e, w);
        luma = casSharpen(luma,
                          luminancePlane.Sample(theSampler, n),
                          luminancePlane.Sample(theSampler, s),
                          luminancePlane.Sample(theSampler, e),
                          luminancePlane.Sample(theSampler, w),
                          sharpness);
    }

    // Clamp the chrominance texcoords to avoid sampling the row of texels adjacent to the alignment padding
    min16float3 yuv = min16float3((min16float)luma,
                                  chrominancePlane.Sample(theSampler, min(input.tex + chromaOffset, chromaTexMax.rg)));

    // Subtract the YUV offset for limited vs full range
    yuv -= offsets;

    // Multiply by the conversion matrix for this colorspace
    yuv = mul(yuv, cscMatrix);

    return min16float4(yuv, 1.0);
}
