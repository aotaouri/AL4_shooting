#include "Item.h"
#include "MyMath.h"
#include <cmath>

using namespace KamataEngine;

void Item::Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const Vector3& position, ItemType type) {

	model_ = model;
	camera_ = camera;
	type_ = type;

	// 回復アイテム(ハートのモデル)は、立方体より少し小さく見せる
	float scale = (type == ItemType::Heal) ? 1.2f : 1.0f;

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {scale, scale, scale};

	// 回復アイテムは立てたまま、少し浮かせる(立方体に隠れないように)
	baseY_ = position.y + ((type == ItemType::Heal) ? 0.5f : 0.0f);
	worldTransform_.translation_.y = baseY_;

	// 生成直後のフレームから正しい位置に描画されるようにする
	UpdateWorldTransform(worldTransform_);
}

bool Item::Update(const Vector3& playerPos, float deltaTime) {

	if (!isAlive_) {
		return false;
	}

	// 1. XZ平面の差分から距離を求める
	float diffX = playerPos.x - worldTransform_.translation_.x;
	float diffZ = playerPos.z - worldTransform_.translation_.z;
	float distance = std::sqrt(diffX * diffX + diffZ * diffZ);

	// 2. 吸引範囲に入ったら吸い寄せ開始(一度入ったら範囲外に出ても続ける)
	if (distance <= kAttractRange) {
		isAttracting_ = true;
	}

	// 寿命のカウントダウン(吸い寄せが始まったら消えない)
	if (!isAttracting_) {
		--lifeTimer_;
		if (lifeTimer_ <= 0) {
			return false; // 取得ではなく時間切れ。GameScene が IsExpired() で見て消す
		}
	}

	// 3. 取得範囲に入ったら消して true を返す
	if (distance <= kPickupRange) {
		isAlive_ = false;
		return true; // 取得完了(2D演出の発生へ)
	}

	// 4. 吸引中なら加速しながらプレイヤーへ近づく
	if (isAttracting_ && distance > 0.0f) {
		speed_ += kAcceleration * deltaTime;
		worldTransform_.translation_.x += (diffX / distance) * speed_ * deltaTime;
		worldTransform_.translation_.z += (diffZ / distance) * speed_ * deltaTime;
	}

	if (type_ == ItemType::Heal) {
		// 回復アイテム:ハートは正面を向けたまま、ふわふわ上下させる
		bobTimer_ += 0.08f;
		worldTransform_.translation_.y = baseY_ + std::sin(bobTimer_) * 0.25f;
	} else {
		// 通常のアイテム:見つけやすいように回転させる
		worldTransform_.rotation_.y += 0.05f;
	}

	UpdateWorldTransform(worldTransform_);
	return false;
}

void Item::Draw() {

	// 消える直前は 4 フレームごとに表示/非表示を切り替えて点滅させる
	bool blinking = !isAttracting_ && lifeTimer_ <= kBlinkTime;
	if (blinking && (lifeTimer_ / 4) % 2 == 0) {
		return;
	}

	model_->Draw(worldTransform_, *camera_);
}