#include "OceanRender.hlsli"
#include "GerstnerSurface.hlsli"

Texture2D<float4> SceneWithWater : register(t5); // 水面を描画したあとのシーンの色
Texture2D<float> OpaqueDepth : register(t6); // 水面を描画する前の深度
Texture2D<float> SceneWithWaterDepth : register(t7); // 水面を含めた描画後の深度

/// ================================================================
/// 視線が水中を通る距離に応じてシーン色を減衰させ、集光模様を重ねる
/// ================================================================
float4 main(float4 position : SV_POSITION) : SV_TARGET
{
    // 画面上の画素に対応する描画前後の深度を取得する。
    uint width, height;
    SceneWithWaterDepth.GetDimensions(width, height);
    float2 uv = position.xy / float2(width, height);
    int3 pixel = int3(int2(position.xy), 0);
    float depth = SceneWithWaterDepth.Load(pixel);
    float opaqueDepth = OpaqueDepth.Load(pixel);

    // 水面を含む深度から、画素に写っている点のワールド座標を復元する。
    float3 endpoint = ReconstructWorldPosition(uv, depth);
    float sceneDistance = length(endpoint - WaterCameraPosition);
    float nearWaterDistance = 0.0;
    float sceneInWater = 1.0;

    // ニアクリップ面が水面に近いとき、視線の水中区間を求める。
    if (NearPlaneWaterline > 0.5)
    {
        // 水面の近くでは、視線をカメラからニア面までと、ニア面から描画点までに分ける。
        // SignedWaterDepth は波面より下で正になる。
        float3 nearPoint = ReconstructWorldPosition(uv, 0.0);
        float nearDepth = SignedWaterDepth(nearPoint);

        // 両端が波面をまたぐ場合は、符号付き深さを線形補間して水中区間の割合を求める。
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

        // 画素間の深さの変化から境界の幅を求め、画面上の水面境界のギザつきを抑える。
        float edge = max(0.5 * fwidth(nearDepth), 1e-4);
        sceneInWater = smoothstep(-edge, edge, nearDepth);
        nearWaterDistance = nearLength * wetFraction;
        sceneDistance = length(endpoint - nearPoint);
    }

    // 水面を含めて描画したシーンの色を取得する。
    float3 color = SceneWithWater.Load(pixel).rgb;

    // 手前に水面が描かれておらず、平均水面より下にある不透明物へ集光模様を重ねる。
    if (opaqueDepth < 1.0 && depth >= opaqueDepth && endpoint.y < WaterSurfaceY && sceneInWater > 0.0)
    {
        // 集光模様をワールド XZ 座標でサンプリングし、水面から深いほど弱める。
        float depthBelowSurface = WaterSurfaceY - endpoint.y;
        float caustics = CausticsPattern(endpoint.xz) * CausticsStrength * exp(-0.35 * depthBelowSurface);
        color += color * float3(0.48, 0.83, 1.0) * caustics * sceneInWater;
    }

    // 水中を通る距離に応じて光を指数的に減衰させる。視程が短いほど減衰が強くなる。
    // ニア面より先の減衰は、水面境界を平滑化した sceneInWater の割合で適用する。
    float extinction = 3.0 / max(UnderwaterVisibility, 1.0);
    float transmission = exp(-extinction * nearWaterDistance) * lerp(1.0, exp(-extinction * sceneDistance), sceneInWater);

    // 光が届きにくい画素ほど、元のシーン色を水中色に近づける。
    return float4(lerp(UnderwaterColor, color, transmission), 1.0);
}
