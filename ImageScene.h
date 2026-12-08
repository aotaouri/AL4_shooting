#pragma once
#include "KamataEngine.h"
#include <string>

// 画像を 1 枚だけ全画面に表示して、決定入力で次へ進むシーン
// (タイトル・チュートリアル・ゲームクリア・ゲームオーバーで使い回す)
class ImageScene {
public:
	~ImageScene();

	// textureFile: Resources 内の画像、inputDelay: 入力を受け付けるまでのフレーム数
	void Initialize(const std::string& textureFile, int inputDelay = 20);

	// 決定入力(左クリックかスペースキー)があったら true
	bool Update();

	void Draw();

private:
	KamataEngine::Sprite* sprite_ = nullptr;
	int timer_ = 0;
	int inputDelay_ = 0;
};