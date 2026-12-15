#pragma once
#include <functional>
#include <vector>
#include <string>

//条件情報
struct UtilityCondition
{
	std::string condition_name;					//条件名
	std::function<float()> evaluation_funtion;	//評価関数
	float latest_score;							//最新のスコア

	//コンストラクタ
	UtilityCondition()
	{
		condition_name = "";
		evaluation_funtion = {};
		latest_score = -1.0f;
	}
};

//行動候補情報
struct UtilityAction
{
	std::string action_name;							//行動名
	size_t action_id;									//行動ID
	std::vector<UtilityCondition> required_conditions;	//必須条件群
	std::vector<UtilityCondition> bonus_conditions;		//ボーナス条件群
	float weight;										//重み
	float latest_score;									//最新のスコア

	//デバッグ表示用：最新の評価時の内訳
	float latest_required_score;	//必須条件の積
	float latest_bonus_score;		//ボーナス条件の合計（維持ボーナスは含まない）
	float latest_inertia_score;		//維持ボーナス（評価時に現在の行動だった場合のみ値が入る）


	//コンストラクタ
	UtilityAction()
	{
		action_name = "";
		action_id = 0;
		required_conditions = {};
		bonus_conditions = {};
		weight = 1.0f;
		latest_score = -1.0f;
		latest_required_score = 0.0f;
		latest_bonus_score = 0.0f;
		latest_inertia_score = 0.0f;
	}
};

//AI全体の設計情報
struct UtilitySettings
{
	float evaluate_interval;	//更新時間
	float inertia_bonus;		//維持ボーナス
	bool notify_on_change_only;	//変化フラグ

	//コンストラクタ
	UtilitySettings()
	{
		evaluate_interval = 5.0f;
		inertia_bonus = 0.1f;
		notify_on_change_only = false;
	}
};