#pragma once
#include "PlayerStateBase.h"
class PlayerStateReload :public PlayerStateBase
{
public:
	PlayerStateReload(std::weak_ptr<Player> pPlayer);
	~PlayerStateReload() = default;

	void Enter()  override;
	void Update() override;
	void Exit()   override;

private:
	//歩きリロードを再生中かどうか
	bool isWalkReload_ = false;

	//リロードの終わりの音を鳴らしたか
	bool isEndSePlayed_ = false;
};

