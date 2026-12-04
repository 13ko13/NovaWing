struct VS_INPUT
{
    float4 pos : POSITION; //モデルの頂点座標
    float3 normal : NORMAL0; //モデルの法線方向
    float4 diffuse : COLOR0; //この二つはないとうまく値が入らない
    float4 specular : COLOR1;
    float2 uv : TEXCOORD0; //ピクセルuv
    float3 tangent : TANGENT; //接線
};

struct VS_OUTPUT
{
    float4 pos : SV_POSITION; //スクリーン空間の位置
    float2 uv : TEXCOORD0; //UV座標
    float3 normal : NORMAL; //ワールド空間の法線
    float3 worldPos : TEXCOORD1; //ピクセルシェーダーに渡すワールド座標
    float3 tangent : TANGENT; //ワールド空間の接線
};

cbuffer MatrixBuffer : register(b5)
{
    float4x4 world; //ワールド行列
    float4x4 view; //カメラ行列
    float4x4 proj; //プロジェクション行列
}

cbuffer CameraBuffer : register(b6)
{
    float3 cameraPos; //カメラの位置
    float padding; //16バイトアライメント
}

//画面上での線の太さ
//カメラまでの距離によって太さを変えたいので割合にする
static const float outline_width_rate = 0.002f;

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    //ローカル座標→ワールド座標
    float4 worldPos = mul(input.pos, transpose(world));

    //wの値を0にすることで、方向として変換する
    float3 worldNormal = normalize(mul(float4(input.normal.xyz, 0.0f), transpose(world)).xyz);
    float3 worldTangent = normalize(mul(float4(input.tangent.xyz, 0.0f), transpose(world)).xyz);

	//頂点を移動させる前にカメラまでの距離によって太さが変わるようにする
	float toCameraDist = distance(cameraPos,worldPos.xyz);

	// モデルの法線方向に頂点を移動させる
	worldPos = float4(
		worldPos.xyz + worldNormal *toCameraDist * outline_width_rate,
		worldPos.w
	);
	
	//受け取ったワールド座標をビュー座標にして
	//ビュー座標をスクリーン座標に変換
    float4 viewPos = mul(worldPos, transpose(view));
    float4 screenPos = mul(viewPos, transpose(proj));

    output.pos = screenPos;
    output.normal = worldNormal;
    output.tangent = worldTangent;
    output.uv = input.uv;
    output.worldPos = worldPos.xyz;

    return output;
}
