#include "GameSceneDebugDraw.h"
#include "DebugRenderer.h"
#include "Enemy/EnemyBase.h"
#include "Enemy/EnemyAttackManager.h"
#include <DxLib.h>
#include <cmath>

namespace
{
	//デバッググリッドのサイズ
	constexpr int kGridSize = 200;

	//デバッググリッドの間隔
	constexpr int kGridInterval = 20;

	//音のイベントのデバッグ表示を残す時間と、円の分割数・床から浮かせる高さ
	constexpr float kNoiseDebugTime = 1.0f;
	constexpr int kNoiseDebugDivision = 32;
	constexpr float kNoiseDebugHeight = 5.0f;
	constexpr float kNoiseDebugSphereRadius = 10.0f;

	//攻撃権の印を首からどれだけ上に出すかと、印の大きさ
	constexpr float kAttackMarkHeight = 30.0f;
	constexpr float kAttackOwnerRadius = 12.0f;
	constexpr float kAttackWaitRadius = 8.0f;
}

void GameSceneDebugDraw::UpdateNoise(const NoiseBoard& noiseBoard, float deltaTime)
{
	for (const auto& noise : noiseBoard.GetNoises())
	{
		noiseDebugs_.push_back({ noise, kNoiseDebugTime });
	}

	for (auto& noiseDebug : noiseDebugs_)
	{
		noiseDebug.time -= deltaTime;
	}
	std::erase_if(noiseDebugs_, [](const NoiseDebug& noiseDebug) { return noiseDebug.time <= 0.0f; });
}

void GameSceneDebugDraw::DrawNoise() const
{
	DebugRenderer& debug = DebugRenderer::GetInstance();

	for (const auto& noiseDebug : noiseDebugs_)
	{
		const NoiseBoard::Noise& noise = noiseDebug.noise;

		//種類で色を変える(足音は緑、行動は黄、銃声は赤)
		unsigned int color = GetColor(255, 220, 0);
		if (noise.type == NoiseBoard::NoiseType::Footstep) color = GetColor(0, 255, 120);
		if (noise.type == NoiseBoard::NoiseType::Gunshot) color = GetColor(255, 60, 60);

		//届く距離の円
		const Vector3 center(noise.pos.x, noise.pos.y + kNoiseDebugHeight, noise.pos.z);
		for (int i = 0; i < kNoiseDebugDivision; ++i)
		{
			const float angle0 = DX_TWO_PI_F * i / kNoiseDebugDivision;
			const float angle1 = DX_TWO_PI_F * (i + 1) / kNoiseDebugDivision;
			const Vector3 start = center + Vector3(std::cos(angle0), 0.0f, std::sin(angle0)) * noise.radius;
			const Vector3 end = center + Vector3(std::cos(angle1), 0.0f, std::sin(angle1)) * noise.radius;
			debug.Line(start, end, color, DebugCategory::Noise);
		}

		//音の位置
		debug.Sphere(center, kNoiseDebugSphereRadius, color, true, DebugCategory::Noise);
	}
}

void GameSceneDebugDraw::DrawGrid() const
{
	DebugRenderer& debug = DebugRenderer::GetInstance();
	unsigned int gridColor = GetColor(100, 100, 100);	//グレー
	unsigned int centerLineColor = GetColor(255, 0, 0); //中心線は赤

	//X軸方向の線
	for (int x = -kGridSize; x <= kGridSize; x += kGridInterval)
	{
		Vector3 start{ static_cast<float>(x), 0.0f, static_cast<float>(-kGridSize) };
		Vector3 end{ static_cast<float>(x), 0.0f, static_cast<float>(kGridSize) };

		unsigned int color = (x == 0) ? centerLineColor : gridColor;
		debug.Line(start, end, color, DebugCategory::Grid);
	}

	//Z軸方向の線
	for (int z = -kGridSize; z <= kGridSize; z += kGridInterval)
	{
		Vector3 start{ static_cast<float>(-kGridSize), 0.0f, static_cast<float>(z) };
		Vector3 end{ static_cast<float>(kGridSize), 0.0f, static_cast<float>(z) };

		unsigned int color = (z == 0) ? centerLineColor : gridColor;
		debug.Line(start, end, color, DebugCategory::Grid);
	}
}

void GameSceneDebugDraw::DrawAttack(const EnemyAttackManager& attackManager, const std::vector<std::shared_ptr<EnemyBase>>& enemies, const Vector3& playerPos) const
{
	DebugRenderer& debug = DebugRenderer::GetInstance();
	if (!debug.IsEnabled(DebugCategory::EnemyAttack)) return;

	const unsigned int ownerColor = GetColor(255, 40, 40);	//持ち主は赤
	const unsigned int waitColor = GetColor(255, 0, 255);	//攻撃権待ちは紫

	const std::shared_ptr<EnemyBase> pOwner = attackManager.GetAttackOwner();

	for (const auto& pEnemy : enemies)
	{
		//ボスは攻撃権の対象外
		if (pEnemy->IsBoss()) continue;

		const Vector3 neckPos = pEnemy->GetNeckPos();
		const Vector3 markPos = neckPos + Vector3(0.0f, kAttackMarkHeight, 0.0f);

		//持ち主は頭の上に赤い球と、プレイヤーへの赤い線
		if (pEnemy == pOwner)
		{
			debug.Sphere(markPos, kAttackOwnerRadius, ownerColor, true, DebugCategory::EnemyAttack);
			const Vector3 target = playerPos + Vector3(0.0f, neckPos.y - pEnemy->GetPos().y, 0.0f);
			debug.Line(neckPos, target, ownerColor, DebugCategory::EnemyAttack);
			continue;
		}

		//自分の攻撃の条件はそろっているのに、攻撃権がもらえず待っている敵は紫の球
		const EnemyAIContext& bb = pEnemy->GetBlackboard();
		const bool isReady = bb.isAlert && bb.canSeePlayer && bb.distanceToPlayer < pEnemy->GetParam().attackRange &&
			bb.attackCooldown <= 0.0f && !bb.isPlayerGrabbed && !bb.isAttacking;
		if (isReady)
		{
			debug.Sphere(markPos, kAttackWaitRadius, waitColor, true, DebugCategory::EnemyAttack);
		}
	}

	//画面左上に、持ち主と全体のクールタイムを出す
	if (pOwner)
	{
		debug.Text(ownerColor, L"攻撃権: %hs", pOwner->GetDebugName().c_str());
	}
	else
	{
		debug.Text(GetColor(255, 255, 255), L"攻撃権: なし  全体CT %.2f", attackManager.GetCoolTime());
	}
}
