#include "TargetSelectorComponent.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Gameplay\GameObjects\Character\Character.h"
#include "Gameplay\GameObjects\ObjectManager.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\Sensor\SquadSensorComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Editor\Inspector\GuiInspector.h"
#include "Engine\Core\Log\Log.h"
#include "Utility\RandomUtility.h"

#include <imgui.h>

namespace
{
	constexpr float MIN_RANDOM = 0.0f;
	constexpr float MAX_RANDOM = 1.0f;
}

//コンストラクタ
TargetSelectorComponent::TargetSelectorComponent()
{
	SetComponentName(u8"対象検索コンポーネント");
	Initialize();
}

//デストラクタ
TargetSelectorComponent::~TargetSelectorComponent() = default;

//初期化処理
void TargetSelectorComponent::Initialize()
{
	Reset();
	target_id = NOT_TARGET_ID;
	concentration_ratio = 0.5f;
	selection_interval = 0.0f;
	min_random_interval = MIN_RANDOM;
	max_random_interval = MAX_RANDOM;
}

//更新処理
void TargetSelectorComponent::Update(float elapsed_time)
{
	//ガード処理
	std::shared_ptr<TransformComponent> transform = target_transform.lock();
	std::shared_ptr<HateComponent> hate = hate_component.lock();
	if (!hate)return;
	bool has_target = hate->HasTarget();
	//相手がいない、または待ち時間が終わったら選び直す
	if (selection_interval <= 0.0f || target_id == NOT_TARGET_ID)
	{
		target_id = SelectTarget();
		selection_interval = RandomUtility::RandomFloat(min_random_interval, max_random_interval);
	}
	else
	{
		selection_interval -= elapsed_time;
	}
	
	//ヘイト対象が存在しない場合のリセット処理
	if (!has_target)
	{
		Reset();
		return;
	}

	//座標を更新
	transform = SearchHateTarget(target_id);
	if (!transform)
	{
		Reset();
		return;
	}
	target_transform = transform;
}

//Gui処理
void TargetSelectorComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float LIMIT_MIN = 0.0f;
		constexpr float LIMIT_MAX = 1.0f;
		ImGui::Text(u8"ヘイト対象のID:%u", target_id);
		ImGui::Text(u8"選び直す間隔:%.2f", selection_interval);
		ImGui::DragFloat(u8"集中の割合:%.2f", &concentration_ratio, DRAG_SPEED, LIMIT_MIN, LIMIT_MAX);
		ImGui::DragFloat(u8"最小ランダム間隔:%.2f", &min_random_interval, DRAG_SPEED, LIMIT_MIN);
		ImGui::DragFloat(u8"最大ランダム間隔:%.2f", &max_random_interval, DRAG_SPEED, LIMIT_MIN);
	}
}

//JSON保存用変数登録
void TargetSelectorComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"集中の割合", &concentration_ratio, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"最小ランダム間隔", &min_random_interval, SerializeTarget::Detail);
	serializer->RegisterVariable(u8"最大ランダム間隔", &max_random_interval, SerializeTarget::Detail);
}

//GuiInspector専用のインスペクター項目登録
void TargetSelectorComponent::SetupInspector(GuiInspector* inspector)
{
	Component::SetupInspector(inspector);
}

//リセット
void TargetSelectorComponent::Reset()
{
	target_transform.reset();
	health_component.reset();
	target_id = NOT_TARGET_ID;
}

//ヘイトコンポーネントを設定
void TargetSelectorComponent::SetHateComponent(std::shared_ptr<HateComponent> hate)
{
	hate_component = hate;
}

//ヘイトコンポーネントの取得
std::shared_ptr<HateComponent> TargetSelectorComponent::GetHateComponent() const
{
	if (!hate_component.lock())
	{
		return nullptr;
	}
	return hate_component.lock();
}

//HealthComponentを取得
std::shared_ptr<HealthComponent> TargetSelectorComponent::GetHealthComponent() const
{
	if (!health_component.lock())return nullptr;
	return health_component.lock();
}

//行列コンポーネントを設定
void TargetSelectorComponent::SetTargetTransform(std::shared_ptr<TransformComponent> transform)
{
	target_transform = transform;
}

//SquadSensorComponentを設定
void TargetSelectorComponent::SetSquadSensorComponent(std::shared_ptr<SquadSensorComponent> squad_sensor)
{
	squad_sensor_component = squad_sensor;
}

//行列コンポーネントの取得
std::shared_ptr<TransformComponent> TargetSelectorComponent::GetTransformComponent() const
{
	if (!target_transform.lock())
	{
		return nullptr;
	}
	return target_transform.lock();
}

//IDを入れて、相手がいるかを返す
bool TargetSelectorComponent::IsTargetId(uint32_t& id) const
{
	id = target_id;
	return(id != NOT_TARGET_ID);
}

//狙っている相手を取得
uint32_t TargetSelectorComponent::GetTargetId() const
{
	return target_id;
}

//ヘイト対象を検索して座標コンポーネントを取得
std::shared_ptr<TransformComponent> TargetSelectorComponent::SearchHateTarget(uint32_t search_id)
{
	//オブジェクト一覧の走査
	for (const auto& obj : ObjectManager::Instance().GetGameObjects())
	{
		//有効性とIDの一致判定
		if (!obj || !obj->IsActive())continue;
		if (obj->GetObjectId() != search_id)continue;
		health_component = obj->GetComponent<HealthComponent>();
		if (!health_component.lock())continue;
		if (health_component.lock()->GetHealth() <= 0.0f)
		{
			hate_component.lock()->RemoveHate(search_id);
			continue;
		}

		//座標コンポーネントの取得
		std::shared_ptr<TransformComponent> transform = obj->GetComponent<TransformComponent>();
		if (!transform)return nullptr;
		return transform;
	}
	return nullptr;
}

//対象が狙っている相手を取得
std::shared_ptr<TargetSelectorComponent> TargetSelectorComponent::GetPersonSubjectTargeting()const
{
	//オブジェクト一覧の走査
	for (const auto& obj : ObjectManager::Instance().GetGameObjects())
	{
		//有効性とIDの一致判定
		if (!obj || !obj->IsActive())continue;
		if (obj->GetObjectId() != target_id)continue;
		std::shared_ptr<TargetSelectorComponent> target_selector = obj->GetComponent<TargetSelectorComponent>();
		return target_selector;
	}
	return nullptr;
}

//対象選択
uint32_t TargetSelectorComponent::SelectTarget()
{
	//ガード処理
	std::shared_ptr<HateComponent> hate = hate_component.lock();
	if (!hate)return NOT_TARGET_ID;
	//SquadSensorComponentがあれば使用する
	std::shared_ptr<SquadSensorComponent> squad_sensor = squad_sensor_component.lock();
	bool is_sensor = (squad_sensor) ? true : false;
	//変数の準備
	uint32_t top_id = NOT_TARGET_ID;
	float top_point = 0.0f;
	//ヘイト表を参考に狙う対象IDを決める
	for (const auto& [id, hate_point] : hate->GetHateTable())
	{
		int aim_count = (is_sensor) ? squad_sensor->GetTargetCount(id) : 0;
		float point = hate_point * (1.0f + static_cast<float>(aim_count) * concentration_ratio);
		if (point > top_point)
		{
			top_id = id;
			top_point = point;
		}
	}
	return top_id;
}
