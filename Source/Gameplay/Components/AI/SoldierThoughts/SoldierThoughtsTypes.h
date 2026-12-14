#pragma once

inline const std::string solder_thouger = u8"現在の思考";	//兵士の思考

//兵士の思考種別
enum class SolderThougths
{
	None,		//無し
	Attack,		//攻める
	Withdraw,	//退く
};