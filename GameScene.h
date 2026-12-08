#pragma once
#include "Item.h"
#include "KamataEngine.h"
#include "Player.h"
#include <list>
#include <optional>
#include <random>

using namespace KamataEngine;

class Player;
class Enemy;
class CameraController;
class Item;
class Stage;

// 2D演出用スプライト
struct ScoreSprite {
	Vector2 pos;
	bool isActive = true;
};

class GameScene {
public:
	~GameScene();

	void Initialize();

	void Update();

	void Draw();

	// ボスを倒して、ゲームクリアになったか
	bool IsCleared() const { return isCleared_; }

	// HP が 0 になって、ゲームオーバーになったか
	bool IsGameOver() const { return isGameOver_; }

	// ボス戦の最中か(BGM の切り替え用)
	bool IsBossBattle() const { return bossActive_ || bossDefeated_; }

	// ポーズ中か
	bool IsPaused() const { return isPaused_; }

	// ポーズ中に「タイトルへ戻る」が選ばれたか
	bool IsReturnToTitle() const { return returnToTitle_; }

private:
	// 敵をスポーンさせる
	void SpawnEnemy(const Matrix4x4& viewProjection);

	void SpawnItem(const Vector3& position, ItemType type = ItemType::Normal);

	// 破片を飛び散らせる
	void SpawnBurst(const Vector3& position);

	// スコアスプライトの更新(届いたらスコア加算)
	void UpdateScoreSprite(ScoreSprite& sprite);

	// 敵同士の重なりを解消する
	void SeparateEnemies();

	// ボスを出現させる(出現位置が見つからなければ false)
	bool SpawnBoss(const Matrix4x4& viewProjection);

	// ボスの弾をプレイヤーに向けて撃つ(enraged が true なら弾が増える)
	void SpawnBossBullets(const Vector3& from, const Vector3& target, bool enraged);

	// 画面外のスポーン位置を探す
	std::optional<Vector3> FindSpawnPosition(const Vector3& playerPosition, const Matrix4x4& viewProjection);

	// 3Dモデル
	KamataEngine::Model* modelPlayer_ = nullptr;

	// 弾のモデル
	KamataEngine::Model* modelBullet_ = nullptr;
	// 敵
	KamataEngine::Model* modelEnemy_ = nullptr;
	std::list<Enemy*> enemies_;

	// 素早い敵
	KamataEngine::Model* modelEnemyFast_ = nullptr;
	static inline const float kFastEnemyRate = 0.2f; // 出現する敵のうち、素早い敵の割合

	// 体力が多い敵
	KamataEngine::Model* modelEnemyTank_ = nullptr;
	static inline const float kTankEnemyRate = 0.1f; // 出現する敵のうち、体力が多い敵の割合

	// ボス
	KamataEngine::Model* modelEnemyBoss_ = nullptr;
	KamataEngine::Sprite* spriteBossHp_ = nullptr; // 体力バー
	bool bossActive_ = false;                      // ボスが出現中か
	int killCount_ = 0;                            // 倒した敵の数(ボスの出現用)
	static inline const int kBossKillCount = 30;   // これだけ倒すとボスが出る

	// ボスの居場所の表示
	KamataEngine::Sprite* spriteBossArrow_ = nullptr; // 画面外のボスを指す矢印
	bool bossOffscreen_ = false;                      // ボスが画面の外にいるか
	Vector2 bossArrowPos_ = {};                       // 矢印の位置(画面の縁)
	float bossArrowAngle_ = 0.0f;                     // 矢印の向き
	float bossArrowPulse_ = 0.0f;                     // 矢印の脈打ち用

	// アイテム
	KamataEngine::Model* modelItem_ = nullptr;
	std::list<Item*> items_;

	KamataEngine::Model* modelItemHeal_ = nullptr;

	// ボム
	int bombCharge_ = 0;                              // 溜まっているアイテム数
	static inline const int kBombCost = 10;           // 発動に必要なアイテム数
	KamataEngine::Sprite* spriteBombGauge_ = nullptr; // ゲージ
	KamataEngine::Model* modelBomb_ = nullptr;        // 満タンで出る爆弾アイコン
	KamataEngine::WorldTransform bombTransform_;
	static inline const int kBombBossDamage = 50; // ボムがボスに与えるダメージ(体力 150 なら 10%)

	KamataEngine::Model* modelWall_ = nullptr;
	Stage* stage_ = nullptr;

	KamataEngine::Model* modelFloor_ = nullptr;

	// 2D演出
	KamataEngine::Sprite* spriteScoreIcon_ = nullptr;
	std::list<ScoreSprite> scoreSprites_;

	// 破片(ボムで倒した敵から飛び散る)
	struct Particle {
		KamataEngine::WorldTransform wt;
		Vector3 vel = {};
		int life = 0;
	};

	// ボスの弾
	struct EnemyBullet {
		KamataEngine::WorldTransform wt;
		Vector3 vel = {};
		int life = 0;
	};

	KamataEngine::Model* modelBossBullet_ = nullptr; // ボスの弾のモデル

	std::list<EnemyBullet> enemyBullets_;
	int bossShotTimer_ = 0;                              // 次の攻撃までのカウンタ
	static inline const int kBossShotInterval = 90;      // 攻撃の間隔(60fps で 1.5 秒)
	static inline const float kEnemyBulletSpeed = 0.25f; // 弾の速さ
	static inline const int kEnemyBulletLife = 120;      // 弾の寿命(3 秒)
	static inline const float kEnemyBulletRadius = 0.7f; // 弾の当たり判定の半径-0

	// ボム演出
	uint32_t seHeal_ = 0;                             // 回復アイテム取得の効果音
	uint32_t seDamage_ = 0;                           // 被ダメージの効果音
	uint32_t seBomb_ = 0;                             // ボム発動の効果音
	bool bombActive_ = false;                         // 衝撃波が広がっている最中か
	float bombRadius_ = 0.0f;                         // 衝撃波の現在の半径
	Vector3 bombOrigin_ = {};                         // 衝撃波の中心
	float bombFlash_ = 0.0f;                          // 画面フラッシュの強さ(0〜1)
	static inline const float kBombWaveSpeed = 1.2f;  // 1フレームで広がる量
	static inline const float kBombMaxRadius = 40.0f; // ここまで広がったら終了

	// 効果音の音量(0.0〜1.0)
	static inline const float kVolumeSeBomb = 0.5f;
	static inline const float kVolumeSeDamage = 0.5f;
	static inline const float kVolumeSeHeal = 0.5f;

	static inline const int kRingCount = 32; // 輪を作る立方体の数
	KamataEngine::WorldTransform ringTransforms_[kRingCount];

	std::list<Particle> particles_;
	static inline const int kParticleLife = 30;

	KamataEngine::Sprite* spriteFlash_ = nullptr; // フラッシュ用(画面全体)

	// スコア UI の座標
	Vector2 scoreUiPos_ = {60.0f, 40.0f};
	int score_ = 0;

	// HP 表示用モデル
	KamataEngine::Model* modelHp_ = nullptr;
	KamataEngine::Camera hudCamera_;
	KamataEngine::WorldTransform hpTransforms_[Player::kMaxHp];

	// 残機の表示用(自キャラのモデルを小さく並べる)
	KamataEngine::WorldTransform livesTransforms_[Player::kMaxLives];

	// カメラ(所有者は CameraController)
	KamataEngine::Camera* camera_ = nullptr;
	// 自キャラ
	Player* player_ = nullptr;
	// カメラコントローラ
	CameraController* cameraController_ = nullptr;

	// 乱数エンジン
	std::mt19937 randomEngine_;
	// スポーンまでのカウンタ
	int spawnTimer_ = 0;
	// スポーン間隔
	static inline const int kSpawnInterval = 40;
	// 同時に存在できる敵の最大数
	static inline const size_t kMaxEnemies = 40;

	// 取得した数(2D演出やスコアに使う想定)
	int collectedCount_ = 0;

	// 1フレームの時間(60fps固定)
	static inline const float kDeltaTime = 1.0f / 60.0f;
	static inline const float kLerpRate = 0.12f;
	static inline const float kArriveRange = 8.0f;
	static inline const int kItemScore = 100;

	// ボムゲージの位置と大きさ(ピクセル)
	static inline const float kGaugeX = 115.0f;
	static inline const float kGaugeY = 110.0f;
	static inline const float kGaugeWidth = 160.0f;
	static inline const float kGaugeHeight = 12.0f;

	// かけら(アイテム取得時の2D演出)の大きさ
	static inline const float kFragmentSize = 16.0f;

	// 回復アイテムの出る確率(ボス以外の敵を倒したとき、HP が減っているときだけ)
	static inline const float kHealRatePerLostHp = 0.02f;  // 減った HP 1 つにつきの確率
	static inline const float kHealTankMultiplier = 3.0f; // タンクは、この倍率で出やすい

	// ゲームの終了
	bool bossDefeated_ = false;
	bool isCleared_ = false;
	bool isGameOver_ = false;
	int endTimer_ = 0;
	static inline const int kEndDelay = 90; // 終わってから画面が切り替わるまで(1.5 秒)

	// ポーズ
	bool isPaused_ = false;

	KamataEngine::Sprite* spritePause_ = nullptr; // ポーズ画面の案内

	KamataEngine::Sprite* spritePauseHint_ = nullptr; // 右上の「p ポーズ」の案内

	bool returnToTitle_ = false;
};