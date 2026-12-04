struct VS_INPUT
{
	float3 pos : POSITION;	 // モデルの頂点座標
	float3 normal : NORMAL0; // モデルの法線方向
	float4 diffuse : COLOR0; // この二つはないとうまく値が入らない
	float4 specular : COLOR1;
	float4 uv : TEXCOORD0;	  // ピクセルuv
	float4 suv : TEXCOORD1;	  // サブUV
	float3 tangent : TANGENT; // 接線
	float3 bin : BINORMAL;	  // 従法線

	int4 blendIndices : BLENDINDICES0; // 影響を受けるボーン番号(最大4本)
	float4 blendWeight : BLENDWEIGHT0; // 各ボーンの影響度
};

struct VS_OUTPUT
{
	float4 pos : SV_POSITION;	 // スクリーン空間の位置
	float2 uv : TEXCOORD0;		 // UV座標
	float3 normal : NORMAL;		 // ワールド空間の法線
	float3 worldPos : TEXCOORD1; // ピクセルシェーダーに渡すワールド座標
	float3 tangent : TANGENT;	 // ワールド空間の接線
};

cbuffer MatrixBuffer : register(b5)
{
	float4x4 world; // ワールド行列
	float4x4 view;	// カメラ行列
	float4x4 proj;	// プロジェクション行列
}

cbuffer CameraBuffer : register(b6)
{
	float3 cameraPos; // カメラの位置
	float padding;	  // 16バイトアライメント
}

cbuffer LocalWorldMatrixBuffer : register(b3)
{
	float4 localWorldMatrix[162]; // 1ボーンにつきfloat4が3行、54ボーン分
}

// 画面上での線の太さ
// カメラまでの距離によって太さを変えたいので割合にする
static const float outline_width_rate = 0.002f;

VS_OUTPUT main(VS_INPUT input)
{
	VS_OUTPUT output;

	// スキニング行列の合成
	float4 skinRow0 = localWorldMatrix[input.blendIndices.x + 0] * input.blendWeight.x;
	float4 skinRow1 = localWorldMatrix[input.blendIndices.x + 1] * input.blendWeight.x;
	float4 skinRow2 = localWorldMatrix[input.blendIndices.x + 2] * input.blendWeight.x;

	skinRow0 += localWorldMatrix[input.blendIndices.y + 0] * input.blendWeight.y;
	skinRow1 += localWorldMatrix[input.blendIndices.y + 1] * input.blendWeight.y;
	skinRow2 += localWorldMatrix[input.blendIndices.y + 2] * input.blendWeight.y;

	skinRow0 += localWorldMatrix[input.blendIndices.z + 0] * input.blendWeight.z;
	skinRow1 += localWorldMatrix[input.blendIndices.z + 1] * input.blendWeight.z;
	skinRow2 += localWorldMatrix[input.blendIndices.z + 2] * input.blendWeight.z;

	skinRow0 += localWorldMatrix[input.blendIndices.w + 0] * input.blendWeight.w;
	skinRow1 += localWorldMatrix[input.blendIndices.w + 1] * input.blendWeight.w;
	skinRow2 += localWorldMatrix[input.blendIndices.w + 2] * input.blendWeight.w;

	// 頂点の変換を行う
	float4 worldPos;
	worldPos.x = dot(float4(input.pos.xyz, 1.0f), skinRow0);
	worldPos.y = dot(float4(input.pos.xyz, 1.0f), skinRow1);
	worldPos.z = dot(float4(input.pos.xyz, 1.0f), skinRow2);
	worldPos.w = 1.0f;

	// ボーンの動きを含めて法線を変換する(wを0にして方向として変換)
	float3 worldNormal;
	worldNormal.x = dot(float4(input.normal.xyz, 0.0f), skinRow0);
	worldNormal.y = dot(float4(input.normal.xyz, 0.0f), skinRow1);
	worldNormal.z = dot(float4(input.normal.xyz, 0.0f), skinRow2);
	worldNormal = normalize(worldNormal);
	float3 worldTangent = normalize(mul(float4(input.tangent.xyz, 0.0f), transpose(world)).xyz);

	// 頂点を移動させる前にカメラまでの距離によって太さが変わるようにする
	float toCameraDist = distance(cameraPos, worldPos.xyz);

	// モデルの法線方向に頂点を移動させる
	worldPos = float4(
		worldPos.xyz + worldNormal * toCameraDist * outline_width_rate,
		worldPos.w);

	// 受け取ったワールド座標をビュー座標にして
	// ビュー座標をスクリーン座標に変換
	float4 viewPos = mul(worldPos, transpose(view));
	float4 screenPos = mul(viewPos, transpose(proj));

	output.pos = screenPos;
	output.normal = worldNormal;
	output.tangent = worldTangent;
	output.uv = input.uv;
	output.worldPos = worldPos.xyz;

	return output;
}
