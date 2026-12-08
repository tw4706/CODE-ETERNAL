#include "Physics.h"
#include "HitCheck.h"
#include "Collidable.h"
#include "Collider/SphereCollider.h"
#include "Collider/CapsuleCollider.h"
#include "Collider/PolygonCollider.h"
#include "Component/MoveComponent.h"
#include <DxLib.h>
#include <cmath>
#include <cassert>

namespace
{

	//床とみなす法線のYの値
	constexpr float kFloorNormalY = 0.6f;

	//登れる段差の高さ
	constexpr float kStepHeight = 30.0f;

	//押し出しの最大回数
	constexpr int kMaxPushIteration = 4;

	//コライダーの種類の数
	constexpr int kColliderTypeNum = static_cast<int>(ColliderType::Num);

	//球と球
	std::optional<HitInfo> CheckSphereSphere(const Collider& a, const Collider& b)
	{
		const auto& sphereA = static_cast<const SphereCollider&>(a);
		const auto& sphereB = static_cast<const SphereCollider&>(b);
		return HitCheck::SphereSphereHit(sphereA.GetPos(), sphereA.GetRadius(),
			sphereB.GetPos(), sphereB.GetRadius());
	}

	//球とカプセル
	std::optional<HitInfo> CheckSphereCapsule(const Collider& a, const Collider& b)
	{
		const auto& sphere = static_cast<const SphereCollider&>(a);
		const auto& capsule = static_cast<const CapsuleCollider&>(b);

		//カプセルの芯の上で球に一番近い点を中心にした球として判定する
		Vector3 closest = HitCheck::ClosestPointOnSegment(sphere.GetPos(), capsule.GetWorldA(), capsule.GetWorldB());
		return HitCheck::SphereSphereHit(sphere.GetPos(), sphere.GetRadius(), closest, capsule.GetRadius());
	}

	//カプセルとカプセル
	std::optional<HitInfo> CheckCapsuleCapsule(const Collider& a, const Collider& b)
	{
		const auto& capsuleA = static_cast<const CapsuleCollider&>(a);
		const auto& capsuleB = static_cast<const CapsuleCollider&>(b);

		//お互いの芯の上で最も近い2点を中心にした球同士として判定する
		Vector3 closestA;
		Vector3 closestB;
		HitCheck::ClosestPointsSegmentSegment(capsuleA.GetWorldA(), capsuleA.GetWorldB(),
			capsuleB.GetWorldA(), capsuleB.GetWorldB(), closestA, closestB);
		return HitCheck::SphereSphereHit(closestA, capsuleA.GetRadius(), closestB, capsuleB.GetRadius());
	}

	//線分を芯に持つ半径radiusの形とポリゴンの判定
	//カプセルはそのまま、球は長さ0のカプセルとして扱う
	std::optional<HitInfo> CheckSegmentPolygon(const Vector3& segA, const Vector3& segB, float radius, const PolygonCollider& polygon)
	{
		//トータルの押し出し量
		Vector3 totalPush = { 0.0f, 0.0f, 0.0f };
		//床に当たったかどうか
		bool isFloorHit = false;

		for (int iteration = 0; iteration < kMaxPushIteration; iteration++)
		{
			//ずらした芯
			const Vector3 a = segA + totalPush;
			const Vector3 b = segB + totalPush;

			MV1_COLL_RESULT_POLY_DIM result = MV1CollCheck_Capsule(polygon.GetModelHandle(), -1,
				a.ToDxlibVector(), b.ToDxlibVector(), radius);

			//上端と下端で小さいほうを求める
			float segY = (std::min)(a.y, b.y) - radius;

			//ポリゴンの床と壁の枚数を数える変数
			int wallNum = 0;
			int floorNum = 0;

			//一番深くめり込んでいる壁の情報
			float maxWallDepth = 0.0f;
			Vector3 wallPushDir;

			//一番深くめり込んでいる床の情報
			float maxFloorDepth = 0.0f;
			Vector3 floorPushDir;

			//押し出しベクトル
			Vector3 pushVec = { 0.0f,0.0f,0.0f };

			for (int i = 0; i < result.HitNum; i++)
			{
				//法線の向きで床か壁かを判定しカウントする
				if (result.Dim[i].Normal.y < kFloorNormalY)
				{
					wallNum++;

					//芯とポリゴンの距離を求める
					float distance = Segment_Triangle_MinLength_Square(a.ToDxlibVector(), b.ToDxlibVector(),
						result.Dim[i].Position[0], result.Dim[i].Position[1], result.Dim[i].Position[2]);

					//距離の2乗→距離→めり込み量
					float depth = radius - std::sqrt(distance);

					//押し出す向きは法線を水平にしたもの
					Vector3 dir = result.Dim[i].Normal;
					dir.y = 0.0f;
					dir = dir.Normalize();

					//真下を向いた天井などで向きが決まらない場合はスキップ
					if (dir.LengthSq() < 0.0001f) continue;

					//今までで一番深ければ覚えておく
					if (depth > maxWallDepth)
					{
						maxWallDepth = depth;
						wallPushDir = dir;
					}
				}
				else
				{
					floorNum++;

					//カプセルの位置(X,Z)でそのポリゴンのyがいくつになるかを計算している
					float polygonHeight = result.Dim[i].Position[0].y - (result.Dim[i].Normal.x * (a.x - result.Dim[i].Position[0].x) +
						result.Dim[i].Normal.z * (a.z - result.Dim[i].Position[0].z)) / result.Dim[i].Normal.y;

					//足元より高いポリゴンの場合は飛ばす
					if (polygonHeight - segY > kStepHeight)continue;

					//芯とポリゴンの距離を求める
					float distance = Segment_Triangle_MinLength_Square(a.ToDxlibVector(), b.ToDxlibVector(),
						result.Dim[i].Position[0], result.Dim[i].Position[1], result.Dim[i].Position[2]);

					//距離の2乗→距離→めり込み量
					float depth = radius - std::sqrt(distance);

					//押し出す向きは法線を水平にしたもの
					Vector3 dir = result.Dim[i].Normal;
					dir.x = 0.0f;
					dir.z = 0.0f;
					dir = dir.Normalize();

					//真下を向いた天井などで向きが決まらない場合はスキップ
					if (dir.LengthSq() < 0.0001f) continue;

					//今までで一番深ければ覚えておく
					if (depth > maxFloorDepth)
					{
						maxFloorDepth = depth;
						floorPushDir = dir;
					}
				}
			}

			//解放
			MV1CollResultPolyDimTerminate(result);

			//押し戻し処理
			if (maxWallDepth > 0.0f)
			{
				pushVec += wallPushDir * maxWallDepth;
			}
			if (maxFloorDepth > 0.0f)
			{
				pushVec += floorPushDir * maxFloorDepth;
			}

			//０以下の場合はめり込んでいないので終了
			if (pushVec.LengthSq() <= 0.0f)break;

			//トータル押し出し量に加算
			totalPush += pushVec;

			if (maxFloorDepth > 0.0f)
			{
				isFloorHit = true;
			}
		}

		std::optional<HitInfo>hit;

		if (totalPush.LengthSq() > 0.0f)
		{
			HitInfo info;
			info.normal = totalPush.Normalize();
			info.depth = totalPush.Length();
			info.isFloorHit =isFloorHit;
			hit = info;
		}

		return hit;
	}

	//球とポリゴン
	std::optional<HitInfo> CheckSpherePolygon(const Collider& a, const Collider& b)
	{
		const auto& sphere = static_cast<const SphereCollider&>(a);
		const auto& polygon = static_cast<const PolygonCollider&>(b);
		return CheckSegmentPolygon(sphere.GetPos(), sphere.GetPos(), sphere.GetRadius(), polygon);
	}

	//カプセルとポリゴン
	std::optional<HitInfo> CheckCapsulePolygon(const Collider& a, const Collider& b)
	{
		const auto& capsule = static_cast<const CapsuleCollider&>(a);
		const auto& polygon = static_cast<const PolygonCollider&>(b);
		return CheckSegmentPolygon(capsule.GetWorldA(), capsule.GetWorldB(), capsule.GetRadius(), polygon);
	}

	//ポリゴンとポリゴン
	//ポリゴンはステージなどの動かないものにしか使わないので判定しない
	std::optional<HitInfo> CheckPolygonPolygon(const Collider&, const Collider&)
	{
		return std::nullopt;
	}

	//当たり判定関数の型
	using HitFunc = std::optional<HitInfo>(*)(const Collider& a, const Collider& b);

	//[Aの種類][Bの種類]で使う判定関数の表
	//if文で書いてしまうとコードが長くなってしまうため関数ポインタとして書き換えた
	const HitFunc kHitFuncTable[kColliderTypeNum][kColliderTypeNum] =
	{
		//    　Sphere              Capsule               Polygon
		{ CheckSphereSphere,  CheckSphereCapsule,   CheckSpherePolygon },
		{ nullptr,            CheckCapsuleCapsule,  CheckCapsulePolygon },
		{ nullptr,            nullptr,              CheckPolygonPolygon },
	};
}

void Physics::Entry(const std::shared_ptr<Collidable>& collidable)
{
	//二重登録を防ぐ
	for (const auto& registered : collidables_)
	{
		if (registered.lock() == collidable) return;
	}
	collidables_.push_back(collidable);
}

void Physics::Exit(const std::shared_ptr<Collidable>& collidable)
{
	std::erase_if(collidables_, [&](const std::weak_ptr<Collidable>& registered)
		{
			auto pCollidable = registered.lock();
			return !pCollidable || pCollidable == collidable;
		});
}

void Physics::Update()
{
	//当たっているコライダーのクリア
	hitColliders_.clear();

	//破棄されたオブジェクトを除外
	std::erase_if(collidables_, [](const std::weak_ptr<Collidable>& registered)
		{
			return registered.expired();
		});

	//判定対象
	struct Target
	{
		std::shared_ptr<Collidable> pCollidable;
		//フレームの最初に1回だけ取得しておく
		std::vector<Collider*> colliders;
	};

	//判定対象を集めてコライダーの位置を更新
	std::vector<Target> targets;
	for (const auto& registered : collidables_)
	{
		auto pCollidable = registered.lock();
		if (!pCollidable || pCollidable->IsDead()) continue;

		//移動コンポーネントの取得
		auto moveComponent = pCollidable->GetComponent<MoveComponent>();

		//移動コンポーネントを持っていて、動かないオブジェクトでなければ移動させる
		if (moveComponent != nullptr && !pCollidable->IsStatic())
		{
			if (moveComponent->UseGravity())
			{
				moveComponent->SetGrounded(false);
			}

			moveComponent->Update();
		}

		pCollidable->UpdateColliders();
		targets.push_back({ pCollidable, pCollidable->GetColliders() });
	}

	//全ペアの判定(同じオブジェクトが持つコライダー同士は判定しない)
	for (size_t i = 0; i < targets.size(); ++i)
	{
		for (size_t j = i + 1; j < targets.size(); ++j)
		{
			Collidable& a = *targets[i].pCollidable;
			Collidable& b = *targets[j].pCollidable;

			for (Collider* pA : targets[i].colliders)
			{
				//無効なコライダーは判定しない
				if (!pA->IsEnabled()) continue;

				for (Collider* pB : targets[j].colliders)
				{
					if (!pB->IsEnabled()) continue;

					std::optional<HitInfo> hit = CheckHit(*pA, *pB);
					if (!hit) continue;

					hitColliders_.insert(pA);
					hitColliders_.insert(pB);

					//Bから見た衝突情報は押し出し方向が逆になる
					HitInfo hitForB = *hit;
					hitForB.normal = -hitForB.normal;

					bool isStaticA = a.IsStatic();
					bool isStaticB = b.IsStatic();

					//動ける数をカウント
					int movableCount = !isStaticA + !isStaticB;

					//どちらかがトリガーなら押し出しはせず、通知だけ行う
					bool isTrigger = pA->IsTrigger() || pB->IsTrigger();

					if (!isTrigger && movableCount > 0)
					{
						//動けるオブジェクトの割合
						//2つなら0.5,1つなら1.0
						float rate = 1.0f / movableCount;

						float rateA = isStaticA ? 0.0f : rate;
						float rateB = isStaticB ? 0.0f : rate;

						a.SetPos(a.GetPos() + hit->normal * hit->depth * rateA);
						b.SetPos(b.GetPos() + hitForB.normal * hit->depth * rateB);

						//コライダーの更新
						a.UpdateColliders();
						b.UpdateColliders();
					}

					//両方に衝突を通知
					a.OnCollision(b, *pA, *pB, *hit);
					b.OnCollision(a, *pB, *pA, hitForB);
				}
			}
		}
	}
}

void Physics::DebugDraw() const
{
	const unsigned int hitColor = GetColor(255, 0, 0);
	const unsigned int normalColor = GetColor(0, 255, 0);
	const unsigned int triggerColor = GetColor(255, 255, 0);

	for (const auto& registered : collidables_)
	{
		auto pCollidable = registered.lock();
		if (!pCollidable || pCollidable->IsDead()) continue;

		for (Collider* pCollider : pCollidable->GetColliders())
		{
			//無効なコライダーは描画しない
			if (!pCollider->IsEnabled()) continue;

			//当たっていれば赤、トリガーは黄色、それ以外は緑
			unsigned int color = normalColor;
			if (hitColliders_.contains(pCollider))
			{
				color = hitColor;
			}
			else if (pCollider->IsTrigger())
			{
				color = triggerColor;
			}

			//デバッグ描画
			pCollider->DebugDraw(color);
		}
	}
}

std::optional<Physics::HitResult> Physics::Raycast(const Vector3& start, const Vector3& end, Collidable::Side ignoreSide) const
{
	//当たった結果
	std::optional<HitResult> hitResult;

	for (const auto& registered : collidables_)
	{
		//破棄されたオブジェクトは無視
		auto pCollidable = registered.lock();

		//生存していないオブジェクトは無視
		if (!pCollidable || pCollidable->IsDead()) continue;

		//無視する陣営なら判定しない
		if (pCollidable->GetSide() == ignoreSide) continue;
		for (Collider* pCollider : pCollidable->GetColliders())
		{
			//無効なコライダーとレイキャストの対象でないコライダーは判定しない
			if (!pCollider->IsEnabled() || !pCollider->IsRaycastTarget()) continue;

			Vector3 resultPos;

			if (pCollider->GetType() == ColliderType::Polygon)
			{
				//ポリゴンをキャストしてポリゴンのモデルハンドルを取得
				int handle = static_cast<const PolygonCollider&>(*pCollider).GetModelHandle();

				//Dxlibの関数で線分とポリゴンの判定を行う
				MV1_COLL_RESULT_POLY result = MV1CollCheck_Line(handle, -1, start.ToDxlibVector(), end.ToDxlibVector());

				//ヒットしていない場合はスキップ
				if (!result.HitFlag) continue;

				resultPos = result.HitPosition;
			}
			else if (pCollider->GetType() == ColliderType::Capsule)
			{
				//カプセルコライダーの情報の取得
				const auto& capsule = static_cast<const CapsuleCollider&>(*pCollider);
				Vector3 capsuleA = capsule.GetWorldA();
				Vector3 capsuleB = capsule.GetWorldB();
				float capsuleRadius = capsule.GetRadius();

				//線分とカプセルの判定を行う
				auto hitCapsule = HitCheck::SegmentCapsule(start, end, capsuleA, capsuleB, capsuleRadius);

				//ヒットしていない場合はスキップ
				if (!hitCapsule) continue;

				resultPos = *hitCapsule;
			}
			else if (pCollider->GetType() == ColliderType::Sphere)
			{
				//球コライダーの情報の取得
				const auto& sphere = static_cast<const SphereCollider&>(*pCollider);

				//線分と球の判定を行う
				auto hitSphere = HitCheck::SegmentSphere(start, end, sphere.GetPos(), sphere.GetRadius());

				//ヒットしていない場合はスキップ
				if (!hitSphere) continue;

				resultPos = *hitSphere;
			}
			else
			{
				continue;
			}

			//始点からの距離を計算
			float distance = (resultPos - start).Length();

			//今までのヒットより近ければ更新
			if (!hitResult || distance < hitResult->distance)
			{
				hitResult = HitResult{ pCollidable.get(), resultPos, distance, pCollider };
			}
		}
	}

	//結果を返す
	return hitResult;
}

std::optional<HitInfo> Physics::CheckHit(const Collider& a, const Collider& b)
{
	const int typeA = static_cast<int>(a.GetType());
	const int typeB = static_cast<int>(b.GetType());

	//表の左下(逆の組み合わせ)はAとBを入れ替えて判定する
	if (typeA > typeB)
	{
		//入れ替えて判定したので押し出し方向を反転してAから見た向きに戻す
		std::optional<HitInfo> hit = CheckHit(b, a);
		if (hit) hit->normal = -hit->normal;
		return hit;
	}

	HitFunc func = kHitFuncTable[typeA][typeB];

	//判定関数が登録されていない組み合わせ(表の書き忘れ)
	assert(func != nullptr && "コライダーの組み合わせの判定関数が登録されていません");
	if (!func) return std::nullopt;

	return func(a, b);
}
