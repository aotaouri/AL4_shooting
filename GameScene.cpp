#include "GameScene.h"
#include "CameraController.h"
#include "Enemy.h"
#include "Item.h"
#include "MyMath.h"
#include "Player.h"
#include "Stage.h"
#include <algorithm>
#include <cmath>

using namespace KamataEngine;

void GameScene::Initialize() {

	// 回復アイテムを取ったときの効果音
	seHeal_ = Audio::GetInstance()->LoadWave("SE/life.mp3");

	// ボム発動の効果音
	seBomb_ = Audio::GetInstance()->LoadWave("SE/sukile.mp3");

	// プレイヤーがダメージを受けたときの効果音
	seDamage_ = Audio::GetInstance()->LoadWave("SE/damage.mp3");

	// 乱数エンジンの初期化(1回だけ)
	std::random_device seedGen;
	randomEngine_.seed(seedGen());

	// 3Dモデルの生成
	modelPlayer_ = KamataEngine::Model::CreateFromOBJ("player", true);

	// プレイヤーの弾
	modelBullet_ = KamataEngine::Model::CreateFromOBJ("Bullet", true);

	// 敵
	modelEnemy_ = KamataEngine::Model::CreateFromOBJ("enemy", true);

	// 素早い敵
	modelEnemyFast_ = KamataEngine::Model::CreateFromOBJ("enemyFast", true);

	// 体力の多い敵
	modelEnemyTank_ = KamataEngine::Model::CreateFromOBJ("tankuEnemy", true);

	// ボス
	modelEnemyBoss_ = KamataEngine::Model::CreateFromOBJ("boss", true);

	// ボスの弾
	modelBossBullet_ = KamataEngine::Model::CreateFromOBJ("BossBullet", true);

	// アイテム
	modelItem_ = KamataEngine::Model::CreateFromOBJ("oube", true);

	// 回復アイテム
	modelItemHeal_ = KamataEngine::Model::CreateFromOBJ("HP", true);

	// スコア UI 用スプライト
	uint32_t textureHandle = KamataEngine::TextureManager::Load("white1x1.png");
	spriteScoreIcon_ = KamataEngine::Sprite::Create(textureHandle, scoreUiPos_);

	spriteScoreIcon_->SetSize({kFragmentSize, kFragmentSize});
	spriteScoreIcon_->SetColor({1.0f, 0.9f, 0.2f, 1.0f}); // 黄色

	// HP 表示用モデルと専用カメラ
	modelHp_ = KamataEngine::Model::CreateFromOBJ("HP", true);

	// ボスの体力バー
	spriteBossHp_ = KamataEngine::Sprite::Create(textureHandle, {340.0f, 20.0f});

	// ボスの居場所の表示:矢印と警告バナー
	uint32_t arrowTexture = KamataEngine::TextureManager::Load("bossArrow.png");
	spriteBossArrow_ = KamataEngine::Sprite::Create(arrowTexture, {0.0f, 0.0f});
	spriteBossArrow_->SetSize({64.0f, 64.0f});
	spriteBossArrow_->SetAnchorPoint({0.5f, 0.5f}); // 中心を軸に回転・配置する

	hudCamera_.Initialize();
	hudCamera_.translation_ = {0.0f, 0.0f, -10.0f}; // 原点を正面から見る
	hudCamera_.UpdateMatrix();

	// HP アイコンの大きさ・間隔・開始位置(ここだけ触れば調整できる)
	constexpr float kHpScale = 0.4f;   // 0.8 → 0.4 で半分
	constexpr float kHpSpacing = 0.7f; // モデルの幅(約1.5)× 大きさ + 少し余白
	constexpr float kHpStartX = -6.8f;
	constexpr float kHpY = 3.6f;

	for (int i = 0; i < Player::kMaxHp; ++i) {
		hpTransforms_[i].Initialize();
		hpTransforms_[i].translation_ = {kHpStartX + i * kHpSpacing, kHpY, 0.0f};
		hpTransforms_[i].scale_ = {kHpScale, kHpScale, kHpScale};
		UpdateWorldTransform(hpTransforms_[i]);
	}

	// 残機アイコンの大きさ・間隔・開始位置(HP の右隣に並べる)
	constexpr float kLifeScale = 0.4f;
	constexpr float kLifeSpacing = 0.8f;
	constexpr float kLifeStartX = -2.8f;
	constexpr float kLifeY = 3.6f;

	for (int i = 0; i < Player::kMaxLives; ++i) {
		livesTransforms_[i].Initialize();
		livesTransforms_[i].translation_ = {kLifeStartX + i * kLifeSpacing, kLifeY, 0.0f};
		livesTransforms_[i].scale_ = {kLifeScale, kLifeScale, kLifeScale};
		livesTransforms_[i].rotation_.y = 3.14159265f; // モデルの向きを反対にする(180度)
		UpdateWorldTransform(livesTransforms_[i]);
	}

	// ボムゲージと爆弾アイコン(HP の下に置く)
	spriteBombGauge_ = KamataEngine::Sprite::Create(textureHandle, {115.0f, 110.0f});

	modelBomb_ = KamataEngine::Model::CreateFromOBJ("bomb", true);
	bombTransform_.Initialize();
	bombTransform_.translation_ = {-6.5f, 2.8f, 0.0f};
	bombTransform_.scale_ = {0.3f, 0.3f, 0.3f};
	UpdateWorldTransform(bombTransform_);

	// ボム演出:フラッシュ用スプライトと、輪の立方体
	spriteFlash_ = KamataEngine::Sprite::Create(textureHandle, {0.0f, 0.0f});
	spriteFlash_->SetSize({(float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight});

	// ポーズ画面の案内(全画面)
	uint32_t pauseTexture = KamataEngine::TextureManager::Load("pauze.png");
	spritePause_ = KamataEngine::Sprite::Create(pauseTexture, {0.0f, 0.0f});
	spritePause_->SetSize({(float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight});

	// 右上の「p ポーズ」の案内(全画面の画像)
	uint32_t pauseHintTexture = KamataEngine::TextureManager::Load("pauseHint.png");
	spritePauseHint_ = KamataEngine::Sprite::Create(pauseHintTexture, {0.0f, 0.0f});
	spritePauseHint_->SetSize({(float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight});

	for (int i = 0; i < kRingCount; ++i) {
		ringTransforms_[i].Initialize();
		ringTransforms_[i].scale_ = {0.4f, 0.4f, 0.4f};
	}

	// カメラコントローラを先に作り、カメラを取り出す
	cameraController_ = new CameraController();
	cameraController_->Initialize();
	camera_ = cameraController_->GetCamera();

	// 壁
	modelWall_ = KamataEngine::Model::CreateFromOBJ("cube", true);
	modelFloor_ = KamataEngine::Model::CreateFromOBJ("ground", true);

	stage_ = new Stage();
	stage_->Initialize(modelWall_, modelFloor_, camera_, randomEngine_);

	// 自キャラの生成と初期化
	player_ = new Player();
	Vector3 playerPosition = {0.0f, 0.0f, 0.0f};
	player_->Initialize(modelPlayer_, modelBullet_, camera_, playerPosition);

	// 追従対象を設定して、一瞬で追従位置へ合わせる
	cameraController_->SetTarget(player_);
	cameraController_->Reset();
}

void GameScene::Update() {

	// ポーズの切り替え(クリア・ゲームオーバーの演出中は受け付けない)
	if (!bossDefeated_ && !player_->IsDead()) {
		if (Input::GetInstance()->TriggerKey(DIK_P)) {
			isPaused_ = !isPaused_;
		}
	}

	// ポーズ中は、ゲームを何も進めない
	if (isPaused_) {
		// ポーズ中に T キーでタイトルへ戻る
		if (Input::GetInstance()->TriggerKey(DIK_T)) {
			returnToTitle_ = true;
		}
		return;
	}

	// マウスが指している地面の位置を求めて、そちらを向く(Update より先に行う)
	Vector2 mousePos = Input::GetInstance()->GetMousePosition();
	Vector3 mouseTarget;
	if (ScreenToGround(mousePos, camera_->matView, camera_->matProjection, (float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight, player_->GetWorldTransform().translation_.y, &mouseTarget)) {
		player_->LookAt(mouseTarget);
	}

	// 自キャラの更新
	if (!player_->IsDead()) {
		player_->Update();
	}

	// 壁に触れた弾を消す
	player_->RemoveBulletsHitWall(*stage_);

	// 壁との衝突を解決して、押し戻した座標を反映する
	Vector3 resolved = stage_->ResolveCollision(player_->GetWorldTransform().translation_, Player::kRadius);

	// マップの外へ出ないようにする(追加)
	resolved = stage_->ClampToMap(resolved, Player::kRadius);

	player_->SetPosition(resolved);
	player_->RefreshTransform();

	// カメラの追従(プレイヤー更新後に行う)
	cameraController_->Update();

	// View * Projection を1回だけ合成(行ベクトル方式の順序)
	Matrix4x4 viewProjection = Multiply(camera_->matView, camera_->matProjection);

	const Vector3& playerPos = player_->GetWorldTransform().translation_;

	// プレイヤーが別のマスに移動したときだけ、距離フィールドを作り直す
	stage_->BuildFlowField(playerPos);

	for (Enemy* enemy : enemies_) {
		enemy->Update(playerPos, *stage_);
	}

	// 弾が当たった敵にダメージを与えて、体力が 0 になったら倒してアイテムを落とす
	for (auto it = enemies_.begin(); it != enemies_.end();) {
		Enemy* enemy = *it;

		if (IsInsideScreen(enemy->GetPosition(), viewProjection) && player_->HitBullet(enemy->GetPosition(), enemy->GetRadius())) {
			if (enemy->TakeDamage(1)) {
				const Vector3 pos = enemy->GetPosition();

				if (enemy->GetType() == EnemyType::Boss) {
					// ボスを倒した:アイテムは落とさず、破片を散らして画面を揺らす
					for (int i = 0; i < 10; ++i) {
						SpawnBurst(pos);
					}
					cameraController_->StartShake(2.0f, 45);
					bossActive_ = false;
					enemyBullets_.clear(); // ボスが倒れたら、残っている弾も消す
					bossShotTimer_ = 0;
					killCount_ = 0;

					bossDefeated_ = true; // ゲームクリアへ

				} else {
					// HP が減っているとき、低い確率で回復アイテムにする(減っているほど出やすい)
					bool dropHeal = false;
					int lostHp = Player::kMaxHp - player_->GetHp();
					if (lostHp > 0) {
						float healRate = kHealRatePerLostHp * lostHp;
						if (enemy->GetType() == EnemyType::Tank) {
							healRate *= kHealTankMultiplier; // タンクは出やすい
						}
						std::uniform_real_distribution<float> healRoll(0.0f, 1.0f);
						dropHeal = healRoll(randomEngine_) < healRate;
					}

					if (dropHeal) {
						// 回復アイテムのときは、ボム用のアイテムは落とさない
						SpawnItem(pos, ItemType::Heal);
					} else {
						SpawnItem(pos); // 倒した位置にアイテム
						if (enemy->GetType() == EnemyType::Tank) {
							SpawnItem(pos); // 体力が多い敵は 2 個落とす
						}
					}

					if (!bossActive_) {
						++killCount_; // ボスの出現まで数える
					}
				}

				delete enemy;
				it = enemies_.erase(it);
				continue;
			}
			SpawnBurst(enemy->GetPosition()); // 倒れなかったときの手応え
		}
		++it;
	}

	// ボム:ゲージが満タンで右クリックしたら、衝撃波を出す
	Input* input = Input::GetInstance();
	if (bombCharge_ >= kBombCost && !bombActive_ && input->IsTriggerMouse(1)) {
		bombActive_ = true;
		bombRadius_ = 0.0f;
		bombOrigin_ = playerPos;
		bombFlash_ = 0.6f;
		bombCharge_ = 0;

		// ボム発動の効果音
		Audio::GetInstance()->PlayWave(seBomb_, false, kVolumeSeBomb);

		// 今回のボムはまだ誰にも当たっていない
		for (Enemy* enemy : enemies_) {
			enemy->SetBombHit(false);
		}
	}

	// 衝撃波を広げて、届いた画面内の敵を倒す
	if (bombActive_) {
		bombRadius_ += kBombWaveSpeed;

		for (auto it = enemies_.begin(); it != enemies_.end();) {
			const Vector3& pos = (*it)->GetPosition();
			float diffX = pos.x - bombOrigin_.x;
			float diffZ = pos.z - bombOrigin_.z;
			bool reached = diffX * diffX + diffZ * diffZ <= bombRadius_ * bombRadius_;

			bool hit = reached && IsInsideScreen(pos, viewProjection);

			if (hit && (*it)->GetType() == EnemyType::Boss && !(*it)->HasBombHit()) {
				// ボス:1回のボムにつき1回だけダメージ。倒れないよう、体力は最低 1 残す
				(*it)->SetBombHit(true);
				// 倒れないよう、体力が 1 残る範囲に収める
				int maxDamage = (*it)->GetHp() - 1;
				int damage = (kBombBossDamage < maxDamage) ? kBombBossDamage : maxDamage;
				if (damage > 0) {
					(*it)->TakeDamage(damage);
				}
				SpawnBurst(pos);
				++it;
			} else if (hit && !(*it)->IsBombProof()) {
				// 通常の敵・素早い敵は倒す
				SpawnBurst(pos);
				delete *it;
				it = enemies_.erase(it);
			} else {
				++it;
			}
		}

		// 衝撃波が届いたボスの弾を消す
		for (auto it = enemyBullets_.begin(); it != enemyBullets_.end();) {
			float bulletDiffX = it->wt.translation_.x - bombOrigin_.x;
			float bulletDiffZ = it->wt.translation_.z - bombOrigin_.z;

			if (bulletDiffX * bulletDiffX + bulletDiffZ * bulletDiffZ <= bombRadius_ * bombRadius_) {
				it = enemyBullets_.erase(it);
			} else {
				++it;
			}
		}

		// 輪を、中心から bombRadius_ の円周上に並べる
		constexpr float kTwoPi = 6.2831853f;
		for (int i = 0; i < kRingCount; ++i) {
			float angle = kTwoPi * i / kRingCount;
			ringTransforms_[i].translation_ = {bombOrigin_.x + std::cos(angle) * bombRadius_, 0.0f, bombOrigin_.z + std::sin(angle) * bombRadius_};
			UpdateWorldTransform(ringTransforms_[i]);
		}

		if (bombRadius_ >= kBombMaxRadius) {
			bombActive_ = false;
		}
	}

	// 敵同士の押し合い
	SeparateEnemies();

	// プレイヤーと敵の当たり判定
	{
		for (Enemy* enemy : enemies_) {
			const float hitDist = Player::kRadius + enemy->GetRadius();
			float diffX = enemy->GetPosition().x - playerPos.x;
			float diffZ = enemy->GetPosition().z - playerPos.z;

			if (diffX * diffX + diffZ * diffZ <= hitDist * hitDist) {
				if (player_->TakeDamage(1)) {
					cameraController_->StartShake(1.5f, 30); // ダメージを受けた瞬間だけ揺らす
					Audio::GetInstance()->PlayWave(seDamage_, false, kVolumeSeDamage);
				}
				break; // 無敵が付くので、1フレームに1回当たれば十分
			}
		}
	}

	// ボスの攻撃:画面内にいる間、一定間隔でプレイヤーに向けて弾を撃つ
	for (const Enemy* enemy : enemies_) {
		if (enemy->GetType() == EnemyType::Boss && IsInsideScreen(enemy->GetPosition(), viewProjection)) {
			if (++bossShotTimer_ >= kBossShotInterval) {
				bossShotTimer_ = 0;
				bool enraged = static_cast<float>(enemy->GetHp()) / Enemy::kBossHp < 0.5f; // 体力が半分を切ったら
				SpawnBossBullets(enemy->GetPosition(), playerPos, enraged);
			}
		}
	}

	// ボスの弾の更新:進めて、プレイヤーに当たったら消す。壁・寿命でも消える
	for (auto it = enemyBullets_.begin(); it != enemyBullets_.end();) {
		it->wt.translation_.x += it->vel.x;
		it->wt.translation_.z += it->vel.z;
		UpdateWorldTransform(it->wt);

		const float bulletHitDist = Player::kRadius + kEnemyBulletRadius;
		float bulletDiffX = it->wt.translation_.x - playerPos.x;
		float bulletDiffZ = it->wt.translation_.z - playerPos.z;
		bool hitPlayer = bulletDiffX * bulletDiffX + bulletDiffZ * bulletDiffZ <= bulletHitDist * bulletHitDist;

		if (hitPlayer && player_->TakeDamage(1)) {
			cameraController_->StartShake(1.5f, 30); // ダメージを受けた瞬間だけ揺らす
			Audio::GetInstance()->PlayWave(seDamage_, false, kVolumeSeDamage);
		}

		if (hitPlayer || --it->life <= 0 || stage_->IsWallAt(it->wt.translation_)) {
			it = enemyBullets_.erase(it);
		} else {
			++it;
		}
	}

	// アイテムの更新
	for (auto it = items_.begin(); it != items_.end();) {
		Item* item = *it;

		if (item->Update(playerPos, kDeltaTime)) {
			if (item->GetType() == ItemType::Heal) {
				// 回復アイテム:HP を 1 回復して、破片で手応えを出す
				player_->Heal(1);
				SpawnBurst(item->GetPosition());
				Audio::GetInstance()->PlayWave(seHeal_, false, kVolumeSeHeal);

			} else {
				// 取得した瞬間:3D座標を画面座標に変換して2Dスプライトを発生させる
				ScoreSprite sprite;
				sprite.pos = WorldToScreen(item->GetPosition(), viewProjection, (float)WinApp::kWindowWidth, (float)WinApp::kWindowHeight);
				scoreSprites_.push_back(sprite);
			}

			delete item;
			it = items_.erase(it);
		} else if (item->IsExpired()) {
			// 時間切れ:何も起こさず消す
			delete item;
			it = items_.erase(it);
		} else {
			++it;
		}
	}

	// 2Dスプライトの更新
	for (auto it = scoreSprites_.begin(); it != scoreSprites_.end();) {
		UpdateScoreSprite(*it);
		if (!it->isActive) {
			it = scoreSprites_.erase(it);
		} else {
			++it;
		}
	}

	// 倒した数がたまったら、ボスを出す(出現位置が見つからなければ次のフレームに再挑戦)
	if (!bossActive_ && killCount_ >= kBossKillCount) {
		bossActive_ = SpawnBoss(viewProjection);
		if (bossActive_) {

			cameraController_->StartShake(0.8f, 20); // 出現を知らせる揺れ
		}
	}

	// ボスがいる間は、出現を半分の頻度にする
	const int spawnInterval = kSpawnInterval;

	spawnTimer_++;
	if (spawnTimer_ >= spawnInterval && enemies_.size() < kMaxEnemies) {
		SpawnEnemy(viewProjection);
		spawnTimer_ = 0;
	}

	// 爆弾アイコンを回して、満タンのときは脈打たせる
	bombTransform_.rotation_.y += 0.03f;
	static float pulse = 0.0f;
	pulse += 0.15f;
	float iconScale = (bombCharge_ >= kBombCost) ? 0.3f + std::sin(pulse) * 0.05f : 0.3f;
	bombTransform_.scale_ = {iconScale, iconScale, iconScale};
	UpdateWorldTransform(bombTransform_);

	// フラッシュを薄くする
	if (bombFlash_ > 0.0f) {
		bombFlash_ = std::fmax(0.0f, bombFlash_ - 0.03f);
	}

	// 破片の更新:飛んで、落ちて、小さくなって消える
	for (auto it = particles_.begin(); it != particles_.end();) {
		it->wt.translation_.x += it->vel.x;
		it->wt.translation_.y += it->vel.y;
		it->wt.translation_.z += it->vel.z;
		it->vel.y -= 0.02f;

		float s = 0.3f * static_cast<float>(it->life) / kParticleLife;
		it->wt.scale_ = {s, s, s};
		UpdateWorldTransform(it->wt);

		if (--it->life <= 0) {
			it = particles_.erase(it);
		} else {
			++it;
		}
	}

	// ボスの居場所:画面の外にいるとき、矢印を置く位置と向きを求める
	bossOffscreen_ = false;
	for (const Enemy* enemy : enemies_) {
		if (enemy->GetType() == EnemyType::Boss) {
			const Vector3& bossPos = enemy->GetPosition();
			bossOffscreen_ = !IsInsideScreen(bossPos, viewProjection);

			if (bossOffscreen_) {
				// 画面の中心から見たボスの方向を求めて、画面の縁に矢印を置く
				float w = 0.0f;
				Vector3 ndc = TransformToNDC(bossPos, viewProjection, &w);
				if (w < 0.0f) {
					ndc.x = -ndc.x; // カメラの後ろにいるときは、向きを反転する
					ndc.y = -ndc.y;
				}

				const float halfW = WinApp::kWindowWidth * 0.5f;
				const float halfH = WinApp::kWindowHeight * 0.5f;
				const float margin = 60.0f; // 画面の縁から、矢印を内側に寄せる量

				float dx = ndc.x * halfW;
				float dy = -ndc.y * halfH; // 画面の座標は下向きが正
				float scaleX = (std::fabs(dx) > 0.001f) ? (halfW - margin) / std::fabs(dx) : 1.0e9f;
				float scaleY = (std::fabs(dy) > 0.001f) ? (halfH - margin) / std::fabs(dy) : 1.0e9f;
				float t = std::fmin(scaleX, scaleY);

				bossArrowPos_ = {halfW + dx * t, halfH + dy * t};
				bossArrowAngle_ = std::atan2(dy, dx);
			}
		}
	}

	bossArrowPulse_ += 0.15f;

	// ゲームの終了判定:ボスを倒したか、HP が 0 になったら、少し間を置いてから切り替える
	if (bossDefeated_ || player_->IsDead()) {
		if (++endTimer_ >= kEndDelay) {
			if (bossDefeated_) {
				isCleared_ = true; // ボスを倒していれば、クリアを優先
			} else {
				isGameOver_ = true;
			}
		}
	}
}

bool GameScene::SpawnBoss(const Matrix4x4& viewProjection) {

	auto spawnPos = FindSpawnPosition(player_->GetWorldTransform().translation_, viewProjection);
	if (!spawnPos.has_value()) {
		return false;
	}

	Enemy* boss = new Enemy();
	boss->Initialize(modelEnemyBoss_, camera_, spawnPos.value(), EnemyType::Boss);
	enemies_.push_back(boss);
	return true;
}

void GameScene::SpawnBossBullets(const Vector3& from, const Vector3& target, bool enraged) {

	// プレイヤーの方向(プロジェクトの向きの計算と同じ atan2(x, z))
	float baseAngle = std::atan2(target.x - from.x, target.z - from.z);

	const int count = enraged ? 5 : 3;
	const float spread = 0.25f; // 弾と弾の間の角度(ラジアン。約 14 度)

	for (int i = 0; i < count; ++i) {
		// 真ん中の弾がプレイヤーを狙い、左右に開く
		float angle = baseAngle + (i - (count - 1) * 0.5f) * spread;

		enemyBullets_.emplace_back();
		EnemyBullet& bullet = enemyBullets_.back();
		bullet.wt.Initialize();
		bullet.wt.translation_ = from;
		bullet.wt.scale_ = {kEnemyBulletRadius, kEnemyBulletRadius, kEnemyBulletRadius};
		bullet.vel = {std::sin(angle) * kEnemyBulletSpeed, 0.0f, std::cos(angle) * kEnemyBulletSpeed};
		bullet.life = kEnemyBulletLife;
		UpdateWorldTransform(bullet.wt);
	}
}

// 敵のスポーン
void GameScene::SpawnEnemy(const Matrix4x4& viewProjection) {

	const Vector3& playerPos = player_->GetWorldTransform().translation_;

	// 画面外の候補を探す
	auto spawnPos = FindSpawnPosition(playerPos, viewProjection);
	if (!spawnPos.has_value()) {
		return; // 見つからなければ今回は見送る
	}

	// 乱数で種類を決める
	std::uniform_real_distribution<float> dist(0.0f, 1.0f);
	float roll = dist(randomEngine_);

	EnemyType type = EnemyType::Normal;
	KamataEngine::Model* model = modelEnemy_;
	if (roll < kTankEnemyRate) {
		type = EnemyType::Tank;
		model = modelEnemyTank_;
	} else if (roll < kTankEnemyRate + kFastEnemyRate) {
		type = EnemyType::Fast;
		model = modelEnemyFast_;
	}

	Enemy* newEnemy = new Enemy();
	newEnemy->Initialize(model, camera_, spawnPos.value(), type);
	enemies_.push_back(newEnemy);
}

// 敵の重なり防止
void GameScene::SeparateEnemies() {

	for (auto a = enemies_.begin(); a != enemies_.end(); ++a) {
		auto b = a;
		for (++b; b != enemies_.end(); ++b) {

			float minDist = (*a)->GetRadius() + (*b)->GetRadius();
			Vector3 posA = (*a)->GetPosition();
			Vector3 posB = (*b)->GetPosition();

			float diffX = posB.x - posA.x;
			float diffZ = posB.z - posA.z;
			float distSq = diffX * diffX + diffZ * diffZ;

			if (distSq >= minDist * minDist) {
				continue; // 離れている
			}

			float dist = std::sqrt(distSq);
			float nx, nz;
			if (dist > 0.0001f) {
				nx = diffX / dist;
				nz = diffZ / dist;
			} else {
				// 完全に同じ位置のときは、適当な向きに離す
				nx = 1.0f;
				nz = 0.0f;
			}

			// めり込んだ分の半分ずつ、互いに反対向きへ押す
			float push = (minDist - dist) * 0.5f;
			posA.x -= nx * push;
			posA.z -= nz * push;
			posB.x += nx * push;
			posB.z += nz * push;

			// 壁の中へ押し込まないよう、壁との衝突も解決してから反映する
			(*a)->SetPosition(stage_->ClampToMap(stage_->ResolveCollision(posA, (*a)->GetRadius()), (*a)->GetRadius()));
			(*b)->SetPosition(stage_->ClampToMap(stage_->ResolveCollision(posB, (*b)->GetRadius()), (*b)->GetRadius()));
		}
	}

	for (Enemy* enemy : enemies_) {
		enemy->RefreshTransform();
	}
}

std::optional<Vector3> GameScene::FindSpawnPosition(const Vector3& playerPosition, const Matrix4x4& viewProjection) {

	constexpr float pi = 3.1415926535f;
	constexpr float minRadius = 18.0f;
	constexpr float maxRadius = 35.0f;
	constexpr int maxAttempts = 32;

	std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * pi);
	std::uniform_real_distribution<float> radiusDist(minRadius, maxRadius);

	for (int i = 0; i < maxAttempts; ++i) {
		float angle = angleDist(randomEngine_);
		float radius = radiusDist(randomEngine_);

		Vector3 position{playerPosition.x + std::cos(angle) * radius, playerPosition.y, playerPosition.z + std::sin(angle) * radius};

		// 画面内かどうかを反転して、画面外の候補だけ採用する
		if (!IsInsideScreen(position, viewProjection) && !stage_->IsWallAt(position) && stage_->IsInsideMap(position)) {
			return position;
		}
	}
	return std::nullopt;
}

void GameScene::SpawnItem(const Vector3& position, ItemType type) {
	Item* newItem = new Item();
	newItem->Initialize(type == ItemType::Heal ? modelItemHeal_ : modelItem_, camera_, position, type);
	items_.push_back(newItem);
}

void GameScene::SpawnBurst(const Vector3& position) {

	std::uniform_real_distribution<float> angleDist(0.0f, 6.2831853f);
	std::uniform_real_distribution<float> speedDist(0.1f, 0.3f);
	std::uniform_real_distribution<float> upDist(0.15f, 0.35f);

	for (int i = 0; i < 8; ++i) {
		float angle = angleDist(randomEngine_);
		float speed = speedDist(randomEngine_);

		particles_.emplace_back();
		Particle& p = particles_.back();
		p.wt.Initialize();
		p.wt.translation_ = position;
		p.wt.scale_ = {0.3f, 0.3f, 0.3f};
		p.vel = {std::cos(angle) * speed, upDist(randomEngine_), std::sin(angle) * speed};
		p.life = kParticleLife;
	}
}

void GameScene::UpdateScoreSprite(ScoreSprite& sprite) {

	// 飛び先:ゲージの中身の先端(スプライトの座標は左上なので、中心が合うようにずらす)
	float fillWidth = kGaugeWidth * bombCharge_ / kBombCost;
	Vector2 target = {kGaugeX + fillWidth - kFragmentSize * 0.5f, kGaugeY + kGaugeHeight * 0.5f - kFragmentSize * 0.5f};

	// 毎フレーム、ゲージへ近づける(Lerp)
	sprite.pos.x += (target.x - sprite.pos.x) * kLerpRate;
	sprite.pos.y += (target.y - sprite.pos.y) * kLerpRate;

	// ゲージに届いた瞬間に、ゲージを増やしてスコアを加算する
	float diffX = target.x - sprite.pos.x;
	float diffY = target.y - sprite.pos.y;
	if (std::sqrt(diffX * diffX + diffY * diffY) <= kArriveRange) {
		if (bombCharge_ < kBombCost) {
			++bombCharge_;
		}
		score_ += kItemScore;
		sprite.isActive = false;
	}
}
void GameScene::Draw() {

	KamataEngine::Model::PreDraw();

	stage_->Draw();

	player_->Draw();
	for (Enemy* enemy : enemies_) {
		enemy->Draw();
	}
	for (Item* item : items_) {
		item->Draw();
	}

	for (EnemyBullet& bullet : enemyBullets_) {
		modelBossBullet_->Draw(bullet.wt, *camera_);
	}

	// 破片
	for (Particle& p : particles_) {
		modelItem_->Draw(p.wt, *camera_);
	}

	if (bombActive_) {
		for (int i = 0; i < kRingCount; ++i) {
			modelItem_->Draw(ringTransforms_[i], *camera_);
		}
	}

	KamataEngine::Model::PostDraw();

	// HP と爆弾アイコン:深度バッファをクリアして、3D の手前に描く
	DirectXCommon::GetInstance()->ClearDepthBuffer();
	KamataEngine::Model::PreDraw();
	for (int i = 0; i < player_->GetHp(); ++i) {
		modelHp_->Draw(hpTransforms_[i], hudCamera_);
	}
	// 残機(現在の残機の数だけ表示)
	for (int i = 0; i < player_->GetLives(); ++i) {
		modelPlayer_->Draw(livesTransforms_[i], hudCamera_);
	}
	// ボムが使えるときだけ爆弾アイコンを出す
	if (bombCharge_ >= kBombCost) {
		modelBomb_->Draw(bombTransform_, hudCamera_);
	}
	KamataEngine::Model::PostDraw();

	// 2Dスプライトの描画(3Dの後)
	KamataEngine::Sprite::PreDraw(DirectXCommon::GetInstance()->GetCommandList());

	// 画面フラッシュ(白)
	if (bombFlash_ > 0.0f) {
		spriteFlash_->SetColor({1.0f, 1.0f, 1.0f, bombFlash_});
		spriteFlash_->Draw();
	}

	// ボムゲージ:背景(暗い)と中身(溜まった分)
	spriteBombGauge_->SetPosition({kGaugeX, kGaugeY});
	spriteBombGauge_->SetSize({kGaugeWidth, kGaugeHeight});
	spriteBombGauge_->SetColor({0.2f, 0.2f, 0.2f, 1.0f});
	spriteBombGauge_->Draw();

	if (bombCharge_ > 0) {
		spriteBombGauge_->SetSize({kGaugeWidth * bombCharge_ / kBombCost, kGaugeHeight});
		if (bombCharge_ >= kBombCost) {
			spriteBombGauge_->SetColor({1.0f, 0.9f, 0.2f, 1.0f}); // 満タン:黄色
		} else {
			spriteBombGauge_->SetColor({0.2f, 0.8f, 1.0f, 1.0f});
		}
		spriteBombGauge_->Draw();
	}

	// かけら(ゲージの上に重ねる)
	for (const ScoreSprite& s : scoreSprites_) {
		spriteScoreIcon_->SetPosition(s.pos);
		spriteScoreIcon_->Draw();
	}

	// ボスの体力バー(画面上部中央):背景(暗い)と中身(残り)
	if (bossActive_) {
		for (const Enemy* enemy : enemies_) {
			if (enemy->GetType() != EnemyType::Boss) {
				continue;
			}
			const float barWidth = 600.0f;
			float rate = static_cast<float>(enemy->GetHp()) / Enemy::kBossHp;

			spriteBossHp_->SetPosition({340.0f, 70.0f});
			spriteBossHp_->SetSize({barWidth, 16.0f});
			spriteBossHp_->SetColor({0.2f, 0.2f, 0.2f, 1.0f});
			spriteBossHp_->Draw();

			if (rate > 0.0f) {
				spriteBossHp_->SetSize({barWidth * rate, 16.0f});
				spriteBossHp_->SetColor({0.9f, 0.1f, 0.1f, 1.0f});
				spriteBossHp_->Draw();
			}
			break;
		}
	}

	// ボスが画面外にいる間、居場所を示す矢印(脈打たせる)
	if (bossActive_ && bossOffscreen_) {
		float pulse = 64.0f * (1.0f + std::sin(bossArrowPulse_) * 0.15f);
		spriteBossArrow_->SetPosition(bossArrowPos_);
		spriteBossArrow_->SetRotation(bossArrowAngle_);
		spriteBossArrow_->SetSize({pulse, pulse});
		spriteBossArrow_->Draw();
	}

	// 「p ポーズ」の案内(ポーズできる間だけ表示)
	if (!isPaused_ && !bossDefeated_ && !player_->IsDead()) {
		spritePauseHint_->Draw();
	}

	// ポーズ中:画面を暗くして、操作の案内を重ねる
	if (isPaused_) {
		spriteFlash_->SetColor({0.0f, 0.0f, 0.0f, 0.6f});
		spriteFlash_->Draw();
		spritePause_->Draw();
	}

	KamataEngine::Sprite::PostDraw();
}

GameScene::~GameScene() {

	delete stage_;
	delete modelWall_;

	delete player_;
	delete cameraController_;
	delete modelPlayer_;
	delete modelBullet_;

	for (Enemy* enemy : enemies_) {
		delete enemy;
	}
	enemies_.clear();
	delete modelEnemy_;

	for (Item* item : items_) {
		delete item;
	}

	items_.clear();
	delete modelItem_;
	delete spriteScoreIcon_;
	delete modelHp_;
	delete modelBomb_;
	delete spriteBombGauge_;
	delete spriteFlash_;
	delete modelEnemyFast_;
	delete modelEnemyTank_;
	delete modelEnemyBoss_;
	delete spriteBossHp_;
	delete spriteBossArrow_;
	delete modelItemHeal_;
	delete modelFloor_;
	delete spritePause_;
	delete modelBossBullet_;
	delete spritePauseHint_;
}