#pragma once
#include "PlayerStateBase.h"

class PlayerStateKnifeAttack :public PlayerStateBase
{
public:
	PlayerStateKnifeAttack(std::weak_ptr<Player> pPlayer);
	~PlayerStateKnifeAttack() = default;

	void Enter()  override;
	void Update() override;
	void Exit()   override;

private:

	//Œ»İ‰½’i–Ú‚©
	int currentCombo_ = 0;

	//Ÿ‚ÌƒRƒ“ƒ{‚Ö‚Ì“ü—Í‚ª—ˆ‚½‚©
	bool isNextCombo_ = false;
};

