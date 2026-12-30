#pragma once
#include "Gameplay\Components\Base\Component.h"
#include "Gameplay\Components\AI\SoldierThoughts\SoldierThoughtsTypes.h"
#include <memory>
#include <unordered_map>
#include <string>

class OverheadTextComponent;
class JsonSerializer;
class Blackboard;
class UtilityAIComponent;
class SituationBattleComponent;

class SoldierThoughtsComponent : public Component
{
public:
	//コンストラクタ
	SoldierThoughtsComponent();

	//デストラクタ
	~SoldierThoughtsComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

private:
	//思考の枠組みの設定
	void SetupThoughts();

	//逃げる思考
	SoldierWithdrawThoughts DecideWithdrawThoughts();

	//頭上の表示を今の思考に合わせて更新する
	void UpdateOverheadText();

	//今の思考から、頭上に出す言葉を選ぶ
	const std::string& DecideThoughtText()const;

public:
	//UtilityAIComponentの設定
	void SetUtilityAiComponent(std::shared_ptr<UtilityAIComponent> utility_ai);

	//SituationBattleComponentの設定
	void SetSituationBattleComponent(std::shared_ptr<SituationBattleComponent> situation);

	//Blackboardの設定
	void SetBlackboard(std::shared_ptr<Blackboard> board);

	//現在の思考を取得
	int GetCurrentThougths()const;

	//現在の逃げる思考を取得
	int GetWithdrawThoughts()const;

	//頭上の表示の設定
	void SetOverheadTextComponent(std::shared_ptr<OverheadTextComponent> component);

private:
	std::weak_ptr<Blackboard> blackboard_component;				//ブラックボード
	std::weak_ptr<UtilityAIComponent> utility_ai_component;		//ユーティリティAI
	std::weak_ptr<SituationBattleComponent> battle_situation;	//戦闘場面
	std::weak_ptr<OverheadTextComponent> overhead_text_component;	//頭上の表示

private:
	std::unordered_map<size_t, SoldierThougths> thougths_map;	//思考の辞書
	SoldierThougths current_thougths;							//現在の思考
	SoldierWithdrawThoughts withdraw_thoughts;					//逃げる思考
	float turn_away_ratoi;										//背を向けて逃げる閾値
	float circumvention_weight;									//回り込みの重み
	float limit_attack;											//攻撃の下限値

private:
	std::string attack_text;			//攻める（決め手が下の3つ以外）
	std::string attack_behind_text;		//攻める（決め手：背面度）
	std::string attack_together_text;	//攻める（決め手：周囲の味方の割合）
	std::string attack_finish_text;		//攻める（決め手：対象の体力）
	std::string circumvention_text;		//回り込む
	std::string wait_and_see_text;		//退く（様子見）
	std::string desperate_text;			//退く（必死）
};

