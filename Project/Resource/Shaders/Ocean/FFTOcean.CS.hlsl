/// ================================================================
/// FFT Ocean - Compute Shader
/// ================================================================

/// ================================================================
/// 定数バッファ
/// ================================================================
cbuffer OceanParams : register(b0)
{
    uint N;              // グリッドサイズ（例: 256）
    float L;             // タイル実空間サイズ（例: 1000.0）
    float Time;          // 経過時間
    float WindSpeed;     // 風速 [m/s]
    float2 WindDir;      // 風向き（正規化済み）
    float Amplitude;     // Phillips 振幅係数 A
    float Lambda;        // Choppy Wave 強度（0.0 〜 1.5）
    float FoamThreshold; // 泡判定しきい値（0.0 〜 1.0）
}

cbuffer ButterflyParams : register(b1)
{
    uint Stage;         // バタフライステージ（0 〜 log2(N)-1）
    uint PingPong;      // 0=Ping→Pong, 1=Pong→Ping
    uint Direction;     // 0=水平方向, 1=垂直方向
    uint InputSource;   // 0=Hkt, 1=Dx, 2=Dz
}

/// ================================================================
/// テクスチャ（UAV）
/// ================================================================
RWTexture2D<float4> H0Texture : register(u0);       // 初期スペクトル
RWTexture2D<float4> HktTexture : register(u1);      // 時間更新スペクトル（高さ）
RWTexture2D<float4> DxTexture : register(u2);       // 水平変位スペクトル X
RWTexture2D<float4> DzTexture : register(u3);       // 水平変位スペクトル Z
RWTexture2D<float4> PingTexture : register(u4);     // IFFT Ping バッファ
RWTexture2D<float4> PongTexture : register(u5);     // IFFT Pong バッファ
RWTexture2D<float4> DisplaceMap : register(u6);     // 最終変位マップ (Dx, height, Dz)
RWTexture2D<float4> NormalFoamMap : register(u7);   // 法線 (rgb) + 泡強度 (a)

/// ================================================================
/// 複素数演算ユーティリティ
/// ================================================================

/// ================================================================
/// 実部と虚部の組で表した２つの複素数を乗算する
/// ================================================================
float2 ComplexMul(float2 a, float2 b)
{
    return float2(a.x * b.x - a.y * b.y,
                  a.x * b.y + a.y * b.x);
}

/// ================================================================
/// 虚部の符号を反転して複素共役を返す
/// ================================================================
float2 ComplexConj(float2 a)
{
    return float2(a.x, -a.y);
}

/// ================================================================
/// オイラーの公式で複素指数 e^(iθ) を求める
/// ================================================================
float2 EulerExp(float theta)
{
    return float2(cos(theta), sin(theta));
}

/// ================================================================
/// 一様乱数の組を Box–Muller 法で正規乱数の組に変換する
/// ================================================================
float2 BoxMuller(float u1, float u2)
{
    float r = sqrt(-2.0 * log(max(u1, 1e-7)));
    float theta = 6.28318530 * u2;
    return float2(r * cos(theta), r * sin(theta));
}

/// ================================================================
/// 整数のシードから 0〜1 の擬似乱数を生成する
/// ================================================================
float Hash(uint seed)
{
    seed = (seed ^ 61u) ^ (seed >> 16u);
    seed *= 9301u;
    seed ^= seed >> 4u;
    seed *= 0x27d4eb2du;
    seed ^= seed >> 15u;
    return float(seed) / 4294967295.0;
}

/// ================================================================
/// 波数と風から Phillips スペクトルの強度を求める
/// ================================================================
float PhillipsSpectrum(float2 k)
{
    float kLen = length(k);
    if (kLen < 1e-5)
        return 0.0;

    float kLen2 = kLen * kLen;
    float kLen4 = kLen2 * kLen2;

    float g = 9.81;
    float Lk = (WindSpeed * WindSpeed) / g; // 最大波長 L = V^2/g
    float Lk2 = Lk * Lk;

    float phillip = Amplitude
                  * exp(-1.0 / (kLen2 * Lk2))
                  / kLen4;

    // 風向きとの一致度（内積の2乗）
    float2 kNorm = k / kLen;
    float kDotW = dot(kNorm, WindDir);
    phillip *= kDotW * kDotW;

    // 風と逆向きの微細な波を抑制
    phillip *= exp(-kLen2 * 0.0001);

    return max(phillip, 0.0);
}

/// ================================================================
/// 初期化または設定変更時に初期スペクトルを生成する
/// ================================================================
[numthreads(16, 16, 1)]
void InitSpectrum(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    float pi2 = 6.28318530;

    // グリッドの中心を原点とする波数ベクトルを求める。
    float2 k;
    k.x = (id.x - (int) N / 2) * (pi2 / L);
    k.y = (id.y - (int) N / 2) * (pi2 / L);

    // スペクトルに従う強さを求め、正規乱数と組み合わせて初期値を格納する。
    float p = sqrt(max(PhillipsSpectrum(k), 0.0) * 0.5);
    uint seed = ((uint)id.x + (uint)id.y * N) * 2u;
    float2 gaussian = BoxMuller(Hash(seed), Hash(seed + 1u));
    H0Texture[id] = float4(gaussian * p, 0.0, 0.0);
}

/// ================================================================
/// 現在時刻の高さと X・Z 方向の変位スペクトルを計算する
/// ================================================================
[numthreads(16, 16, 1)]
void UpdateSpectrum(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    float pi2 = 6.28318530;

    float2 k;
    k.x = (id.x - (int) N / 2) * (pi2 / L);
    k.y = (id.y - (int) N / 2) * (pi2 / L);

    // 波数から分散関係を使って角周波数を求める。
    float kLen = length(k);
    float g = 9.81;
    float omega = sqrt(g * max(kLen, 1e-5)); // 分散関係

    // 正負の波数に対応する初期スペクトルを取得する。
    int2 opposite = (int2(N, N) - id) % int(N);
    float2 h0 = H0Texture[id].xy;
    float2 h0c = H0Texture[opposite].xy;

    // h(k,t) = h0(k)*e^(iωt) + conj(h0(-k))*e^(-iωt)
    float2 hkt = ComplexMul(h0, EulerExp(omega * Time))
               + ComplexMul(ComplexConj(h0c), EulerExp(-omega * Time));

    HktTexture[id] = float4(hkt, 0, 0);

    // Choppy Wave 変位スペクトル: D(k) = -i*(k/|k|)*h(k,t)
    float2 kNorm = (kLen > 1e-5) ? (k / kLen) : (float2) 0;

    // Nyquist の変位成分を除き、逆変換後の水平変位を実数に保つ。
    if (id.x == 0) kNorm.x = 0.0;
    if (id.y == 0) kNorm.y = 0.0;
    float2 minusI = float2(0, -1);

    DxTexture[id] = float4(ComplexMul(minusI * kNorm.x, hkt), 0, 0);
    DzTexture[id] = float4(ComplexMul(minusI * kNorm.y, hkt), 0, 0);
}

/// ================================================================
/// 指定したビット数の範囲でビット順を反転する
/// ================================================================
uint BitReverse(uint v, uint bits)
{
    return reversebits(v) >> (32u - bits);
}

/// ================================================================
/// 逆 FFT に向けてスペクトルの行列をビット反転順に並べ替える
/// ================================================================
[numthreads(16, 16, 1)]
void BitReverseSpectrum(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    uint bits = (uint) round(log2((float) N));
    int2 reversed = int2(BitReverse((uint)id.x, bits), BitReverse((uint)id.y, bits));

    // 入力の種類に対応するスペクトルを Ping テクスチャへ並べ替える。
    float4 src;
    if (InputSource == 0)
        src = HktTexture[reversed]; // Height
    else if (InputSource == 1)
        src = DxTexture[reversed]; // Dx
    else
        src = DzTexture[reversed]; // Dz

    PingTexture[id] = src;
}

/// ================================================================
/// 指定した方向と段に対して逆 FFT のバタフライ演算を１段進める
/// ================================================================
[numthreads(16, 16, 1)]
void ButterflyIFFT(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;

    // 指定された方向に沿って、この段で組になる要素の添字を求める。
    uint span = 1u << Stage;
    uint stride = span << 1u;

    uint idx = (Direction == 0) ? (uint) id.x : (uint) id.y;
    uint groupIdx = idx / stride;
    uint withinGroup = idx % stride;

    uint topIdx = groupIdx * stride + (withinGroup % span);
    uint botIdx = topIdx + span;

    // Twiddle Factor（IFFT は符号が +）
    float angle = 6.28318530 * float(withinGroup % span) / float(stride);
    float2 twiddle = EulerExp(angle);

    int2 topCoord = (Direction == 0) ? int2(topIdx, id.y) : int2(id.x, topIdx);
    int2 botCoord = (Direction == 0) ? int2(botIdx, id.y) : int2(id.x, botIdx);

    // 現在の読み取り側のテクスチャから２つの複素数を取得する。
    float2 topVal, botVal;
    if (PingPong == 0)
    {
        topVal = PingTexture[topCoord].xy;
        botVal = PingTexture[botCoord].xy;
    }
    else
    {
        topVal = PongTexture[topCoord].xy;
        botVal = PongTexture[botCoord].xy;
    }

    // 回転因子を適用した値を加減算し、反対側のテクスチャへ書き込む。
    float2 twBot = ComplexMul(twiddle, botVal);
    float2 result = topVal + (withinGroup < span ? twBot : -twBot);
    if (PingPong == 0)
        PongTexture[id] = float4(result, 0, 0);
    else
        PingTexture[id] = float4(result, 0, 0);
}

/// ================================================================
/// 逆 FFT の結果を読み取るテクスチャ
/// ================================================================
Texture2D<float4> HeightIFFT : register(t0);
Texture2D<float4> DxIFFT : register(t1);
Texture2D<float4> DzIFFT : register(t2);

/// ================================================================
/// 高さと X・Z 変位を正規化し、変位マップにまとめる
/// ================================================================
[numthreads(16, 16, 1)]
void AssembleDisplacement(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    float scale = 1.0 / float(N * N);

    // 符号反転（周波数シフトの逆操作）
    float sign = ((id.x + id.y) & 1) ? -1.0 : 1.0;

    // 逆変換結果を正規化し、水平成分に変位の倍率を掛ける。
    float height = HeightIFFT[id].x * scale * sign;
    float dx = DxIFFT[id].x * scale * sign * Lambda;
    float dz = DzIFFT[id].x * scale * sign * Lambda;

    DisplaceMap[id] = float4(dx, height, dz, 1.0);
}

/// ================================================================
/// 逆 FFT の一時結果を対応する水平変位テクスチャに保存する
/// ================================================================
[numthreads(16, 16, 1)]
void SaveIFFTResult(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    float4 result = PingTexture[id];

    if (InputSource == 1)
        DxTexture[id] = result; // Dx IFFT結果を保存
    else if (InputSource == 2)
        DzTexture[id] = result; // Dz IFFT結果を保存
}

/// ================================================================
/// 周囲の変位を使って法線と波頭の泡の強度を計算する
/// ================================================================
[numthreads(16, 16, 1)]
void ComputeNormalFoam(uint3 DTid : SV_DispatchThreadID)
{
    int2 id = (int2) DTid.xy;
    uint uN = N;
    float dx = L / float(N); // 実空間上のピクセル間隔

    // トーラス折り返しで隣接ピクセルを取得
    int2 left = int2((id.x - 1 + uN) % uN, id.y);
    int2 right = int2((id.x + 1) % uN, id.y);
    int2 down = int2(id.x, (id.y - 1 + uN) % uN);
    int2 up = int2(id.x, (id.y + 1) % uN);

    float3 dL = DisplaceMap[left].xyz;
    float3 dR = DisplaceMap[right].xyz;
    float3 dD = DisplaceMap[down].xyz;
    float3 dU = DisplaceMap[up].xyz;

    // 実空間座標（変位を加味）
    float3 posL = float3(-dx + dL.x, dL.y, dL.z);
    float3 posR = float3(dx + dR.x, dR.y, dR.z);
    float3 posD = float3(dD.x, dD.y, -dx + dD.z);
    float3 posU = float3(dU.x, dU.y, dx + dU.z);

    float3 tangentX = posR - posL;
    float3 tangentZ = posU - posD;
    float3 normal = normalize(cross(tangentZ, tangentX));

    // --- Jacobian 行列式（泡判定） ---
    // 水平変位には Lambda が適用済みなので、勾配をそのまま使う。
    float invD2 = 1.0 / (2.0 * dx);
    float dDxdx = (dR.x - dL.x) * invD2;
    float dDzdz = (dU.z - dD.z) * invD2;
    float dDxdz = (dU.x - dD.x) * invD2;
    float dDzdx = (dR.z - dL.z) * invD2;

    float J = (1.0 + dDxdx) * (1.0 + dDzdz) - dDxdz * dDzdx;

    // J が小さい（頂点が密集）ほど泡が強い
    float foam = saturate(FoamThreshold - J);

    // 法線を [0,1] に変換して格納、a チャンネルに泡強度
    NormalFoamMap[id] = float4(normal * 0.5 + 0.5, foam);
}
