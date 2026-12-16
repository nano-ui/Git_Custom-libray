#pragma once
#include "Gameplay\Components\Base\Component.h"
#include "Engine\Core\Log\RingBuffer.h"

#include <memory>
#include <string>
#include <unordered_map>

class UtilityAIComponent;

//ユーティリティAIの判断を可視化するデバッグ部品
//ユーティリティAIはこの部品の存在を知らない（付けなければ記録も描画も一切動かない）
class UtilityAIDebugComponent : public Component
{
public:
	//コンストラクタ
	UtilityAIDebugComponent();

	//デストラクタ
	~UtilityAIDebugComponent()override;

	//初期化処理
	void Initialize()override;

	//更新処理（評価が行われたときだけ履歴を記録する）
	void Update(float elapsed_time)override;

	//Gui処理
	void RenderGui()override;

public:
	//対象のユーティリティAIを設定
	void SetUtilityAiComponent(std::shared_ptr<UtilityAIComponent> utility_ai);

	//判断の決め手となった条件名の取得（頭上の表示などにも使える）
	std::string GetDecisionReason()const;

private:
	//履歴の記録
	void RecordHistory(const UtilityAIComponent& utility_ai);

	//判断の内訳の描画（なぜ選んだか）
	void RenderBreakdown(const UtilityAIComponent& utility_ai);

	//切り替わりの境目の描画（いつ変わるか）
	void RenderThreshold(const UtilityAIComponent& utility_ai);

	//スコアの履歴の描画（どう変わってきたか）
	void RenderHistory(const UtilityAIComponent& utility_ai);

	//全行動の最高スコアを取得（except_id の行動は除く）
	static float GetBestScore(const UtilityAIComponent& utility_ai, size_t except_id);

private:
	static constexpr size_t HISTORY_CAPACITY = 120;						//履歴の最大数（更新間隔1秒なら2分ぶん）

	std::weak_ptr<UtilityAIComponent> utility_ai_component;				//対象のユーティリティAI
	size_t last_evaluation_count;										//前回記録したときの評価回数
	std::unordered_map<size_t, RingBuffer<float>> score_history;		//行動IDごとのスコア履歴
	RingBuffer<size_t> selected_history{ HISTORY_CAPACITY };			//各記録時点で選ばれていた行動ID
};