#include "OceanRender.hlsli"
#include "GerstnerSurface.hlsli"

Texture2D<float4> SceneWithWater : register(t5);
Texture2D<float> OpaqueDepth : register(t6);
Texture2D<float> SceneWithWaterDepth : register(t7);

float4 main(float4 position : SV_POSITION) : SV_TARGET
{
    uint width, height;
    SceneWithWaterDepth.GetDimensions(width, height);
    float2 uv = position.xy / float2(width, height);
    int3 pixel = int3(int2(position.xy), 0);
    float depth = SceneWithWaterDepth.Load(pixel);
    float opaqueDepth = OpaqueDepth.Load(pixel);
    float3 endpoint = ReconstructWorldPosition(uv, depth);
    float sceneDistance = length(endpoint - WaterCameraPosition);
    float nearWaterDistance = 0.0;
    float sceneInWater = 1.0;
    if (NearPlaneWaterline > 0.5)
    {
        float3 nearPoint = ReconstructWorldPosition(uv, 0.0);
        float nearDepth = SignedWaterDepth(nearPoint);
        // カメラ中心とニア面が波面の反対側なら、クリップされた区間の交点を補間する。
        float cameraDepth = SignedWaterDepth(WaterCameraPosition);
        bool cameraWet = cameraDepth > 0.0;
        bool nearWet = nearDepth > 0.0;
        float nearLength = length(nearPoint - WaterCameraPosition);
        float wetFraction = nearWet ? 1.0 : 0.0;
        if (cameraWet != nearWet)
        {
            float crossing = abs(cameraDepth) / max(abs(cameraDepth) + abs(nearDepth), 1e-5);
            wetFraction = cameraWet ? crossing : (1.0 - crossing);
        }
        float edge = max(0.5 * fwidth(nearDepth), 1e-4);
        sceneInWater = smoothstep(-edge, edge, nearDepth);
        nearWaterDistance = nearLength * wetFraction;
        sceneDistance = length(endpoint - nearPoint);
    }
    float3 color = SceneWithWater.Load(pixel).rgb;
    if (opaqueDepth < 1.0 && depth >= opaqueDepth && endpoint.y < WaterSurfaceY && sceneInWater > 0.0)
    {
        float depthBelowSurface = WaterSurfaceY - endpoint.y;
        float caustics = CausticsPattern(endpoint.xz) * CausticsStrength * exp(-0.35 * depthBelowSurface);
        color += color * float3(0.48, 0.83, 1.0) * caustics * sceneInWater;
    }
    float extinction = 3.0 / max(UnderwaterVisibility, 1.0);
    float transmission = exp(-extinction * nearWaterDistance)
                       * lerp(1.0, exp(-extinction * sceneDistance), sceneInWater);
    return float4(lerp(UnderwaterColor, color, transmission), 1.0);
}
