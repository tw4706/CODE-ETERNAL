#pragma once
#include "PlayerStateBase.h"
class PlayerStateParry :public PlayerStateBase
{
public:
	PlayerStateParry(std::weak_ptr<Player> pPlayer);
	~PlayerStateParry() = default;

	void Enter()  override;
	void Update() override;
	void Exit()   override;

private:

	//パリィの受付フレーム
	int parryAcceptFrame_ = 0;

	//パリィが受付中かどうか
	bool isParryAccept_ = false;
};

