#include "RandomUtility.h"

#include <random>

namespace
{
	static std::mt19937* GetEngin()
	{
		//最初の1回だけ初期化
		std::random_device seed_gen;
		return &std::mt19937(seed_gen());
	}
}

//Float型のランダム値
float RandomUtility::RandomFloat(float min_limit, float max_limit)
{
	if (min_limit > max_limit)return 0.0f;
	std::uniform_real_distribution<float>dist(min_limit, max_limit);	//一様分布
	return dist(*GetEngin());											//乱数の値
}

//Int型のランダム値
int RandomUtility::RandomInt(int min_limit, int max_limit)
{
	if (min_limit > max_limit)return 0;
	std::uniform_int_distribution<int>dist(min_limit, max_limit);
	return dist(*GetEngin());
}

//種の設定
void RandomUtility::SetSeed(uint32_t seed)
{
	std::mt19937* engin = GetEngin();
	engin(seed);
}
