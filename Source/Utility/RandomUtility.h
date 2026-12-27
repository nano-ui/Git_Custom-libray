#pragma once
#include <cstdint>

namespace RandomUtility
{
	//Float型のランダム値
	float RandomFloat(float min_limit, float max_limit);

	//Int型のランダム値
	int RandomInt(int min_limit, int max_limit);

	//種の設定
	void SetSeed(uint32_t seed);
};

