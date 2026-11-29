#pragma once
#include "Weapon.h"
class Pistol :public Weapon
{
public:
	/// <summary>
	/// 使うモデルのパス
	/// </summary>
	static const wchar_t* GetModelPath();

	Pistol();
	virtual~Pistol();

	virtual void Init()override;
	virtual void Update()override;
	virtual void Draw()override;

	/// <summary>
	/// 撃てるかどうか
	/// </summary>
	bool CanShoot()const { return ammo_ > 0; }

	/// <summary>
	/// マガジンの弾を1発消費する
	/// </summary>
	void UseAmmo();

	/// <summary>
	/// リロードできるかどうか
	/// </summary>
	bool CanReload()const { return ammo_ < maxAmmo_ && reserveAmmo_ > 0; }

	/// <summary>
	/// 予備弾からマガジンに補充する
	/// </summary>
	void Reload();

	/// <summary>
	/// マガジンの弾数の取得
	/// </summary>
	int GetAmmo()const { return ammo_; }

	/// <summary>
	/// マガジンの最大弾数の取得
	/// </summary>
	int GetMaxAmmo()const { return maxAmmo_; }

	/// <summary>
	/// 予備弾の取得
	/// </summary>
	int GetReserveAmmo()const { return reserveAmmo_; }

	/// <summary>
	/// 弾数の設定
	/// </summary>
	/// <param name="maxAmmo">マガジンの最大弾数</param>
	/// <param name="reserveAmmo">予備弾数</param>
	void SetAmmo(int maxAmmo, int reserveAmmo);

	/// <summary>
	/// 持っている弾の合計から弾数を設定する(マガジンに詰められるだけ詰め、残りを予備にする)
	/// </summary>
	/// <param name="maxAmmo">マガジンの最大弾数</param>
	/// <param name="totalAmmo">マガジンと予備を合わせた弾数</param>
	void SetTotalAmmo(int maxAmmo, int totalAmmo);

	/// <summary>
	/// 弾の追加
	/// </summary>
	/// <param name="ammo">加える弾数</param>
	void AddReserveAmmo(int ammo);

	/// <summary>
	/// 銃口のワールド座標の取得
	/// </summary>
	/// <returns>銃口のワールド座標</returns>
	Vector3 GetMuzzlePos()const;

	/// <summary>
	/// 銃口でマズルフラッシュを再生する
	/// </summary>
	void PlayMuzzleFlash();

	/// <summary>
	/// 銃身が狙っている点を向くように武器の行列を回す
	/// </summary>
	/// <param name="target">狙っている点</param>
	/// <param name="maxAngle">回してよい最大の角度(ラジアン)</param>
	void AimAt(const Vector3& target, float maxAngle);

private:
	int ammo_ = 0;										//マガジンの弾数
	int maxAmmo_ = 0;									//マガジンの最大弾数
	int reserveAmmo_ = 0;								//予備弾数
};

