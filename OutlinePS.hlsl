Texture2D<float4> tex : register(t0);
SamplerState smp : register(s0);

struct PS_INPUT
{
    float4 pos : SV_Position; //スクリーン空間の位置
    float2 uv : TEXCOORD0; //UV座標
    float3 normalWS : NORMAL; //ワールド空間の法線
    float3 worldPos : TEXCOORD1; //ワールド座標
    float3 tangentWS : TANGENT; //ワールド空間の接線
};

cbuffer CameraBuffer : register(b6)
{
    float3 cameraPos; //カメラの位置
    float padding; //16バイトアライメント
}

//アウトラインの色
static const float4 outline_col = float4(1.0f,0.0f,0.0f,1.0f);

float4 main(PS_INPUT input) : SV_TARGET
{
    return outline_col;
}
