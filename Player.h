#pragma once
#include "KamataEngine.h"
#include <list>

using namespace KamataEngine;

class PlayerBullet;

class Stage;

class Player {

public:
	~Player();

	void Initialize(KamataEngine::Model* model, KamataEngine::Model* modelBullet, KamataEngine::Camera* camera, const Vector3& position);

	void Update();

	void Draw();

	const KamataEngine::WorldTransform& GetWorldTransform() const { return worldTransform_; }

	const Vector3& GetVelocity() const { return velocity_; }

	// 壁との衝突で押し戻された座標を反映する
	void SetPosition(const Vector3& position) { worldTransform_.translation_ = position; }

	void RefreshTransform();

	// 壁に触れた弾を消す
	void RemoveBulletsHitWall(const Stage& stage);

	void LookAt(const Vector3& target);

	// 体力を回復する(最大体力を超えない)
	void Heal(int amount);

	// 弾と敵の当たり判定用:敵の座標と半径を渡して、当たった弾を消す。当たったら true
	bool HitBullet(const Vector3& enemyPos, float enemyRadius);

	// 当たり判定の半径
	static inline const float kRadius = 0.8f;

	// ダメージを受ける。無敵中なら何もせず false を返す
	bool TakeDamage(int damage);

	// 残機がなくなったら死亡(HP が 0 になっても残機があれば復活する)
	bool IsDead() const { return lives_ <= 0; }

	int GetHp() const { return hp_; }

	int GetLives() const { return lives_; }

	static inline const int kMaxHp = 5;

	// 残機(HP が 0 になるたびに 1 減る。最初の 1 回も含めて 3 回やられたら終わり)
	static inline const int kMaxLives = 3;

private:
	// 弾を撃つ
	void Attack();

	// 次に撃てるまでの残りフレーム
	int fireTimer_ = 0;

	// 連射間隔(フレーム数)。60fps なので 8 なら 1 秒に約 7.5 発
	static inline const int kFireInterval = 8;

	KamataEngine::WorldTransform worldTransform_;

	KamataEngine::Model* model_ = nullptr;

	KamataEngine::Model* modelBullet_ = nullptr;

	KamataEngine::Camera* camera_ = nullptr;

	// 速度(1フレームあたりの移動量)
	Vector3 velocity_ = {};

	Vector3 aimDirection_ = {0.0f, 0.0f, 1.0f};

	std::list<PlayerBullet*> bullets_;

	// 移動速度
	static inline const float kMoveSpeed = 0.15f;

	static inline const float kBulletSpeed = 0.5f;

	// 体力
	int hp_ = kMaxHp;

	// 残機
	int lives_ = kMaxLives;

	// 無敵時間の残りフレーム
	int invincibleTimer_ = 0;

	// ダメージ後の無敵時間(60fps で 1 秒)
	static inline const int kInvincibleTime = 60;

	// 残機を失って復活したあとの無敵時間(60fps で 2 秒)
	static inline const int kRespawnInvincibleTime = 120;
};