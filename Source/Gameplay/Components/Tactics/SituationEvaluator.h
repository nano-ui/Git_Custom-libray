#pragma once
#include "Gameplay\Components\Base\Component.h"

#include <memory>
#include <vector>

class GameObject;

class SituationEvaluator : public Component 
{
public:
	//コンストラクタ
	SituationEvaluator();

	//デストラクタ
	~SituationEvaluator()override;

	//初期化
	void Initialize()override;

	//更新処理
	void Update(float elapsed_time)override {}

public:
	//GameObjectを利用したスコア計算
	void ObjectsScoreCalculation(const std::vector<GameObject*>& game_objects, const std::vector<GameObject*>& target_objects);

	//敵の状態評価処理
	void EnemysScoreCalculation(const std::vector<GameObject*>& enemys);

public:
	//平均HPスコア取得
	float GetAverageHpScore()const { return average_hp_score; }

	//瀕死スコア取得
	float GetDyingScore()const { return dying_score; }

	//生存スコアを取得
	float GetActiveScore()const { return activ_score; }

	//対象のHPスコアの取得
	float GetTargetHpScore()const { return target_hp_score; }

	//ヘイトの分散率スコアの取得
	float GetHateDispersionRateScore()const { return hate_dispersion_rate_score; }

	//距離スコアを取得
	float GetDistanceScore()const { return distance_score; }

	//敵との正面ベクトルスコアを取得
	float GetFrontVectorScore()const { return front_vector_score; }

private:
	//平均HPの割合を算出
	void AverageHp(const std::vector<GameObject*>& game_objects);

	//部隊の瀕死人数・生存人数を算出
	void MortalityRate(const std::vector<GameObject*>& game_objects);

	//ヘイトの分散率を算出
	void HateDispersionRate(const std::vector<GameObject*>& game_objects);

	//敵の平均HPの割合を算出
	void EnemyAverageHp(const std::vector<GameObject*>& enemys);

	//距離スコアを算出
	void DistanceScoreCalculation(const std::vector<GameObject*>& my_objects, const std::vector<GameObject*>& target_objects);

	//正面ベクトルスコアを算出
	void FrontVectorCalculation(const std::vector<GameObject*>& my_objects, const std::vector<GameObject*>& target_objects);

private:
	float average_hp_score;				//平均HPのスコア
	float dying_score;					//瀕死スコア
	float activ_score;					//生存スコア
	float target_hp_score;				//対象のHPスコア
	float hate_dispersion_rate_score;	//ヘイトの分散率スコア
	float distance_score;				//距離のスコア
	float front_vector_score;			//正面ベクトルスコア
};

