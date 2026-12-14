//--------------------------------------------------------------------------------------
// File: GameContext.h
//
// シーンへ渡すゲームコンテキストクラス
//
// Date: 2026.3.3
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#pragma once

#include "Common/StepTimer.h"
#include "Common/DeviceResources.h"
#include "ImaseLib/DebugRenderer.h"
#include "Save&Load.h"

// 各シーンに渡す共通リソースを記述してください
struct GameContext
{
	// ステップタイマー
	DX::StepTimer& timer;

	// デバイスリソース
	DX::DeviceResources& deviceResources;

	// キーボードステートトラッカー
	DirectX::Keyboard::KeyboardStateTracker& keyboardTracker;

    //マウスのステートトラッカー
    DirectX::Mouse::ButtonStateTracker& mouseTracker;

	// コモンステート
	DirectX::CommonStates& commonStates;

	// デバッグ用の描画セット
	Imase::DebugRenderer& debugRenderer;

    // プロゼクション行列
    DirectX::SimpleMath::Matrix& projection;

    // スプライトバッチ
    DirectX::SpriteBatch& spriteBatch;

    //ニアクリップ
    float nearClip;
    //ファークリップ
    float farClip;

    // 現在選択しているステージ
    int selectStage;

    // デバッグモードかどうか
    bool isDebugMode;

	//----- モデル -----//
	// プレイヤーのモデル
    DirectX::Model* playerModel;
    // ステージ外枠のモデル
    std::vector<std::unique_ptr<DirectX::Model>>& stages;
    // ゴールのモデル
    DirectX::Model* goalModel;
    // 外界のモデル
    DirectX::Model* outsideWorldModel;
    // ---------- //

    //-----テクスチャ-----//
    // 板ポリゴンのテクスチャ
    const wchar_t* textureHandle;
    // タイトルロゴ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& titlelogo;
    // フェードインアウト
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& fadeInOutTexture;
    // スタートを促す
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& startTextTexture;
    // 数字
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& numbersTexture;
    // カメラモード時のテクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& cameramodeTexture;
    //ステージクリアのテクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& stageClearTexture;
    // リザルトシーンの背景テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& resultBackgroundTexture;
    // ステージセレクトの指示(右)テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& stageSelectRightTexture;
    // ステージセレクトの指示(左)テクスチャ
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>& stageSelectLeftTexture;
    //----------//

    //-----サウンド-----//
    // タイトルシーンのBGM
    DirectX::SoundEffect* titleBGM;
    // プレイシーンのBGM
    DirectX::SoundEffect* playBGM;
    // ジャンプの効果音
    DirectX::SoundEffect* jumpSound;
    // 選択の効果音
    DirectX::SoundEffect* selectSound;
    //----------//

    //セーブロード
    std::unique_ptr<Yokoyama::SaveLoad> saveLoad;
};

