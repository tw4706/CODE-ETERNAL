#include "GameSceneDebugGui.h"
#include "Player/Player.h"
#include "Player/PlayerParam.h"
#include "Weapon/Pistol.h"
#include "Enemy/EnemyBase.h"
#include "Camera/PlayerCamera.h"
#include "ScoreAttack/TimeLimit.h"
#include "ScoreAttack/Score.h"
#include "ScoreAttack/EnemySpawner.h"
#include "Enemy/EnemyAttackManager.h"
#include "imgui.h"
#include "DebugGui.h"
#include "SoundManager.h"
#include <algorithm>
#include <cfloat>
#include <cstdio>

namespace
{
	//体力と予備弾を一度に増減する量
	constexpr int kDebugHpStep = 10;
	constexpr int kDebugAmmoStep = 10;

	//残り時間をドラッグしたときの変化量
	constexpr float kDebugTimeDragSpeed = 1.0f;

	//敵の一覧の列の数
	constexpr int kSummaryColumnNum = 8;

	//発見ゲージの列の幅
	constexpr float kGaugeColumnWidth = 80.0f;

	//再生中の文字の色
	const ImVec4 kPlayingColor = ImVec4(1.0f, 0.8f, 0.2f, 1.0f);

	//試しに鳴らす音の聞く位置からの距離
	constexpr float kDebugSoundOffset = 500.0f;
	constexpr float kDebugSoundFarOffset = 2500.0f;

	//鳴っている3Dの音の一覧の列の数
	constexpr int kSoundColumnNum = 5;

	//攻撃を始めた記録の列の数
	constexpr int kAttackLogColumnNum = 3;

	//攻撃できるとき・待っているときの文字の色
	const ImVec4 kReadyColor = ImVec4(0.4f, 1.0f, 0.4f, 1.0f);
	const ImVec4 kWaitColor = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);

	//間隔がクールタイムより短いと判断するときの誤差
	constexpr float kIntervalEpsilon = 0.01f;

	/// <summary>
	/// SEの種類の表示名
	/// </summary>
	const char* ToSeName(SoundManager::SeType type)
	{
		switch (type)
		{
		case SoundManager::SeType::EnemyHit:	return "EnemyHit";
		case SoundManager::SeType::HeadShot:	return "HeadShot";
		case SoundManager::SeType::WallBreak:	return "WallBreak";
		case SoundManager::SeType::BossLand:	return "BossLand";
		case SoundManager::SeType::ZombieVoice:	return "ZombieVoice";
		default:				return "Other";
		}
	}
}

GameSceneDebugGui::GameSceneDebugGui()
{
}

GameSceneDebugGui::~GameSceneDebugGui()
{
}

void GameSceneDebugGui::SetScoreAttack(TimeLimit* pTimeLimit, const Score* pScore, const EnemySpawner* pSpawner)
{
	pTimeLimit_ = pTimeLimit;
	pScore_ = pScore;
	pSpawner_ = pSpawner;
}

void GameSceneDebugGui::SetCsvPath(const std::wstring& playerParamPath, const std::wstring& cameraEventParamPath)
{
	playerParamPath_ = playerParamPath;
	cameraEventParamPath_ = cameraEventParamPath;
}

void GameSceneDebugGui::Draw(bool canStartBossIntro, bool isPlayingBossIntro)
{
	isBossIntroRequested_ = false;

	if (!pPlayer_ || !pEnemies_ || !pCamera_) return;

	DrawEnemyWindow();
	DrawCameraWindow(canStartBossIntro, isPlayingBossIntro);
	DrawPlayerWindow();
	DrawScoreAttackWindow();
	DrawSoundWindow();
	DrawAttackWindow();
}

void GameSceneDebugGui::DrawEnemyWindow()
{
	ImGui::Begin(U8("敵パラメータ"));

	//全部の敵の主な状態を、開かなくても見られる一覧にする
	const ImGuiTableFlags summaryFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit;
	if (ImGui::BeginTable("summary", kSummaryColumnNum, summaryFlags))
	{
		ImGui::TableSetupColumn("name");
		ImGui::TableSetupColumn("state");
		ImGui::TableSetupColumn("HP");
		ImGui::TableSetupColumn("see");
		ImGui::TableSetupColumn("gauge", ImGuiTableColumnFlags_WidthFixed, kGaugeColumnWidth);
		ImGui::TableSetupColumn("alert");
		ImGui::TableSetupColumn("attack");
		ImGui::TableSetupColumn("dist");
		ImGui::TableHeadersRow();

		for (auto& pEnemy : *pEnemies_)
		{
			pEnemy->DrawDebugSummaryRow();
		}
		ImGui::EndTable();
	}

	//敵ごとの細かい情報
	for (auto& pEnemy : *pEnemies_)
	{
		//敵の名前で区別する
		const std::string& name = pEnemy->GetDebugName();
		ImGui::PushID(name.c_str());

		//開かなくても見えるように最初から開いておく
		if (ImGui::CollapsingHeader(name.c_str(), ImGuiTreeNodeFlags_DefaultOpen))
		{
			pEnemy->DrawDebugGui();
			pEnemy->DrawDebugBossGui();

			if (ImGui::Button(U8("フィニッシュ開始")))
			{
				pEnemy->OnStartFinished();
			}
		}
		ImGui::PopID();
	}

	ImGui::End();
}

void GameSceneDebugGui::DrawCameraWindow(bool canStartBossIntro, bool isPlayingBossIntro)
{
	ImGui::Begin(U8("カメラ"));

	//ボスの登場演出をやり直す(IntroJumpとIntroのカメラはここから試す)
	auto pBoss = pBoss_.lock();
	if (hasBossIntro_ && pBoss && !pBoss->IsDead())
	{
		ImGui::BeginDisabled(!canStartBossIntro);
		if (ImGui::Button(U8("ボスの登場演出を再生")))
		{
			isBossIntroRequested_ = true;
		}
		ImGui::EndDisabled();
		if (isPlayingBossIntro)
		{
			ImGui::SameLine();
			ImGui::TextColored(kPlayingColor, U8("再生中"));
		}
	}

	std::shared_ptr<EnemyBase> pTarget = FindCameraTarget();
	if (pTarget)
	{
		ImGui::Text(U8("試す相手: %s"), pTarget->GetDebugName().c_str());
		cameraEventEditor_.Draw(*pCamera_, pTarget->GetPos(), pTarget->GetNeckPos(), true, cameraEventParamPath_);
	}
	else
	{
		const Vector3 zero = { 0.0f,0.0f,0.0f };
		cameraEventEditor_.Draw(*pCamera_, zero, zero, false, cameraEventParamPath_);
	}

	ImGui::End();
}

void GameSceneDebugGui::DrawPlayerWindow()
{
	ImGui::Begin(U8("プレイヤーパラメータ"));

	//値を変えたCSVをゲームを止めずに読み直す
	if (ImGui::Button(U8("PlayerParam.csvを再読み込み")))
	{
		pPlayer_->SetParam(LoadPlayerParam(playerParamPath_));
	}
	ImGui::TextDisabled(U8("※最大体力・当たり判定・装弾数は始めに使う値なので、ステージをやり直すと反映される"));
	ImGui::Separator();

	//体力の増減
	int hp = pPlayer_->GetHP();
	if (ImGui::InputInt("HP", &hp, kDebugHpStep))
	{
		pPlayer_->SetHP(hp);
	}
	ImGui::SameLine();
	ImGui::Text("/ %d", pPlayer_->GetMaxHP());

	//最大体力の変更
	int maxHp = pPlayer_->GetMaxHP();
	if (ImGui::InputInt(U8("最大HP"), &maxHp, kDebugHpStep))
	{
		const int nowHp = pPlayer_->GetHP();
		pPlayer_->SetMaxHP((std::max)(maxHp, 1));
		pPlayer_->SetHP(nowHp);
	}
	ImGui::SameLine();
	if (ImGui::Button(U8("全回復")))
	{
		pPlayer_->SetHP(pPlayer_->GetMaxHP());
	}
	ImGui::TextDisabled(U8("※最大HPはステージをやり直すとCSVの値に戻る"));

	//予備弾の増減
	const Pistol* pPistol = pPlayer_->GetPistol();
	int reserveAmmo = pPistol->GetReserveAmmo();
	if (ImGui::InputInt(U8("予備弾"), &reserveAmmo, kDebugAmmoStep))
	{
		pPlayer_->AddReserveAmmo(reserveAmmo - pPistol->GetReserveAmmo());
	}
	ImGui::Text(U8("マガジン %d / %d"), pPistol->GetAmmo(), pPistol->GetMaxAmmo());

	//ボスの投げ
	ImGui::SeparatorText(U8("ボスの投げ"));
	PlayerParam playerParam = pPlayer_->GetParam();
	bool isThrowChanged = false;
	isThrowChanged |= ImGui::DragFloat(U8("横の速さ"), &playerParam.throwSpeed, 5.0f, 0.0f, 3000.0f, "%.0f");
	isThrowChanged |= ImGui::DragFloat(U8("上向きの速さ"), &playerParam.throwUpSpeed, 5.0f, 0.0f, 3000.0f, "%.0f");
	if (isThrowChanged)
	{
		pPlayer_->SetParam(playerParam);
	}
	ImGui::Text(U8("前回の飛距離 %.0f"), pPlayer_->GetLastThrownDistance());
	if (ImGui::Button(U8("投げられてみる")))
	{
		//ボスがいればボスの向き、いなければ後ろへ飛ぶ
		auto pBoss = pBoss_.lock();
		const Vector3 throwDir = pBoss ? (pPlayer_->GetPos() - pBoss->GetPos()) : pPlayer_->GetForwardVec() * -1.0f;
		pPlayer_->DebugThrown(throwDir);
	}
	ImGui::TextDisabled(U8("※決めた値は PlayerParam.csv の ThrowSpeed / ThrowUpSpeed に書く"));

	ImGui::End();
}

void GameSceneDebugGui::DrawScoreAttackWindow()
{
	if (!pTimeLimit_ || !pScore_) return;

	ImGui::Begin(U8("スコアアタック"));

	//残り時間
	float remainTime = pTimeLimit_->GetRemainTime();
	if (ImGui::DragFloat(U8("残り時間"), &remainTime, kDebugTimeDragSpeed, 0.0f, 0.0f, "%.1f"))
	{
		pTimeLimit_->SetRemainTime(remainTime);
	}
	ImGui::Checkbox(U8("時間を止める"), &isStopTime_);
	ImGui::SameLine();
	if (ImGui::Button(U8("時間切れにする")))
	{
		pTimeLimit_->SetRemainTime(0.0f);
	}

	//スコア
	ImGui::Separator();
	ImGui::Text(U8("スコア %d  キル %d  最大コンボ %d"), pScore_->GetScore(), pScore_->GetKillCount(), pScore_->GetMaxCombo());

	//敵の湧き
	if (pSpawner_)
	{
		ImGui::Separator();
		const SpawnPhase& phase = pSpawner_->GetCurrentPhase();
		ImGui::Text(U8("敵 %d / %d  補充 %.1f秒  突き型 %.0f%%"),
			static_cast<int>(pEnemies_->size()), phase.maxEnemies, phase.interval, phase.yariRate * 100.0f);
		ImGui::Checkbox(U8("湧きを止める"), &isStopSpawn_);
	}

	ImGui::End();
}

void GameSceneDebugGui::DrawSoundWindow()
{
	SoundManager& sound = SoundManager::GetInstance();
	const Vector3& listenerPos = sound.GetListenerPos();
	const Vector3& right = sound.GetListenerRight();

	ImGui::Begin(U8("サウンド"));

	//聞く位置と向き
	ImGui::Text(U8("聞く位置 (%.0f, %.0f, %.0f)"), listenerPos.x, listenerPos.y, listenerPos.z);
	const VECTOR dxRight = GetCameraRightVector();
	ImGui::Text(U8("右向き   (%.2f, %.2f, %.2f)"), right.x, right.y, right.z);
	ImGui::Text(U8("DxLib    (%.2f, %.2f, %.2f)"), dxRight.x, dxRight.y, dxRight.z);

	//聞く位置のまわりで試しに鳴らす
	ImGui::SeparatorText(U8("試しに鳴らす(敵被弾)"));
	const Vector3 forward = right.Cross(Vector3(0.0f, 1.0f, 0.0f));
	const auto playAt = [&](const Vector3& offset) { sound.PlaySe3D(SoundManager::SeType::EnemyHit, listenerPos + offset); };
	if (ImGui::Button(U8("左"))) playAt(right * -kDebugSoundOffset);
	ImGui::SameLine();
	if (ImGui::Button(U8("右"))) playAt(right * kDebugSoundOffset);
	ImGui::SameLine();
	if (ImGui::Button(U8("前"))) playAt(forward * kDebugSoundOffset);
	ImGui::SameLine();
	if (ImGui::Button(U8("前・遠く"))) playAt(forward * kDebugSoundFarOffset);

	//鳴っている3Dの音
	ImGui::SeparatorText(U8("鳴っている3Dの音"));
	const auto infos = sound.GetSe3DDebugInfos();
	if (infos.empty())
	{
		ImGui::TextDisabled(U8("なし"));
	}
	else if (ImGui::BeginTable("se3d", kSoundColumnNum, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn(U8("種類"));
		ImGui::TableSetupColumn(U8("距離"));
		ImGui::TableSetupColumn(U8("min / max"));
		ImGui::TableSetupColumn(U8("音量(0-255)"));
		ImGui::TableSetupColumn(U8("左右(-10000-10000)"));
		ImGui::TableHeadersRow();

		for (const auto& info : infos)
		{
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("%s", ToSeName(info.type));
			ImGui::TableNextColumn();
			ImGui::Text("%.0f", (info.pos - listenerPos).Length());
			ImGui::TableNextColumn();
			ImGui::Text("%.0f / %.0f", info.minDistance, info.maxDistance);
			ImGui::TableNextColumn();
			ImGui::Text("%d", info.volume);
			ImGui::TableNextColumn();
			ImGui::Text("%d", info.pan);
		}
		ImGui::EndTable();
	}

	ImGui::End();
}

void GameSceneDebugGui::DrawAttackWindow()
{
	if (!pAttackManager_) return;

	ImGui::Begin(U8("敵の攻撃"));

	//全体のクールタイムの残りをゲージで見せる
	ImGui::SeparatorText(U8("全体のクールタイム"));
	const float coolTime = pAttackManager_->GetCoolTime();
	const float maxCoolTime = pAttackManager_->GetMaxCoolTime();
	const float rate = maxCoolTime > 0.0f ? coolTime / maxCoolTime : 0.0f;
	char overlay[32];
	snprintf(overlay, sizeof(overlay), "%.2f / %.2f", coolTime, maxCoolTime);
	ImGui::ProgressBar(rate, ImVec2(-1.0f, 0.0f), overlay);

	//攻撃権の持ち主。いれば赤、いなくてクールタイムも明けていれば緑
	const auto pOwner = pAttackManager_->GetAttackOwner();
	if (pOwner)
	{
		ImGui::TextColored(kWaitColor, U8("攻撃権: %s が攻撃中"), pOwner->GetDebugName().c_str());
	}
	else if (pAttackManager_->IsReadyAttack())
	{
		ImGui::TextColored(kReadyColor, U8("攻撃権: なし(渡せる)"));
	}
	else
	{
		ImGui::TextColored(kWaitColor, U8("攻撃権: なし(クールタイム中)"));
	}

	//誰がいつ攻撃を始めたか。間隔がクールタイムより短ければ赤で出す
	ImGui::SeparatorText(U8("攻撃を始めた記録(新しい順)"));
	const auto& logs = pAttackManager_->GetLogs();
	if (logs.empty())
	{
		ImGui::TextDisabled(U8("なし"));
	}
	else if (ImGui::BeginTable("attackLog", kAttackLogColumnNum, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
	{
		ImGui::TableSetupColumn(U8("敵"));
		ImGui::TableSetupColumn(U8("時刻"));
		ImGui::TableSetupColumn(U8("前からの間隔"));
		ImGui::TableHeadersRow();

		for (const auto& log : logs)
		{
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("%s", log.name.c_str());
			ImGui::TableNextColumn();
			ImGui::Text("%.2f", log.time);
			ImGui::TableNextColumn();
			if (log.interval < 0.0f)
			{
				ImGui::TextDisabled("-");
			}
			else if (log.interval < maxCoolTime - kIntervalEpsilon)
			{
				ImGui::TextColored(kWaitColor, "%.2f", log.interval);
			}
			else
			{
				ImGui::Text("%.2f", log.interval);
			}
		}
		ImGui::EndTable();
	}

	ImGui::End();
}

std::shared_ptr<EnemyBase> GameSceneDebugGui::FindCameraTarget() const
{
	auto pBoss = pBoss_.lock();
	if (pBoss && !pBoss->IsDead()) return pBoss;

	std::shared_ptr<EnemyBase> pNearest;
	float nearestDistSq = FLT_MAX;
	for (auto& pEnemy : *pEnemies_)
	{
		if (pEnemy->IsDead()) continue;
		const float distSq = (pEnemy->GetPos() - pPlayer_->GetPos()).LengthSq();
		if (distSq < nearestDistSq)
		{
			nearestDistSq = distSq;
			pNearest = pEnemy;
		}
	}
	return pNearest;
}
