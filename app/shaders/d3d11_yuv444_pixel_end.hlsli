min16float4 main(ShaderInput input) : SV_TARGET
{
    min16float3 yuv = swizzle(videoTex.Sample(theSampler, input.tex));

    [branch]
    if (sharpness > 0.0) {
        uint width, height;
        videoTex.GetDimensions(width, height);

        float2 n, s, e, w;
        casNeighbourCoords(input.tex, float2(1.0 / width, 1.0 / height), chromaTexMax, n, s, e, w);
        yuv.x = (min16float)casSharpen(yuv.x,
                                       swizzle(videoTex.Sample(theSampler, n)).x,
                                       swizzle(videoTex.Sample(theSampler, s)).x,
                                       swizzle(videoTex.Sample(theSampler, e)).x,
                                       swizzle(videoTex.Sample(theSampler, w)).x,
                                       sharpness);
    }

    // Subtract the YUV offset for limited vs full range
    yuv -= offsets;

    // Multiply by the conversion matrix for this colorspace
    yuv = mul(yuv, cscMatrix);

    return min16float4(yuv, 1.0);
}
