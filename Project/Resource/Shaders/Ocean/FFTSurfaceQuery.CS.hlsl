#include "GerstnerSurface.hlsli"

cbuffer SurfaceQuery : register(b1)
{
    uint QueryCount;
}

struct QueryResult
{
    float height;
    float valid;
    float2 orbitalOffset;
    float2 rippleFlow;
};

Texture2D<float4> DisplaceMap : register(t0);
Texture2D<float4> NormalFoamMap : register(t1);
Texture2D<float2> RippleMap : register(t2);
StructuredBuffer<float2> QueryPositions : register(t3);
RWStructuredBuffer<QueryResult> Results : register(u0);
SamplerState LinearWrap : register(s0);
SamplerState LinearClamp : register(s1);

#include "FFTSurface.hlsli"

[numthreads(64, 1, 1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= QueryCount)
        return;

    QueryResult result = (QueryResult)0;
    float2 worldXZ = QueryPositions[id.x];
    float2 uv = OceanUV(worldXZ);
    if (all(uv >= 0.0) && all(uv <= 1.0))
    {
        // 変位後の座標から頂点の元の座標を近似し、描画と同じ波面を評価する。
        float2 origin = worldXZ;
        [loop]
        for (uint iteration = 0; iteration < 4; ++iteration)
        {
            float2 next = worldXZ - EvaluateFFTSurface(saturate(OceanUV(origin)), origin).offset.xz;
            if (dot(next - origin, next - origin) < 1e-6)
                break;
            origin = next;
        }
        uv = saturate(OceanUV(origin));
        float4 basePosition = mul(float4(uv.x - 0.5, 0.0, uv.y - 0.5, 1.0), World);
        FFTSurfaceSample surface = EvaluateFFTSurface(uv, basePosition.xz);
        result.height = basePosition.y + surface.offset.y;
        result.valid = 1.0;
        result.orbitalOffset = surface.orbitalOffset;
        result.rippleFlow = surface.rippleFlow;
    }
    Results[id.x] = result;
}
