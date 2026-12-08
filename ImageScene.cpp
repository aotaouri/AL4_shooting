#include "ImageScene.h"

using namespace KamataEngine;

ImageScene::~ImageScene() { delete sprite_; }

void ImageScene::Initialize(const std::string& textureFile, int inputDelay) {

	uint32_t textureHandle = TextureManager::Load(textureFile);
	sprite_ = Sprite::Create(textureHandle, {0.0f, 0.0f});
	sprite_->SetSize({(float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight});

	inputDelay_ = inputDelay;
}

bool ImageScene::Update() {

	// 切り替わった直後は、前のシーンのクリックで飛ばされないよう、少し待つ
	if (timer_ < inputDelay_) {
		++timer_;
		return false;
	}

	Input* input = Input::GetInstance();
	return input->TriggerKey(DIK_SPACE) || input->IsTriggerMouse(0);
}

void ImageScene::Draw() {
	Sprite::PreDraw(DirectXCommon::GetInstance()->GetCommandList());
	sprite_->Draw();
	Sprite::PostDraw();
}