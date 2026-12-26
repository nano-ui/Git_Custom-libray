#pragma once
#include <string>

inline const std::string soldier_thouger = u8"現在の思考";	//兵士の思考
inline const std::string withdraw_thouger = u8"逃げる思考";	//逃げる思考
inline const std::string has_metting_point_key = u8"合流先";
inline const std::string metting_point_position_key = u8"合流先の座標";

//兵士の思考種別
enum class SoldierThougths
{
	None,			//無し
	Attack,			//攻める
	Withdraw,		//退く
	Circumvention,	//回り込み
};

//兵士の逃げる思考種別
enum class SoldierWithdrawThoughts
{
	None,		//無し
	WaitAndSee,	//様子見
	Desperate,	//必死
};