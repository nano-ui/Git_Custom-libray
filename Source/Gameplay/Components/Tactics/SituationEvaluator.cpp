#include "SituationEvaluator.h"
#include "Gameplay\GameObjects\GameObject.h"
#include "Gameplay\Components\Tactics\SquadManager.h"
#include "Gameplay\Components\Status\HealthComponent.h"
#include "Gameplay\Components\AI\HateComponent.h"
#include "Gameplay\Components\Transform\TransformComponent.h"
#include "Gameplay\Components\Sensor\VisionSensorComponent.h"
#include "Engine\Core\Log\Log.h"
#include "Utility\ConvertUtility.h"
#include <Engine\Core\MacroTracy.h>

//コンストラクタ
SituationEvaluator::SituationEvaluator()
{
	//コンポーネント名の設定と基底クラスの初期化
	SetComponentName(u8"戦況評価");
	Component::Initialize();

	//各スコアの初期値設定
	Initialize();
}

//デストラクタ
SituationEvaluator::~SituationEvaluator() = default;

//初期化
void SituationEvaluator::Initialize()
{
	average_hp_score = 0.0f;
	dying_score = 0.0f;
	activ_score = 0.0f;
	target_hp_score = 0.0f;
	hate_dispersion_rate_score = 0.0f;
	distance_score = 0.0f;
	front_vector_score = 0.0f;
}

//GameObjectを利用したスコア計算
void SituationEvaluator::ObjectsScoreCalculation(const std::vector<GameObject*>& game_objects, const std::vector<GameObject*>& target_objects)
{
	BS_PROFILE_FUNCTION();

	if (game_objects.empty())
	{
		Initialize();
		return;
	}
	if (target_objects.empty())
	{
		hate_dispersion_rate_score = 0.0f;
		distance_score = 0.0f;
		front_vector_score = 0.0f;
	}

	AverageHp(game_objects);
	MortalityRate(game_objects);
	HateDispersionRate(game_objects);
	EnemyAverageHp(target_objects);
	DistanceScoreCalculation(game_objects, target_objects);
	FrontVectorCalculation(game_objects, target_objects);
}

//敵の状態評価処理
void SituationEvaluator::EnemysScoreCalculation(const std::vector<GameObject*>& enemys)
{
	if (enemys.empty())
	{
		target_hp_score = 0.0f;
		return;
	}
	EnemyAverageHp(enemys);
}

//平均HPの割合を算出
void SituationEvaluator::AverageHp(const std::vector<GameObject*>& game_objects)
{
	BS_PROFILE_FUNCTION();

	float total_score = 0.0f;
	int valid_count = 0;
	for (int i = 0; i < game_objects.size(); ++i)
	{
		if (!game_objects[i] || !game_objects[i]->IsActive())continue;
		const std::shared_ptr<HealthComponent> health = game_objects[i]->GetComponent<HealthComponent>();
		if (!health)
		{
			LOG_WARNING({ u8"取得" }, u8"ゲームオブジェクトからHealthComponentが取得できませんでした");
			continue;
		}
		if (health->GetHealth() <= 0.0f)continue;
		valid_count++;
		float score = ConvertUtility::ConvertNormalized(health->GetHealth(), 0.0f, health->GetMaxHealth());
		total_score += score;
	}
	average_hp_score = (valid_count > 0) ? total_score / valid_count : 0.0f;
}

//部隊の瀕死人数・生存人数を算出
void SituationEvaluator::MortalityRate(const std::vector<GameObject*>& game_objects)
{
	BS_PROFILE_FUNCTION();

	int valid_count = 0;
	int dying_count = 0;
	for (int i = 0; i < game_objects.size(); ++i)
	{
		if (!game_objects[i] || !game_objects[i]->IsActive())continue;
		std::shared_ptr<HealthComponent> health = game_objects[i]->GetComponent<HealthComponent>();
		if (!health)
		{
			LOG_WARNING({ u8"取得" }, u8"ゲームオブジェクトからHealthComponentが取得できませんでした");
			continue;
		}
		if (health->GetHealth() <= 0.0f || health->GetMaxHealth() <= 0.0f)continue;
		valid_count++;
		float ratio = health->GetHealth() / health->GetMaxHealth();
		constexpr float dying_rate = 0.3f;
		if (ratio <= dying_rate) dying_count++;
	}
	dying_score = ConvertUtility::ConvertNormalized(static_cast<float>(dying_count), 0.0f, static_cast<float>(valid_count));
	const size_t member_count = SquadManager::Instance().GetMaxMemberCount();
	activ_score = (member_count > 0) ? ConvertUtility::ConvertNormalized(static_cast<float>(valid_count), 0.0f, static_cast<float>(member_count)) : 0.0f;
}

//ヘイトの分散率を算出
void SituationEvaluator::HateDispersionRate(const std::vector<GameObject*>& game_objects)
{
	BS_PROFILE_FUNCTION();

	if (game_objects.empty())
	{
		hate_dispersion_rate_score = 0.0f;
		return;
	}
	int valid_count = 0;
	float total_hate = 0.0f;
	float top_hate = 0.0f;
	const std::shared_ptr<HateComponent> hate_component = SquadManager::Instance().GetAlliesHate();
	if (!hate_component)
	{
		hate_dispersion_rate_score = 0.0f;
		return;
	}
	for (int i = 0; i < game_objects.size(); ++i)
	{
		if (!game_objects[i] || !game_objects[i]->IsActive())continue;
		valid_count++;
		float hate = hate_component->GetFindHate(game_objects[i]->GetObjectId());
		if (hate >= top_hate)top_hate = hate;
		total_hate += hate;
	}
	if (total_hate < 0.0f || top_hate == 0.0f || valid_count <= 1)
	{
		hate_dispersion_rate_score = 0.0f;
		return;
	}
	float rate = top_hate / total_hate;
	float average_hate = total_hate / valid_count;
	hate_dispersion_rate_score = ConvertUtility::ConvertNormalized(average_hate, rate, 1.0f);
}

//敵の平均HPの割合を算出
void SituationEvaluator::EnemyAverageHp(const std::vector<GameObject*>& enemys)
{
	BS_PROFILE_FUNCTION();

	float total_score = 0.0f;
	int valid_count = 0;
	for (int i = 0; i < enemys.size(); ++i)
	{
		if (!enemys[i] || !enemys[i]->IsActive())continue;
		const std::shared_ptr<HealthComponent> health = enemys[i]->GetComponent<HealthComponent>();
		if (!health)
		{
			LOG_WARNING({ u8"取得" }, u8"ゲームオブジェクトからHealthComponentが取得できませんでした");
			continue;
		}
		if (health->GetHealth() <= 0.0f)continue;
		valid_count++;
		float score = ConvertUtility::ConvertInverseNormalized(health->GetHealth(), 0.0f, health->GetMaxHealth());
		total_score += score;
	}
	target_hp_score = (valid_count > 0) ? total_score / valid_count : 0.0f;
}

//距離スコアを算出
void SituationEvaluator::DistanceScoreCalculation(const std::vector<GameObject*>& my_objects, const std::vector<GameObject*>& target_objects)
{
	BS_PROFILE_FUNCTION();

	//最短距離の探索
	GameObject* min_object = nullptr;
	float min_distance_sq = FLT_MAX;
	float max_distance_sq = FLT_MIN;
	for (int i = 0; i < my_objects.size(); ++i)
	{
		if (!my_objects[i] || !my_objects[i]->IsActive())continue;
		std::shared_ptr<TransformComponent> transform = my_objects[i]->GetComponent<TransformComponent>();
		if (!transform)continue;
		DirectX::XMFLOAT3 my_pos = transform->GetPosition();
		for (int target = 0; target < target_objects.size(); ++target)
		{
			if (!target_objects[target] || !target_objects[target]->IsActive())continue;
			std::shared_ptr<TransformComponent> target_transform = target_objects[target]->GetComponent<TransformComponent>();
			if (!target_transform)continue;
			DirectX::XMFLOAT3 target_pos = target_transform->GetPosition();
			float dx = my_pos.x - target_pos.x;
			float dz = my_pos.z - target_pos.z;
			float distance_sq = (dx * dx) + (dz * dz);
			if (distance_sq < min_distance_sq)
			{
				min_distance_sq = distance_sq;
				min_object = my_objects[i];
			}
			if (distance_sq > max_distance_sq)max_distance_sq = distance_sq;
		}
	}

	//正規化
	if (min_distance_sq == FLT_MAX)
	{
		distance_score = 0.0f;
		return;
	}
	float min_distance = std::sqrtf(min_distance_sq);
	std::shared_ptr<VisionSensorComponent> sensor = min_object->GetComponent<VisionSensorComponent>();
	if (!sensor)
	{
		float max_distance = std::sqrtf(max_distance_sq);
		distance_score = ConvertUtility::ConvertInverseNormalized(min_distance, 0.0f, max_distance);
		return;
	}
	distance_score = ConvertUtility::ConvertInverseNormalized(min_distance, 0.0f, sensor->GetViewDistance());
}

//正面ベクトルスコアを算出
void SituationEvaluator::FrontVectorCalculation(const std::vector<GameObject*>& my_objects, const std::vector<GameObject*>& target_objects)
{
	BS_PROFILE_FUNCTION();

	//ガード処理
	if (my_objects.empty() || target_objects.empty())
	{
		front_vector_score = 0.0f;
		return;
	}
	float total_dot = 0.0f;
	int valid_count = 0;

	//基準となる正面ベクトルの取得
	for (int i = 0; i < target_objects.size(); ++i)
	{
		if (!target_objects[i] || !target_objects[i]->IsActive())continue;
		std::shared_ptr<TransformComponent> transform = target_objects[i]->GetComponent<TransformComponent>();
		if (!transform)continue;
		DirectX::XMFLOAT3 pos = transform->GetPosition();
		DirectX::XMFLOAT3 rot = transform->GetRotation();
		float front_x = std::sinf(rot.y);
		float front_z = std::cosf(rot.y);
		for (int l = 0; l < my_objects.size(); ++l)
		{
			if (!my_objects[l] || !my_objects[l]->IsActive())continue;
			std::shared_ptr<TransformComponent> my_transform = my_objects[l]->GetComponent<TransformComponent>();
			if (!my_transform)continue;
			DirectX::XMFLOAT3 my_pos = my_transform->GetPosition();
			float dx = my_pos.x - pos.x;
			float dz = my_pos.z - pos.z;
			float distance = (dx * dx) + (dz * dz);
			static constexpr float EPSILON = 1e-6f;
			if (distance <= EPSILON)continue;
			float inv_dist = 1.0f / std::sqrtf(distance);
			float dir_x = inv_dist * dx;
			float dir_z = inv_dist * dz;
			float dot = front_x * dir_x + front_z * dir_z;
			total_dot += dot;
			valid_count++;
		}
	}
	if (valid_count <= 0)
	{
		front_vector_score = 0.0f;
		return;
	}
	float average_dot = total_dot / valid_count;
	static constexpr float MIN_DOT = -1.0f;
	static constexpr float MAX_DOT = 1.0f;
	front_vector_score = ConvertUtility::ConvertInverseNormalized(average_dot, MIN_DOT, MAX_DOT);
}
