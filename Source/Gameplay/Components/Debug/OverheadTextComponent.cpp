#include "OverheadTextComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Editor\Debug\DebugDrawUtility.h"
#include "Serialization\JsonSerializer.h"

#include <imgui.h>

namespace
{
	constexpr float DEFAULT_HEAD_HEIGHT = 2.2f;						//頭の上の高さの初期値
	constexpr ImU32 TEXT_COLOR = IM_COL32(255, 255, 255, 255);		//文字の色（白）
	constexpr float DRAG_SPEED = 0.05f;								//GUI で高さを変えるときの速さ
	constexpr float MIN_HEAD_HEIGHT = 0.0f;							//高さの下限
	constexpr float MAX_HEAD_HEIGHT = 10.0f;						//高さの上限
}

//コンストラクタ
OverheadTextComponent::OverheadTextComponent()
{
	SetComponentName(u8"頭上の表示");
	head_height = DEFAULT_HEAD_HEIGHT;
	Initialize();
}

//デストラクタ
OverheadTextComponent::~OverheadTextComponent() = default;

//初期化
void OverheadTextComponent::Initialize()
{
	Component::Initialize();
	text.clear();
}

//更新
void OverheadTextComponent::Update(float elapsed_time)
{
	//文字は判断が変わったときに SetText で受け取るので、ここでは何もしない
}

//デバッグ描画
void OverheadTextComponent::RenderDebug(ShapeRenderer* renderer)
{
	std::shared_ptr<TransformComponent> transform = transform_component.lock();
	if (!transform || text.empty())return;

	//足元の位置から、頭の上の高さだけ上げた位置に出す
	DirectX::XMFLOAT3 head_position = transform->GetPosition();
	head_position.y += head_height;
	DebugDrawUtility::WorldLabel(head_position, text.c_str(), TEXT_COLOR);
}

//Gui表示
void OverheadTextComponent::RenderGui()
{
	if (ImGui::CollapsingHeader(GetComponentName().c_str(), ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Text(u8"表示中の文字：%s", text.empty() ? u8"（なし）" : text.c_str());
		ImGui::DragFloat(u8"頭の高さ", &head_height, DRAG_SPEED, MIN_HEAD_HEIGHT, MAX_HEAD_HEIGHT);
	}
}

//JSON保存
void OverheadTextComponent::SetupSerialization(JsonSerializer* serializer)
{
	Component::SetupSerialization(serializer);
	serializer->RegisterVariable(u8"頭の高さ", &head_height, SerializeTarget::Detail);
}

//頭の位置の元になる Transform の設定
void OverheadTextComponent::SetTransformComponent(std::shared_ptr<TransformComponent> transform)
{
	transform_component = transform;
}

//表示する文字の設定
void OverheadTextComponent::SetText(const std::string& new_text)
{
	//同じ文字なら何もしない（評価は1秒ごとに通知されるので、同じ文字が何度も来る）
	if (text == new_text)return;
	text = new_text;
}