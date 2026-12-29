#include "HateComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Editor\Inspector\GuiInspector.h"

#include <Windows.h>
#include <imgui.h>
#include <Engine\Core\MacroTracy.h>

namespace
{
	constexpr float DEFAULT_RATE = 0.0f;		//初期ヘイト値
	constexpr float DEFAULT_LIMIT_HATE = 1.0f;	//初期上限ヘイト値
	constexpr float DEFAULT_REMOVE_TIME = 3.0f;	//初期忘却時間
	constexpr float DEFAULT_LIMIT_TIME = 2.0f;	//初期上限時間
}

//コンストラクタ
HateComponent::HateComponent()
	: debug_top_hate_id(NOT_TARGET_ID)
	, debug_top_hate_value(DEFAULT_RATE)
	, decay_rate(DEFAULT_RATE)
	, limit_hate(DEFAULT_LIMIT_HATE)
	, remove_time(DEFAULT_REMOVE_TIME)
	, reach_limit_time(DEFAULT_LIMIT_TIME)
{
	BS_PROFILE_FUNCTION();

	SetComponentName(u8"ヘイト管理");
}

//デストラクタ
HateComponent::~HateComponent() = default;

//初期化処理
void HateComponent::Initialize()
{
	BS_PROFILE_FUNCTION();

	Component::Initialize();
	hate_table.clear();
	cached_top_hate_id = NOT_TARGET_ID;
	debug_top_hate_value = 0.0f;
}

//更新処理
void HateComponent::Update(float elapsed_time)
{
	BS_PROFILE_FUNCTION();

	//有効フラグと引数の検証
	if (!is_active)return;

	if (elapsed_time <= 0.0f)
	{
		OutputDebugStringA("[HateComponent::Update] 経過時間が0以下です。\n");
		return;
	}

	decay_rate = CalculateSecondRate(limit_hate, remove_time);

	if (!HasTarget())
	{
		cached_top_hate_id = NOT_TARGET_ID;
		debug_top_hate_value = DEFAULT_RATE;
		debug_top_hate_id = NOT_TARGET_ID;
		return;
	}

	//ヘイト値の減少
	float decay_amount = decay_rate * elapsed_time;

	for (auto it = hate_table.begin(); it != hate_table.end();)
	{
		it->second -= decay_amount;
		if (it->second <= 0.0f)
		{
			it = hate_table.erase(it);
		}
		else ++it;
	}

	float max_hate = 0.0f;
	uint32_t top_id = NOT_TARGET_ID;

	for (const auto& [id, hate]: hate_table)
	{
		if (max_hate < hate)
		{
			max_hate = hate;
			top_id = id;
		}
	}

	//監視数値の同期
	debug_top_hate_id = GetTopHateTargetId();
	debug_top_hate_value = max_hate;
	cached_top_hate_id = top_id;
}

//デバッグ描画処理
void HateComponent::RenderGui()
{
	BS_PROFILE_FUNCTION();

	Component::RenderGui();

	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DrawLinesFull))
	{
		ImGui::Text(u8"減衰量:%.2f", decay_rate);
		ImGui::DragFloat(u8"ヘイト上限", &limit_hate);
		ImGui::DragFloat(u8"忘却時間", &remove_time);
		ImGui::DragFloat(u8"制限ヘイト値に達するまでの時間", &reach_limit_time);
		ImGui::Text(u8"最大ヘイトID:%u", debug_top_hate_id);
		ImGui::Text(u8"最大ヘイト値:%.2f", debug_top_hate_value);
		if (ImGui::TreeNode(u8"ヘイトリスト一覧"))
		{
			if (hate_table.empty())
			{
				ImGui::Text(u8"対象無し");
			}
			else
			{
				for (const auto& [id, hate] : hate_table)
				{
					ImGui::Text(u8"ID: %u | ヘイト値: %.2f", id, hate);
				}
			}
			ImGui::TreePop();
		}
	}
}

//JSON保存用変数登録
void HateComponent::SetupSerialization(JsonSerializer* serializer)
{
	BS_PROFILE_FUNCTION();

	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"ヘイト上限", &limit_hate, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"忘却時間", &remove_time, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"制限ヘイト値に達するまでの時間", &reach_limit_time, SerializeTarget::Detail);
}

//GuiInspector専用のインスペクター項目登録
void HateComponent::SetupInspector(GuiInspector* inspector)
{
	BS_PROFILE_FUNCTION();

	Component::SetupInspector(inspector);
}

//ヘイト減少量の算出
float HateComponent::CalculateSecondRate(float limit, float time)
{
	if (time <= MIN_TIME)return DEFAULT_DECAY_RATE;
	return limit / time;
}

//ヘイト加算
void HateComponent::AddHate(uint32_t target_id, float hate)
{
	BS_PROFILE_FUNCTION();

	if (target_id == NOT_TARGET_ID)
	{
		return;
	}
	if (hate <= 0.0f)
	{
		return;
	}
	hate_table[target_id] += hate;
}

//上限付きヘイト加算
void HateComponent::AddCappedHate(uint32_t target_id, float elapsed_time)
{
	//ガード処理
	if (target_id == NOT_TARGET_ID)return;
	//登録済みか確認
	float& target_hate = hate_table[target_id];
	//上限に達しているか確認
	if (target_hate >= limit_hate)return;
	//加算量を計算
	float second_increase = CalculateSecondRate(limit_hate, reach_limit_time) + decay_rate;
	float add_hate = second_increase * elapsed_time;
	float hate = target_hate + add_hate;
	//上限の小さい方を設定
	if (hate > limit_hate)target_hate = limit_hate;
	else target_hate = hate;
}

//指定した上限までヘイトを加算（上限以上なら何もしない）
void HateComponent::AddCappedHate(uint32_t target_id, float elapsed_time, float limit)
{
	//ガード処理
	if (target_id == NOT_TARGET_ID || limit < 0)return;
	//登録済みか確認
	float& target_hate = hate_table[target_id];
	//上限に達しているか確認
	limit_hate = limit;
	if (target_hate >= limit_hate)return;
	//加算量を計算
	float second_increase = CalculateSecondRate(limit_hate, reach_limit_time) + decay_rate;
	float add_hate = second_increase * elapsed_time;
	float hate = target_hate + add_hate;
	//上限の小さい方を設定
	if (hate > limit_hate)target_hate = limit_hate;
	else target_hate = hate;
}

//最大ヘイト値ID取得
uint32_t HateComponent::GetTopHateTargetId()
{
	BS_PROFILE_FUNCTION();

	return cached_top_hate_id;
}

//ヘイト対象が存在するか判定
bool HateComponent::HasTarget() const
{
	BS_PROFILE_FUNCTION();

	return (!hate_table.empty());
}

//ヘイトテーブルの取得
const std::unordered_map<uint32_t, float>& HateComponent::GetHateTable()const
{
	return hate_table;
}

//指定IDのヘイト取得
float HateComponent::GetFindHate(uint32_t id)
{
	auto found = hate_table.find(id);
	if (found == hate_table.end())return static_cast<float>(NOT_TARGET_ID);
	return found->second;
}

//指定IDのヘイトを削除
void HateComponent::RemoveHate(uint32_t target_id)
{
	auto found = hate_table.find(target_id);
	if (found == hate_table.end())return;
	hate_table.erase(target_id);

	float max_hate = 0.0f;
	uint32_t top_id = NOT_TARGET_ID;
	for (const auto& [id, hate] : hate_table)
	{
		if (max_hate < hate)
		{
			max_hate = hate;
			top_id = id;
		}
	}
	cached_top_hate_id = top_id;
	debug_top_hate_id = top_id;
	debug_top_hate_value = max_hate;
}
