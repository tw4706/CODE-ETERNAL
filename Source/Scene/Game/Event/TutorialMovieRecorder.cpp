#include "TutorialMovieRecorder.h"
#include "MovieCapture.h"
#include "Input.h"
#include "Player/Player.h"
#include "Enemy/EnemyBase.h"
#include "Camera/PlayerCamera.h"
#include "Stage/Stage.h"
#include "Stage/StageData.h"

namespace
{
	//置いてから保存を始めるまで(カメラが落ち着くのを待つ)
	constexpr int kWarmupFrame = 15;

	//変装：置く場所と向き、変装するフレーム、歩き始めと歩き終わりのフレーム、保存をやめるフレーム
	constexpr Cell kDisguiseCell = { 7.0f, 12.0f };
	constexpr Cell kDisguiseFacing = { 1.0f, 0.0f };
	constexpr int kDisguisePressFrame = 40;
	constexpr int kDisguiseWalkStartFrame = 80;
	constexpr int kDisguiseWalkEndFrame = 360;
	constexpr int kDisguiseEndFrame = 380;

	//パリィ：置く場所と向き
	constexpr Cell kParryCell = { 16.0f, 5.2f };
	constexpr Cell kParryFacing = { 0.0f, -1.0f };

	//突きの出始めからこの時間(アニメーションのフレーム)で押す
	constexpr float kParryPressAnimTime = 1.0f;

	//この距離より近い敵の突きだけ見る
	constexpr float kParryDistance = 400.0f;

	//敵がこの距離まで寄ってきたら保存を始める(寄ってくる間を短くする)
	constexpr float kParryCaptureDistance = 330.0f;

	//蹴ってから保存をやめるまで
	constexpr int kAfterKickFrame = 90;

	//うまくいかなくても保存をやめるフレーム
	constexpr int kParryTimeoutFrame = 1200;

	//前へ歩くときの左スティック
	const Vector3 kForwardStick = { 0.0f, 0.0f, 1.0f };
}

void TutorialMovieRecorder::Update(Player& player, PlayerCamera& camera, const Stage& stage, const std::vector<std::shared_ptr<EnemyBase>>& enemies)
{
	const std::wstring& name = MovieCapture::GetName();

	//最初のフレームで置く
	if (frame_ < 0)
	{
		if (name == L"disguise") PlacePlayer(player, camera, stage, kDisguiseCell, kDisguiseFacing);
		if (name == L"parry") PlacePlayer(player, camera, stage, kParryCell, kParryFacing);
		frame_ = 0;
		return;
	}

	frame_++;
	if (frame_ == kWarmupFrame && name == L"disguise") MovieCapture::Start();

	if (name == L"disguise") UpdateDisguise();
	else if (name == L"parry") UpdateParry(player, enemies);
	else MovieCapture::Finish();
}

void TutorialMovieRecorder::PlacePlayer(Player& player, PlayerCamera& camera, const Stage& stage, const Cell& cell, const Cell& facing)
{
	player.SetPos(stage.CellToWorld(cell.x, cell.y));
	const float yaw = Character::DirToYaw(stage.CellToWorld(cell.x + facing.x, cell.y + facing.y) - stage.CellToWorld(cell.x, cell.y));
	player.SetRotate(Vector3(0.0f, yaw, 0.0f));
	camera.SetRotation(yaw, camera.GetPitch());
}

void TutorialMovieRecorder::UpdateDisguise()
{
	std::vector<std::string> pressed;
	if (frame_ == kDisguisePressFrame) pressed.push_back("disguise");

	const bool isWalking = frame_ >= kDisguiseWalkStartFrame && frame_ < kDisguiseWalkEndFrame;
	Input::GetInstance().SetVirtualInput(pressed, isWalking ? kForwardStick : Vector3());

	if (frame_ >= kDisguiseEndFrame) MovieCapture::Finish();
}

void TutorialMovieRecorder::UpdateParry(const Player& player, const std::vector<std::shared_ptr<EnemyBase>>& enemies)
{
	std::vector<std::string> pressed;

	//敵が寄ってきたら保存を始める
	if (!isCapturing_)
	{
		for (const auto& pEnemy : enemies)
		{
			if (pEnemy->IsDying()) continue;
			if ((pEnemy->GetPos() - player.GetPos()).Length() > kParryCaptureDistance) continue;

			MovieCapture::Start();
			isCapturing_ = true;
			break;
		}
	}

	//突きの出始めにはじく
	if (parryFrame_ < 0)
	{
		for (const auto& pEnemy : enemies)
		{
			if (pEnemy->IsDying()) continue;
			if (pEnemy->GetAnimationState() != Animation::AnimationState::Thrust) continue;
			if (pEnemy->GetAnimTime() < kParryPressAnimTime) continue;
			if ((pEnemy->GetPos() - player.GetPos()).Length() > kParryDistance) continue;

			pressed.push_back("parry");
			parryFrame_ = frame_;
			break;
		}
	}
	//はじいたら蹴る
	else if (kickFrame_ < 0 && player.CanKick())
	{
		pressed.push_back("kick");
		kickFrame_ = frame_;
	}

	Input::GetInstance().SetVirtualInput(pressed, Vector3());

	const bool isDone = kickFrame_ >= 0 && frame_ >= kickFrame_ + kAfterKickFrame;
	if (isDone || frame_ >= kParryTimeoutFrame) MovieCapture::Finish();
}
