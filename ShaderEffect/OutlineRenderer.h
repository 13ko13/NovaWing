#pragma once

//キャラクターにアウトラインを付ける
class OutlineRenderer
{
public:
	OutlineRenderer();
	~OutlineRenderer();

	//アウトラインを描画
	//デフォルトではスキニング無し
	void Draw(int modelHandle, bool isSkinning = false);

	//1つのフレームだけアウトラインを描画する(スキニング無し)
	//フレームごとに行列が違うモデル(フレームごとに描くモデル)用
	void DrawFrame(int modelHandle, int frameIndex);

private:
	//シェーダーを読み込む
	void LoadShaders();
	//カリングを反転する
	void FlipMeshCulling(int modelHandle);
	//アウトライン用のシェーダーをセットして、カリングを反対にする
	void BeginDraw(int modelHandle, bool isSkinning);
	//カリングとシェーダーを元に戻す
	void EndDraw(int modelHandle);

private:
	//アウトラインに使用するシェーダー
	int m_outlineVSH = -1;
	int m_outlinePSH = -1;
	int m_skinnedOutlineVSH = -1;
};
