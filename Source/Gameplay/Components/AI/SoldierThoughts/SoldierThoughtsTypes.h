#pragma once
#include <string>

inline const std::string soldier_thouger = u8"現在の思考";	//兵士の思考

//兵士の思考種別
enum class SoldierThougths
{
	None,		//無し
	Attack,		//攻める
	Withdraw,	//退く
};