#include "GameScene.h"
#include "ImageScene.h"
#include "KamataEngine.h"
#include "SceneType.h"
#include <Windows.h>

using namespace KamataEngine;

namespace {
SceneType g_scene = SceneType::Title;
ImageScene* g_imageScene = nullptr;
GameScene* g_gameScene = nullptr;

// ---- 音量(0.0〜1.0)----
const float kVolumeBgm = 0.1f;
const float kVolumeSeChange = 0.4f;

// ---- BGM ----
uint32_t g_bgmTitle = 0;
uint32_t g_bgmGame = 0;
uint32_t g_bgmBoss = 0;
uint32_t g_bgmClear = 0;
uint32_t g_bgmOver = 0;

uint32_t g_bgmPlaying = 0;
uint32_t g_bgmVoice = 0;
bool g_hasBgm = false;

// ---- SE ----
uint32_t g_seChange = 0; // シーン切り替えの効果音
uint32_t g_seClear = 0;  // ゲームクリアの効果音
uint32_t g_seOver = 0;   // ゲームオーバーの効果音

// BGM を切り替える
void PlayBgm(uint32_t sound, bool loop, float volume = kVolumeBgm) {
	Audio* audio = Audio::GetInstance();
	if (g_hasBgm && g_bgmPlaying == sound && loop) {
		return;
	}
	if (g_hasBgm) {
		audio->StopWave(g_bgmVoice);
	}
	g_bgmVoice = audio->PlayWave(sound, loop, volume);
	g_bgmPlaying = sound;
	g_hasBgm = true;
}

// 今のシーンを片付けて、次のシーンを作る(元のまま)
void ChangeScene(SceneType next) {
	delete g_imageScene;
	g_imageScene = nullptr;
	delete g_gameScene;
	g_gameScene = nullptr;

	g_scene = next;

	switch (next) {
	case SceneType::Title:
		g_imageScene = new ImageScene();
		g_imageScene->Initialize("title.png");
		PlayBgm(g_bgmTitle, true);
		break;
	case SceneType::Tutorial:
		g_imageScene = new ImageScene();
		g_imageScene->Initialize("tutorial.png");
		PlayBgm(g_bgmTitle, true);
		break;
	case SceneType::Game:
		g_gameScene = new GameScene();
		g_gameScene->Initialize();
		PlayBgm(g_bgmGame, true);
		break;
	case SceneType::Clear:
		g_imageScene = new ImageScene();
		g_imageScene->Initialize("gameclear.png", 60);
		PlayBgm(g_bgmClear, false);
		Audio::GetInstance()->PlayWave(g_seClear, false, 0.6f);
		break;
	case SceneType::Over:
		g_imageScene = new ImageScene();
		g_imageScene->Initialize("gameover.png", 60);
		PlayBgm(g_bgmOver, false);
		Audio::GetInstance()->PlayWave(g_seOver, false, 0.6f);
		break;
	}
}

// ---- フェード(ChangeScene より後ろに置く) ----
enum class FadeState { None, FadeOut, FadeIn };

FadeState g_fadeState = FadeState::None;
float g_fadeAlpha = 0.0f;
SceneType g_nextScene = SceneType::Title;
Sprite* g_fadeSprite = nullptr;
const float kFadeSpeed = 1.0f / 30.0f;

void RequestChangeScene(SceneType next) {
	if (g_fadeState != FadeState::None) {
		return;
	}
	g_nextScene = next;
	g_fadeState = FadeState::FadeOut;

	// クリア・ゲームオーバーへ行くときは効果音を鳴らさない
	if (next != SceneType::Clear && next != SceneType::Over) {
		Audio::GetInstance()->PlayWave(g_seChange, false, kVolumeSeChange);
	}
}
void UpdateFade() {
	switch (g_fadeState) {
	case FadeState::FadeOut:
		g_fadeAlpha += kFadeSpeed;
		if (g_fadeAlpha >= 1.0f) {
			g_fadeAlpha = 1.0f;
			ChangeScene(g_nextScene);
			g_fadeState = FadeState::FadeIn;
		}
		break;
	case FadeState::FadeIn:
		g_fadeAlpha -= kFadeSpeed;
		if (g_fadeAlpha <= 0.0f) {
			g_fadeAlpha = 0.0f;
			g_fadeState = FadeState::None;
		}
		break;
	case FadeState::None:
		break;
	}
	g_fadeSprite->SetColor({0.0f, 0.0f, 0.0f, g_fadeAlpha});
}
} // namespace

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {
	// エンジンの初期化
	KamataEngine::Initialize(L"LE2C_01_アオタオウリ_パルスブレイカー");

	// DirectionXCommonインスタンスの取得
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	// BGM の読み込み(最初のシーンを作る前に行う)
	Audio* audio = Audio::GetInstance();
	g_bgmTitle = audio->LoadWave("BGM/TITLE.mp3");
	g_bgmGame = audio->LoadWave("BGM/GAME.mp3");
	g_bgmBoss = audio->LoadWave("BGM/BOSS.mp3");
	g_bgmClear = audio->LoadWave("BGM/WIN.mp3");
	g_bgmOver = audio->LoadWave("BGM/LOSE.mp3");

	// SE の読み込み
	g_seChange = audio->LoadWave("SE/sceneSE.mp3");
	g_seClear = audio->LoadWave("SE/clear.mp3");
	g_seOver = audio->LoadWave("SE/gameover.mp3");

	// フェード用スプライト(1 回だけ作る)
	uint32_t fadeTex = TextureManager::Load("white1x1.png");
	g_fadeSprite = Sprite::Create(fadeTex, {0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 1.0f});
	g_fadeSprite->SetSize({(float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight});

	// 最初のシーン(起動時はフェードインから始める)
	ChangeScene(SceneType::Title);
	g_fadeAlpha = 1.0f;
	g_fadeState = FadeState::FadeIn;

	// メインループ
	while (true) {

		// エンジンの更新
		if (KamataEngine::Update()) {
			break;
		}

		//------------
		// 更新
		//------------

		// フェードアウト中はシーンを更新しない(入力や判定を止める)
		if (g_fadeState != FadeState::FadeOut) {
			switch (g_scene) {
			case SceneType::Title:
				if (g_imageScene->Update()) {
					RequestChangeScene(SceneType::Tutorial);
				}
				break;
			case SceneType::Tutorial:
				if (g_imageScene->Update()) {
					RequestChangeScene(SceneType::Game);
				}
				break;
			case SceneType::Game:
				g_gameScene->Update();
				if (g_gameScene->IsReturnToTitle()) {
					RequestChangeScene(SceneType::Title);
				} else if (g_gameScene->IsCleared()) {
					RequestChangeScene(SceneType::Clear);
				} else if (g_gameScene->IsGameOver()) {
					RequestChangeScene(SceneType::Over);
				} else {
					PlayBgm(g_gameScene->IsBossBattle() ? g_bgmBoss : g_bgmGame, true);
				}
				break;
			case SceneType::Clear:
				if (g_imageScene->Update()) {
					RequestChangeScene(SceneType::Title);
				}
				break;
			case SceneType::Over:
				if (Input::GetInstance()->TriggerKey(DIK_R)) {
					// R キー:ゲームを最初からやり直す
					RequestChangeScene(SceneType::Game);
				} else if (g_imageScene->Update()) {
					// これまで通りの操作:タイトルへ戻る
					RequestChangeScene(SceneType::Title);
				}
				break;
			}
		}

		UpdateFade();

		//------------
		// 描画
		//------------

		// 描画開始
		dxCommon->PreDraw();

		if (g_scene == SceneType::Game) {
			g_gameScene->Draw();
		} else {
			g_imageScene->Draw();
		}

		// フェード(一番手前に描く)
		if (g_fadeAlpha > 0.0f) {
			Sprite::PreDraw(dxCommon->GetCommandList());
			g_fadeSprite->Draw();
			Sprite::PostDraw();
		}

		// 描画終了
		dxCommon->PostDraw();
	}

	// 後片付け
	delete g_fadeSprite;
	delete g_imageScene;
	delete g_gameScene;

	// エンジンの終了処理
	KamataEngine::Finalize();
	return 0;
}