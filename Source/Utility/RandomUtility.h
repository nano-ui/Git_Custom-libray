#pragma once

namespace RandomUtility
{
	//Float型のランダム値
	static float& RandomFloat(float min_limit, float max_limit);

	//Int型のランダム値
	static int& RandomInt(int min_limit, int max_limit);

	//種の設定
	static void SetSeed(int seed);
};

