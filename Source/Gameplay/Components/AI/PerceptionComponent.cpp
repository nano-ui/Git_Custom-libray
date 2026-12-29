#include "PerceptionComponent.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Gameplay\GameObjects\GameObjectTag.h"
#include "Gameplay\GameObjects\ObjectManager.h"
#include "Gameplay\Components\Sensor\VisionSensorComponent.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Serialization\JsonSerializer.h"
#include "Engine\Core\Log\Log.h"

#include <imgui.h>

namespace
{
	constexpr float DEFAULT_PERECPTION_LIMIT = 1.0f;
}

//コンストラクタ
PerceptionComponent::PerceptionComponent()
{
	SetComponentName(u8"知覚コンポーネント");
	perception_limit = DEFAULT_PERECPTION_LIMIT;
	Initialize();
}

//デストラクタ
PerceptionComponent::~PerceptionComponent() = default;

//初期化処理
void PerceptionComponent::Initialize()
{
	target_tag = GameObjectTag::None;
}

//更新処理
void PerceptionComponent::Update(float elapsed_time)
{
	auto sensor = vision_sensor.lock();
	if (!sensor)
	{
		LOG_WARNING({ u8"設定" }, u8"視界の持ち主の設定ができませんでした");
		return;
	}
	auto my_hate = hate.lock();
	if (!my_hate)
	{
		LOG_WARNING({ u8"設定" }, u8"ヘイトの持ち主の設定ができませんでした");
		return;
	}

	for (const auto& obj : ObjectManager::Instance().GetGameObjects())
	{
		if (!obj || !obj->IsActive())
		{
			LOG_WARNING({ u8"存在",u8"設定" }, u8"オブジェクトが存在しません");
			continue;
		}
		if (obj->HasTag(target_tag))
		{
			auto transform = obj->GetComponent<TransformComponent>();
			if (!transform)
			{
				LOG_WARNING({ u8"設定" }, u8"対象オブジェクトに TransformComponent が存在しません");
				continue;
			}
			DirectX::XMFLOAT3 pos = transform->GetPosition();
			uint32_t target_id = obj->GetObjectId();

			if (sensor->IsTargetInSight(pos))
			{
				my_hate->AddCappedHate(target_id, elapsed_time, perception_limit);
			}
		}
	}
}

//Gui処理
void PerceptionComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		constexpr float DRAG_SPEED = 0.1f;
		constexpr float LIMIT_MIN = 0.0f;
		ImGui::DragFloat(u8"知覚制限", &perception_limit, DRAG_SPEED, LIMIT_MIN);
	}
}

//JSON保存用変数登録
void PerceptionComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"知覚制限", &perception_limit, SerializeTarget::Detail);
}