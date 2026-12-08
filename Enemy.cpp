#include "Enemy.h"
#include "MyMath.h"
#include "Stage.h"
#include <cmath>

using namespace KamataEngine;

void Enemy::Initialize(KamataEngine::Model* model, KamataEngine::Camera* camera, const Vector3& position, EnemyType type) {

	model_ = model;
	camera_ = camera;
	type_ = type;

	// 種類ごとの能力
	float scale = 1.0f;
	switch (type) {
	case EnemyType::Fast:
		moveSpeed_ = kFastSpeed;
		break;
	case EnemyType::Tank:
		moveSpeed_ = kTankSpeed;
		hp_ = kTankHp;
		radius_ = kTankRadius;
		scale = kTankScale;
		yawOffset_ = kTankYawOffset;
		break;
	case EnemyType::Boss:
		moveSpeed_ = kBossSpeed;
		hp_ = kBossHp;
		radius_ = kBossRadius;
		scale = kBossScale;
		yawOffset_ = kBossYawOffset;
		break;
	default:
		moveSpeed_ = kNormalSpeed;
		break;
	}

	worldTransform_.Initialize();
	worldTransform_.translation_ = position;
	worldTransform_.scale_ = {scale, scale, scale};

	UpdateWorldTransform(worldTransform_);
}

void Enemy::Update(const Vector3& playerPos, const Stage& stage) {

	Vector3 dir;
	if (stage.GetFlowDirection(worldTransform_.translation_, &dir)) {
		// 壁をよけられるように、自分のいるマスのベクトルに沿って進む
		worldTransform_.translation_.x += dir.x * moveSpeed_;
		worldTransform_.translation_.z += dir.z * moveSpeed_;
		worldTransform_.rotation_.y = std::atan2(dir.x, dir.z) + yawOffset_;
	} else {
		// 道が分からないときは、プレイヤーへまっすぐ向かう
		float diffX = playerPos.x - worldTransform_.translation_.x;
		float diffZ = playerPos.z - worldTransform_.translation_.z;
		float length = std::sqrt(diffX * diffX + diffZ * diffZ);
		if (length > 0.0001f) {
			worldTransform_.translation_.x += diffX / length * moveSpeed_;
			worldTransform_.translation_.z += diffZ / length * moveSpeed_;
			worldTransform_.rotation_.y = std::atan2(diffX, diffZ) + yawOffset_;
		}
	}

	// 壁にめり込んだ分を押し戻す
	worldTransform_.translation_ = stage.ResolveCollision(worldTransform_.translation_, radius_);

	UpdateWorldTransform(worldTransform_);
}

void Enemy::RefreshTransform() { UpdateWorldTransform(worldTransform_); }

void Enemy::Draw() { model_->Draw(worldTransform_, *camera_); }