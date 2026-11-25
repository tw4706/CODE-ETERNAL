#pragma once
#include "PlayerStateBase.h"

/// <summary>
/// R‚èó‘Ô
/// ‹¯‚ñ‚Å‚¢‚é“G‚Ì‹ß‚­‚ÅR‚èƒ{ƒ^ƒ“‚ğ‰Ÿ‚·‚Æ“ü‚é
/// “G‚Ü‚Å‘–‚èŠñ‚Á‚Ä‚©‚çR‚é
/// </summary>
class PlayerStateKick :public PlayerStateBase
{
public:
	PlayerStateKick(std::weak_ptr<Player> pPlayer);
	~PlayerStateKick() = default;

	void Enter()  override;
	void Update() override;
	void Exit()   override;

private:
	/// <summary>
	/// ‘–‚èŠñ‚è‚ÌXV
	/// </summary>
	void UpdateRunToTarget();

	/// <summary>
	/// ‘–‚èŠñ‚è‚ğ‚â‚ß‚ÄR‚è‚ğn‚ß‚é
	/// </summary>
	void StartKickAttack();

	//‘–‚èŠñ‚è’†‚©‚Ç‚¤‚©
	bool isApproaching_ = true;

	//‘–‚èŠñ‚è‚ğn‚ß‚Ä‚©‚ç‚ÌŠÔ
	float approachTime_ = 0.0f;
};
