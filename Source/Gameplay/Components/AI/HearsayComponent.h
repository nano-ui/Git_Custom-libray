#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>

class JsonSerializer;
class HateComponent;
class SquadSensorComponent;

//情報伝聞
class HearsayComponent : public Component
{
public:
	//コンストラクタ
	HearsayComponent();

	//デストラクタ
	~HearsayComponent()override;

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

public:
	//HateComponentの設定
	void SetHateComponent(std::shared_ptr<HateComponent> component);

	//SquadSensorComponentの設定
	void SetSquadSensorComponent(std::shared_ptr<SquadSensorComponent> component);

private:
	std::weak_ptr<HateComponent> hate_component;						//ヘイト部品
	std::weak_ptr<SquadSensorComponent> squad_sensor_component;			//部隊の感覚器の部品

private:
	float limit_ratio;	//制限の割合
};

