#pragma once
#include <string_view>
#include <cstdint>

class ConvertHash
{
public:
	//文字列をビットに変換
	static constexpr uint32_t CalculateHash(std::string_view variable_name)
	{
		uint32_t hash_value = FNV_OFFSET_BASIC;

		for (char c : variable_name)
		{
			hash_value ^= static_cast<uint32_t>(static_cast<uint8_t>(c));
			hash_value *= FNV_PRIME;
		}
		return hash_value;
	}

private:
	static constexpr uint32_t FNV_OFFSET_BASIC = 2166136261u;	//ハッシュ計算のスタート地点
	static constexpr uint32_t FNV_PRIME = 16777619u;			//掛け合わせる素数
};