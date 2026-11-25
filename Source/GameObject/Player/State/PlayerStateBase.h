#pragma once
#include "StateBase.h"
#include <memory>

class Player;
class PlayerStateBase :public StateBase
{
public:
	PlayerStateBase(std::weak_ptr<Player> pPlayer);
	virtual ~PlayerStateBase() = default;

	/// <summary>
	/// 入力に合わせて移動を行う
	/// </summary>
	/// <param name="speedRate">速度の倍率</param>
	/// <param name="isMoveDir">進行方向を向くかどうか</param>
	void MoveInput(float speedRate = 1.0f, bool isMoveDir = false);

protected:

	/// <summary>
	/// 条件に合わせて元のステートに戻る
	/// </summary>
	void ReturnState();

	std::weak_ptr<Player> pPlayer_; //プレイヤーの弱参照
};
