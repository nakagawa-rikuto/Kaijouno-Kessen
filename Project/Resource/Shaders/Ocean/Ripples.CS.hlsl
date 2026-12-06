/// ================================================================
/// Ripple Simulator - Compute Shader
/// 波動方程式: ∂²h/∂t² = c² * ∇²h
/// Ping-Pong バッファで前フレーム・現フレームを交互に使用
/// ================================================================

// Rippleシミュレーションのパラメータ
cbuffer RippleParams : register(b0)
{
    uint GridSize; // グリッドサイズ（OceanのNと一致）
    float CellSize; // 実空間上のセルサイズ (gridWidth / GridSize)
    float WaveSpeed; // 波の伝播速度 [m/s]
    float DeltaTime; // フレーム時間
    float Damping; // １ステップごとの減衰係数
    uint PingPong; // 0=Ping読みPong書き, 1=Pong読みPing書き
    float2 RipplePad;
}

// 波紋バッファ（Ping/Pong）
RWTexture2D<float2> RipplePing : register(u0); // .x=現在高さ, .y=前フレーム高さ
RWTexture2D<float2> RipplePong : register(u1);

/// ================================================================
/// 隣接セルの高さから波動方程式を１ステップ進める
/// ================================================================
[numthreads(16, 16, 1)]
void SimulateRipple(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= GridSize || DTid.y >= GridSize) return;
    int2 id = (int2) DTid.xy;
    int edge = (int) GridSize - 1;

    // 波紋が海面の反対側へ回り込まないよう、境界では端のセルを使う。
    int2 idL = int2(max(id.x - 1, 0), id.y);
    int2 idR = int2(min(id.x + 1, edge), id.y);
    int2 idD = int2(id.x, max(id.y - 1, 0));
    int2 idU = int2(id.x, min(id.y + 1, edge));

    // 隣接4セルの現在高さを取得
    float2 cur, left, right, up, down;
    if (PingPong == 0)
    {
        cur = RipplePing[id];
        left = RipplePing[idL];
        right = RipplePing[idR];
        up = RipplePing[idU];
        down = RipplePing[idD];
    }
    else
    {
        cur = RipplePong[id];
        left = RipplePong[idL];
        right = RipplePong[idR];
        up = RipplePong[idU];
        down = RipplePong[idD];
    }

    float h = cur.x; // 現在
    float hPrev = cur.y; // 前フレーム

    // ラプラシアン（有限差分）
    float laplacian = left.x + right.x + up.x + down.x - 4.0 * h;

    // ２次元の波動方程式を安定して解くため、セル幅と時間刻みから求めた係数に上限を設ける。
    float c = WaveSpeed;
    float dt = DeltaTime;
    float dx = CellSize;
    float k = (c * dt / dx) * (c * dt / dx);
    k = clamp(k, 0.0, 0.49); // 安定性のためクランプ

    // 次ステップの高さ
    float hNext = (2.0 * h - hPrev + k * laplacian) * Damping;

    // 書き込み（新=hNext, 旧=h）
    if (PingPong == 0)
        RipplePong[id] = float2(hNext, h);
    else
        RipplePing[id] = float2(hNext, h);
}

// CPU から渡す波紋の位置・半径・強度
struct RippleData
{
    float2 UV;          // 注入位置 UV [0,1]
    float Radius;       // 注入半径（グリッド単位）
    float Strength;     // 注入強度
};

cbuffer RippleInjectionArray : register(b1)
{
    uint InjectionCount;
    float3 Padding;
    RippleData Injections[32]; // Max 32 ripples per frame
}

/// ================================================================
/// CPU から指定された複数の点の波紋をグリッドに加える
/// ================================================================
[numthreads(16, 16, 1)]
void AddRipplePoint(uint3 DTid : SV_DispatchThreadID)
{
    if (DTid.x >= GridSize || DTid.y >= GridSize) return;
    int2 id = (int2) DTid.xy;
    uint N = GridSize;

    // UV化
    float2 uv = (float2) id / N;

    // 各注入点の半径内で波紋の高さを求め、同じセルへの寄与を合計する。
    float totalBump = 0.0;

    for (uint i = 0; i < InjectionCount; ++i)
    {
        float dist = length(uv - Injections[i].UV);

        if (dist <= Injections[i].Radius)
        {
            // コサインプロファイル
            float t = dist / Injections[i].Radius;
            float bump = Injections[i].Strength * cos(t * 3.14159265 * 0.5);
            totalBump += max(bump, 0.0);
        }
    }

    // 注入量を現在の高さに加える。
    if (totalBump > 0.0)
    {
        // 加算
        if (PingPong == 0)
        {
            float2 v = RipplePing[id];
            v.x += totalBump;
            RipplePing[id] = v;
        }
        else
        {
            float2 v = RipplePong[id];
            v.x += totalBump;
            RipplePong[id] = v;
        }
    }
}
