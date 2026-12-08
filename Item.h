#pragma once
#include "kamataEngine.h"

using namespace KamataEngine;

// アイテムの種類
enum class ItemType {
	Normal, // ボムゲージが溜まるアイテム
	Heal,   // 体力が回復するアイテム
};

class Item {
public:
	void Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const Vector3& position, ItemType type = ItemType::Normal);

	bool Update(const Vector3& playerPos, float deltaTime);

	void Draw();

	bool IsAlive() const { return isAlive_; }

	const Vector3& GetPosition() const { return worldTransform_.translation_; }

	// 寿命が尽きたか
	bool IsExpired() const { return lifeTimer_ <= 0; }

	ItemType GetType() const { return type_; }

private:
	KamataEngine::WorldTransform worldTransform_;
	KamataEngine::Model* model_ = nullptr;
	KamataEngine::Camera* camera_ = nullptr;

	bool isAlive_ = true;
	bool isAttracting_ = false;

	// 吸い寄せ中の現在速度
	float speed_ = 0.0f;

	// 吸引範囲
	static inline const float kAttractRange = 8.0f;
	// 取得範囲
	static inline const float kPickupRange = 1.0f;
	// 加速度
	static inline const float kAcceleration = 30.0f;

	// 寿命(フレーム数)。60fps で 5 秒
	static inline const int kLifeTime = 60 * 5;
	// 消える直前に点滅する時間(2 秒)
	static inline const int kBlinkTime = 60 * 2;

	int lifeTimer_ = kLifeTime;

	ItemType type_ = ItemType::Normal;

	// 回復アイテムの上下の動き
	float baseY_ = 0.0f; // 浮いている高さの基準
	float bobTimer_ = 0.0f;
};
