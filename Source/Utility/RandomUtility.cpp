#include "RandomUtility.h"

#include <random>

namespace
{
	static std::mt19937& GetEngine()
	{
		static std::mt19937 engine(std::random_device{}());   // 最初の1回だけここが実行される
		return engine;                                         // 2回目以降は同じ engine を返す
	}
}

//Float型のランダム値
float RandomUtility::RandomFloat(float min_limit, float max_limit)
{
	if (min_limit > max_limit)return min_limit;
	std::uniform_real_distribution<float>dist(min_limit, max_limit);	//一様分布
	return dist(GetEngine());											//乱数の値
}

//Int型のランダム値
int RandomUtility::RandomInt(int min_limit, int max_limit)
{
	if (min_limit > max_limit)return min_limit;
	std::uniform_int_distribution<int>dist(min_limit, max_limit);
	return dist(GetEngine());
}

//種の設定
void RandomUtility::SetSeed(uint32_t seed)
{
	GetEngine().seed(seed);
}
