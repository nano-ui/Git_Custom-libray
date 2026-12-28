#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>

class JsonSerializer;
class HateComponent;

//情報伝達
class HearsayComponent : public Component
{
public:
	//コンストラクタ
	HearsayComponent();

	//デストラクタ
	~HearsayComponent();

	//初期化
	void Initialize()override;

	//更新
	void Update(float elapsed_time)override;

	//Gui表示
	void RenderGui()override;

	//JSON保存
	void SetupSerialization(JsonSerializer* serializer)override;

private:

};

