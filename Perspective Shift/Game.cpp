//
// Game.cpp
//

#include "pch.h"
#include "Game.h"

//シーン
#include"Scene/TitleScene/TitleScene.h"
#include"Scene/StageSelectScene/StageSelectScene.h"
#include"Scene/PlayScene/PlayScene.h"
#include"Scene/ResultScene/ResultScene.h"

//imgui
#include"imgui/imgui.h"
#include"imgui/imgui_impl_win32.h"
#include"imgui/imgui_impl_dx11.h"

extern void ExitGame() noexcept;

using namespace DirectX;

using Microsoft::WRL::ComPtr;

Game::Game() noexcept(false)
    : m_keyboardTracker{}
    , m_mouseTracker{}
    , m_states{}
    , m_debugRenderer{}
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    // TODO: Provide parameters for swapchain format, depth/stencil format, and backbuffer count.
    //   Add DX::DeviceResources::c_AllowTearing to opt-in to variable rate displays.
    //   Add DX::DeviceResources::c_EnableHDR for HDR10 display.
    m_deviceResources->RegisterDeviceNotify(this);
}

Game::~Game()
{
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
}

// Initialize the Direct3D resources required to run.
void Game::Initialize(HWND window, int width, int height)
{
    m_deviceResources->SetWindow(window, width, height);

    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // TODO: Change the timer settings if you want something other than the default variable timestep mode.
    // e.g. for 60 FPS fixed timestep update logic, call:
    /*
    m_timer.SetFixedTimeStep(true);
    m_timer.SetTargetElapsedSeconds(1.0 / 60);
    */

    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    //-----imguiの初期化-----//
    IMGUI_CHECKVERSION();

    //コンテキストの作成
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    //Win32用の初期化
    ImGui_ImplWin32_Init(window);

    //DirectX11用の初期化
    ImGui_ImplDX11_Init(device, context);

    //フォントの設定
    io.Fonts->AddFontFromFileTTF
    (
        "C:/Windows/Fonts/meiryo.ttc",
        IMGUI_FONTSIZE,
        nullptr,
        io.Fonts->GetGlyphRangesJapanese()
    );

    //----------//

    // エフェクトを作成する工場
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models"); // <- ddsのフォルダ

    //プロゼクション行列の設定
    m_projection = CreateProjectionMatrix();

    //スプライトバッチの作成
    m_spriteBatch = std::make_unique<DirectX::SpriteBatch>(context);

    //オーディオエンジンの作成
    m_audioEngine = std::make_unique<AudioEngine>();
    //マスター音量の調節
    m_audioEngine->SetMasterVolume(SOUND_VOLUME);

    // ----- モデルの読み込み ----- //
    m_mOutsideWorld   = Model::CreateFromCMO(device, L"Resources/Models/OutsideWorld.cmo", fx);
    m_mPlayer         = Model::CreateFromCMO(device, L"Resources/Models/Player.cmo", fx);
    m_mGoal           = Model::CreateFromCMO(device, L"Resources/Models/Goal.cmo", fx);
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage0.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage1.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage2.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage3.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage4.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage5.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage6.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage7.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage8.cmo", fx));
    m_mStages.push_back(Model::CreateFromCMO(device, L"Resources/Models/Stage9.cmo", fx));
    // ---------- //

    //-----テクスチャのハンドル設定-----//
    //板ポリゴンのテクスチャの読み込み
    m_textureHandle = L"Resources/Textures/Cube.dds";
    // タイトルロゴのテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/Title.dds", nullptr, m_titlelogo.ReleaseAndGetAddressOf()));
    //フェードインアウトのテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/FadeInOut.dds", nullptr, m_fadeInOutTexture.ReleaseAndGetAddressOf()));
    //スタートを促すテキストのテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/StartText.dds", nullptr, m_startTextTexture.ReleaseAndGetAddressOf()));
    //数字のテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/Numbers.dds", nullptr, m_numbersTexture.ReleaseAndGetAddressOf()));
    //カメラモード時のテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/Cameramode.dds", nullptr, m_cameramodeTexture.ReleaseAndGetAddressOf()));
    // ステージクリアのテクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/StageClear.dds", nullptr, m_stageClearTexture.ReleaseAndGetAddressOf()));
    // リザルトシーンの背景テクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/ResultBackground.dds", nullptr, m_resultBackgroundTexture.ReleaseAndGetAddressOf()));
    // ステージセレクトの指示(右)テクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/StageSelectRight.dds", nullptr, m_stageSelectRightTexture.ReleaseAndGetAddressOf()));
    // ステージセレクトの指示(左)テクスチャの読み込み
    DX::ThrowIfFailed(CreateDDSTextureFromFile(device, L"Resources/Textures/StageSelectLeft.dds", nullptr, m_stageSelectLeftTexture.ReleaseAndGetAddressOf()));
    //----------//

    //-----サウンドハンドル-----//
    m_titleBGM = std::make_unique<SoundEffect>(m_audioEngine.get(), L"Resources/Sounds/TitleBGM.wav");
    m_palyBGM = std::make_unique<SoundEffect>(m_audioEngine.get(), L"Resources/Sounds/PlayBGM.wav");
    m_jumpSound = std::make_unique<SoundEffect>(m_audioEngine.get(), L"Resources/Sounds/JumpSound.wav");
    m_selectSound = std::make_unique<SoundEffect>(m_audioEngine.get(), L"Resources/Sounds/SelectSound.wav");
    //----------//

    //-----セーブロードクラス-----//
    m_saveLoad = std::make_unique<Yokoyama::SaveLoad>();
    //----------//

    //シーンの登録
    m_sceneManager.RegisterScene<TitleScene>(SceneId::Title);
    m_sceneManager.RegisterScene<StageSelectScene>(SceneId::StageSelect);
    m_sceneManager.RegisterScene<PlayScene>(SceneId::Play);
    m_sceneManager.RegisterScene<ResultScene>(SceneId::Result);

    //ゲームコンテキストの設定
    m_gameContext.emplace
    (
        m_timer,                    // <- StepTimer
        *m_deviceResources,         // <- DeviceResources
        m_keyboardTracker,          // <- KeyboardTracker
        m_mouseTracker,             // <- MouseTracker
        *m_states,                  // <- CommonStates
        *m_debugRenderer,           // <- DebugRenderer 
        m_projection,               // <- プロゼクション行列
        *m_spriteBatch,             // <- スプライトバッチ
        NEAR_CLIP,                  // <- ニアクリップ
        FAR_CLIP,                   // <- ファークリップ
        0,                          // <- 選択しているステージ
        false,                      // <- デバッグモード
        m_mPlayer.get(),            // <- プレイヤーのモデル
        m_mStages,                  // <- ステージ外枠のモデル
        m_mGoal.get(),              // <- ゴールのモデル
        m_mOutsideWorld.get(),      // <- 外界のモデル
        m_textureHandle.c_str(),    // <- 板ポリゴンのテクスチャハンドル
        m_titlelogo,                // <- タイトルロゴのテクスチャ
        m_fadeInOutTexture,         // <- フェードインアウトのテクスチャ
        m_startTextTexture,         // <- スタートを促すテキストのテクスチャ
        m_numbersTexture,           // <- 数字のテクスチャ
        m_cameramodeTexture,        // <- カメラモード時のテクスチャ
        m_stageClearTexture,        // <- ステージクリアのテクスチャ
        m_resultBackgroundTexture,  // <- リザルトシーンの背景テクスチャ
        m_stageSelectRightTexture,  // <- ステージセレクトの指示(右)テクスチャ
        m_stageSelectLeftTexture,   // <- ステージセレクトの指示(左)テクスチャ
        m_titleBGM.get(),           // <- タイトルシーンのBGM
        m_palyBGM.get(),            // <- プレイシーンのBGM
        m_jumpSound.get(),          // <- ジャンプの効果音
        m_selectSound.get(),        // <- 選択の効果音
        std::move(m_saveLoad)       // <- セーブロードクラス
    );

    //起動シーンの設定
    m_sceneManager.SetFirstScene(SceneId::Title, *m_gameContext);
}

#pragma region Frame Update
// Executes the basic game loop.
void Game::Tick()
{
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    m_timer.Tick([&]()
    {
        Update(m_timer);
    });

    Render();
}

// Updates the world.
void Game::Update(DX::StepTimer const& timer)
{

    float elapsedTime = float(timer.GetElapsedSeconds());

    // TODO: Add your game logic here.
    elapsedTime;

    // 非表示 + 相対モード
    if(!m_gameContext->isDebugMode) Mouse::Get().SetMode(Mouse::MODE_RELATIVE);

    // 再表示 + 絶対座標モード
    else Mouse::Get().SetMode(Mouse::MODE_ABSOLUTE);

    // キーボードトラッカーの更新
    auto keyboard = Keyboard::Get().GetState();
    m_keyboardTracker.Update(keyboard);

    // マウスの更新
    auto mouse = Mouse::Get().GetState();
    m_mouseTracker.Update(mouse);

    //オーディオエンジンの更新
    if (!m_audioEngine->Update())
    {
        // オーディオデバイスが切断された場合の処理
        // （例：ヘッドホンが抜かれた）
        if (m_audioEngine->IsCriticalError())
        {
            // 致命的なエラー → 再作成など
        }
    }



    //シーンの更新
    m_sceneManager.Update(*m_gameContext);

}
#pragma endregion

#pragma region Frame Render
// Draws the scene.
void Game::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }

    Clear();

    m_deviceResources->PIXBeginEvent(L"Render");
    auto context = m_deviceResources->GetD3DDeviceContext();

    // TODO: Add your rendering code here.
    context;

    //背景色を黒に設定
    context->ClearRenderTargetView(m_deviceResources->GetRenderTargetView(), Colors::Black);

    // デバッグ関連の文字列などを描画
    m_debugRenderer->Render(context, m_states.get());

    //シーンの描画
    m_sceneManager.Render(*m_gameContext);

    m_deviceResources->PIXEndEvent();

    //imguiの描画
    ImGui::Render();
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

    // Show the new frame.
    m_deviceResources->Present();
}

// Helper method to clear the back buffers.
void Game::Clear()
{
    m_deviceResources->PIXBeginEvent(L"Clear");

    // Clear the views.
    auto context = m_deviceResources->GetD3DDeviceContext();
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::CornflowerBlue);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // Set the viewport.
    const auto viewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &viewport);

    m_deviceResources->PIXEndEvent();
}
#pragma endregion

#pragma region Message Handlers
// Message handlers
void Game::OnActivated()
{
    // TODO: Game is becoming active window.
}

void Game::OnDeactivated()
{
    // TODO: Game is becoming background window.
}

void Game::OnSuspending()
{
    // TODO: Game is being power-suspended (or minimized).
}

void Game::OnResuming()
{
    m_timer.ResetElapsedTime();

    // TODO: Game is being power-resumed (or returning from minimize).
}

void Game::OnWindowMoved()
{
    const auto r = m_deviceResources->GetOutputSize();
    m_deviceResources->WindowSizeChanged(r.right, r.bottom);
}

void Game::OnDisplayChange()
{
    m_deviceResources->UpdateColorSpace();
}

void Game::OnWindowSizeChanged(int width, int height)
{
    if (!m_deviceResources->WindowSizeChanged(width, height))
        return;

    CreateWindowSizeDependentResources();

    // TODO: Game window is being resized.
}

// Properties
void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    // TODO: Change to desired default window size (note minimum size is 320x200).
    width = static_cast<int>(Yokoyama::Screen::WIDTH);
    height = static_cast<int>(Yokoyama::Screen::HEIGHT);
}
#pragma endregion

#pragma region Direct3D Resources
// These are the resources that depend on the device.
void Game::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    // TODO: Initialize device dependent objects here (independent of window size).
    
    // デバッグ用の描画セットの作成
    m_debugRenderer = std::make_unique<Imase::DebugRenderer>(device, context, L"Resources/Font/SegoeUI_18.spritefont");

    // コモンステートの作成
    m_states = std::make_unique<CommonStates>(device);
}

// Allocate all memory resources that change on a window SizeChanged event.
void Game::CreateWindowSizeDependentResources()
{
    // TODO: Initialize windows-size dependent objects here.
    if (!m_gameContext)
    {
        return;
    }
    m_sceneManager.OnWindowSizeChanged(*m_gameContext);
}

DirectX::SimpleMath::Matrix Game::CreateProjectionMatrix()
{
    SimpleMath::Matrix m;

    // 画面のサイズを取得する
    RECT rect = m_deviceResources->GetOutputSize();

    // プロジェクション行列を作成
    m = SimpleMath::Matrix::CreatePerspectiveFieldOfView(
        XMConvertToRadians(45.0f),                                        // 画角
        static_cast<float>(rect.right) / static_cast<float>(rect.bottom), // アスペクト比
        NEAR_CLIP,
        FAR_CLIP
    );

    return m;
}

void Game::OnDeviceLost()
{
    // TODO: Add Direct3D resource cleanup here.
    m_sceneManager.OnDeviceLost(*m_gameContext);
}

void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();

    CreateWindowSizeDependentResources();

    m_sceneManager.OnDeviceRestored(*m_gameContext);
}
#pragma endregion
