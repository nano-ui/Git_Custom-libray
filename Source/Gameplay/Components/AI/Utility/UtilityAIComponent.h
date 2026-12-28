#pragma once
#include "Gameplay\Components\Base\Component.h"
#include "UtilityTypes.h"
#include <unordered_map>
#include <functional>
#include <string>

class JsonSerializer;
class GuiInspector;
class ShapeRenderer;
struct ID3D11DeviceContext;

constexpr size_t NO_ACTION_ID = 0;	//未選択ID
constexpr float SELECT_SCORE_THRESHOLD = 0.0f;	//超えたら選ばれる基準

class UtilityAIComponent : public Component
{
public:
	//コンストラクタ
	UtilityAIComponent();

	//デストラクタ
	~UtilityAIComponent()override;

	//初期化処理
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override;

	//描画処理
	void Render(ID3D11DeviceContext* context)override {}

	//デバッグ描画
	void RenderDebug(ShapeRenderer* renderer)override {}

	//Gui処理
	void RenderGui()override;

	//JSON保存用変数登録
	void SetupSerialization(JsonSerializer* serializer)override;

	//インスペクター項目登録
	void SetupInspector(GuiInspector* inspector)override;

public:
	//行動の登録
	size_t RegisterAction(const std::string& action_name);

	//必須条件の追加
	void AddRequirements(size_t action_id, std::string condition_name, const std::function<float()>& evaluation_function);

	//ボーナス条件の追加
	void AddBonus(size_t action_id, std::string condition_name, const std::function<float()>& evaluation_function);

	//候補の全削除
	void Clear();

	//コールバック関数の登録
	void RegisterCallback(const std::function<void(size_t)>& callback_function);

	//行動の重み設定
	void SetWeight(size_t action_id, float weight);

public:
	//判断の決め手となった条件名の取得（デバッグ表示や、頭上の表示に使う）
	std::string GetDecisionReason()const;

public:
	//設計情報の設定
	void SetUtilitySettings(const UtilitySettings& settings);

	//設定情報の取得
	UtilitySettings GetUtilitySettings()const;

	//現在の行動名の取得
	std::string GetCurrentActionName()const;

	//現在の行動IDの取得
	size_t GetCurrentActionId()const;

	//評価回数の取得（評価が行われたかを外から知るため）
	size_t GetEvaluationCount()const { return evaluation_count; }

	//登録順の行動IDの一覧を取得（読み取り専用）
	const std::vector<size_t>& GetActionOrder()const { return hash_id_list; }

	//行動の取得（読み取り専用。見つからなければ nullptr）
	const UtilityAction* FindAction(size_t action_id)const;

private:
	float time_spent_thinking;										//思考時間
	float spent_random_thinking;									//1回目と2回目の判断の間を、どれだけ長くするか
	size_t current_action_id;										//現在の行動ID
	std::vector<size_t> hash_id_list;								//ハッシュIDリスト
	std::function<void(size_t)> select_action_function;				//選択された行動関数
	UtilitySettings utility_settings;								//設計情報
	std::unordered_map<size_t, UtilityAction> utility_action_map;	//行動候補の辞書
	size_t evaluation_count;	//評価回数（評価のたびに1増える）
	bool is_ones;				//最初の判断が終わったか
};