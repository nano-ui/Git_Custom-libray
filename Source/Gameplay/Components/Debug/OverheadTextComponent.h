#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>
#include <string>

class TransformComponent;
class ShapeRenderer;
class JsonSerializer;

//頭上に文字を出すデバッグ用の部品
class OverheadTextComponent : public Component
{
public:
	//コンストラクタ
	OverheadTextComponent();

	//デストラクタ
	~OverheadTextComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//デバッグ描画
	void RenderDebug(ShapeRenderer* renderer)override;

	//Gui表示
	void RenderGui()override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//頭の位置の元になる Transform の設定
	void SetTransformComponent(std::shared_ptr<TransformComponent> transform);

	//表示する文字の設定（空の文字なら何も出さない）
	void SetText(const std::string& new_text);

private:
	std::weak_ptr<TransformComponent> transform_component;	//持ち主の Transform

private:
	std::string text;	//表示する文字
	float head_height;	//足元から文字を出す位置までの高さ
};