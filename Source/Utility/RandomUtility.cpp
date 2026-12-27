#include "RandomUtility.h"

#include <random>

namespace
{
	static std::mt19937 GetEngin()
	{
		//乱数生成器の初期化
		std::random_device seed_gen;
		return std::mt19937(seed_gen());
	}
}

//Float型のランダム値
float& RandomUtility::RandomFloat(float min_limit, float max_limit)
{
	// TODO: return ステートメントをここに挿入します
	std::uniform_real_distribution<float>dist(min_limit, max_limit);	//一様分布
	return &dist(GetEngin());											//乱数の値
}

//Int型のランダム値
int& RandomUtility::RandomInt(int min_limit, int max_limit)
{
	// TODO: return ステートメントをここに挿入します
}

//種の設定
void RandomUtility::SetSeed(int seed)
{

}
