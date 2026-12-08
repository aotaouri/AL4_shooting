#include "CameraController.h"
#include "Player.h"
#include <cmath>
#include <numbers>
#include <random>

using namespace KamataEngine;

// 線形補間
static float Lerp(float start, float end, float t) { return start + (end - start) * t; }

// 揺れ用の乱数
static std::mt19937 g_shakeEngine{std::random_device{}()};

void CameraController::Initialize() {

	camera_.Initialize();

	// X軸まわりに90°(π/2)回転させて真下を向ける
	camera_.rotation_ = {std::atan2(targetOffset_.y, -targetOffset_.z), 0.0f, 0.0f};
}

void CameraController::Reset() {
	const WorldTransform& targetWT = target_->GetWorldTransform();

	// 目標座標を求め、カメラを直接そこへ合わせる(飛んでくるのを防ぐ)
	destination_.x = targetWT.translation_.x + targetOffset_.x;
	destination_.y = targetWT.translation_.y + targetOffset_.y;
	destination_.z = targetWT.translation_.z + targetOffset_.z;

	shakeOffset_ = {};
	shakeTimer_ = 0;

	camera_.translation_ = destination_;

	camera_.UpdateMatrix();
}

void CameraController::Update() {
	const WorldTransform& targetWT = target_->GetWorldTransform();

	// 目標座標を求める
	destination_.x = targetWT.translation_.x + targetOffset_.x;
	destination_.y = targetWT.translation_.y + targetOffset_.y;
	destination_.z = targetWT.translation_.z + targetOffset_.z;

	// 前フレームの揺れを戻してから補間する(揺れが追従に混ざらないように)
	camera_.translation_.x -= shakeOffset_.x;
	camera_.translation_.y -= shakeOffset_.y;
	camera_.translation_.z -= shakeOffset_.z;
	shakeOffset_ = {};

	// 現在座標を目標座標へ補間
	camera_.translation_.x = Lerp(camera_.translation_.x, destination_.x, kInterpolationRate);
	camera_.translation_.y = Lerp(camera_.translation_.y, destination_.y, kInterpolationRate);
	camera_.translation_.z = Lerp(camera_.translation_.z, destination_.z, kInterpolationRate);

	// 揺れ:時間がたつほど弱くなる
	if (shakeTimer_ > 0) {
		float power = shakeStrength_ * static_cast<float>(shakeTimer_) / static_cast<float>(shakeDuration_);
		std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

		shakeOffset_.x = dist(g_shakeEngine) * power;
		shakeOffset_.y = dist(g_shakeEngine) * power * 0.5f; // 上下は半分の強さ
		shakeOffset_.z = dist(g_shakeEngine) * power;

		camera_.translation_.x += shakeOffset_.x;
		camera_.translation_.y += shakeOffset_.y;
		camera_.translation_.z += shakeOffset_.z;
		--shakeTimer_;
	}

	camera_.UpdateMatrix();
}

void CameraController::StartShake(float strength, int frames) {
	shakeStrength_ = strength;
	shakeDuration_ = frames;
	shakeTimer_ = frames;
}