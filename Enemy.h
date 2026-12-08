#pragma once
#include "KamataEngine.h"

using namespace KamataEngine;

class Stage;

// 敵の種類
enum class EnemyType {
	Normal, // 通常
	Fast,   // 素早い
	Tank,   // 体力が多い
	Boss,   // ボス
};

class Enemy {

public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const Vector3& position, EnemyType type = EnemyType::Normal);

	// プレイヤーの座標を受け取って更新する
	void Update(const Vector3& playerPos, const Stage& stage);

	void Draw();

	const Vector3& GetPosition() const { return worldTransform_.translation_; }

	// 座標を外から動かす(押し合いの反映用)
	void SetPosition(const Vector3& position) { worldTransform_.translation_ = position; }

	// 座標を変えたあとに行列を更新する
	void RefreshTransform();

	// 当たり判定の半径(GameScene から参照する)
	static inline const float kRadius = 0.8f;

	EnemyType GetType() const { return type_; }

	// ダメージを与える。体力が 0 以下になったら true(倒れた)
	bool TakeDamage(int damage) {
		hp_ -= damage;
		return hp_ <= 0;
	}

	int GetHp() const { return hp_; }

	// 当たり判定の半径(種類によって変わる)
	float GetRadius() const { return radius_; }

	// ボスの体力(体力バーの割合を求めるために GameScene からも使う)
	static inline const int kBossHp = 500;

	// ボムが効かない敵か(タンクとボス)
	bool IsBombProof() const { return type_ == EnemyType::Tank || type_ == EnemyType::Boss; }

	// ボムの当たり判定(1回のボムで同じ敵に何度も当たらないための印)
	bool HasBombHit() const { return bombHit_; }
	void SetBombHit(bool hit) { bombHit_ = hit; }

private:
	KamataEngine::WorldTransform worldTransform_;

	KamataEngine::Model* model_ = nullptr;

	KamataEngine::Camera* camera_ = nullptr;

	// 移動速度(種類ごとに決まる)
	static inline const float kNormalSpeed = 0.08f;
	static inline const float kFastSpeed = 0.15f; // プレイヤー(0.2)よりは遅くしてある
	float moveSpeed_ = kNormalSpeed;

	EnemyType type_ = EnemyType::Normal;

	static inline const float kTankSpeed = 0.05f; // 遅い
	static inline const int kTankHp = 5;
	static inline const float kTankScale = 1.5f;
	static inline const float kTankRadius = 1.2f; // 大きさ(1.5倍)に合わせる
	// タンクのモデルは正面が +X 向きなので、進行方向(+Z 基準)に合わせて回す。逆を向くなら +π/2 にする
	static inline const float kTankYawOffset = -3.14159265f / 2.0f;

	static inline const float kBossSpeed = 0.04f;
	static inline const float kBossScale = 1.5f;
	static inline const float kBossRadius = 1.3f; // 大きさ(3倍)に合わせる
	// ボスのモデルは正面(目のある面)が -X 向きなので、進行方向(+Z 基準)に合わせて回す。逆を向くなら -π/2 にする
	static inline const float kBossYawOffset = -3.14159265f / 2.0f;

	int hp_ = 1;
	float radius_ = kRadius;
	float yawOffset_ = 0.0f; // モデルの正面の向きを補正する角度(ラジアン)

	bool bombHit_ = false;
};