#pragma once
#include "Engine\Core\Log\Log.h"

#include <DirectXMath.h>
#include <algorithm>
#include <cstdint>
#include <string_view>
#include <string>

struct HWND__;

class ConvertUtility
{
public:
	//NDC座標に変換
	 static DirectX::XMFLOAT2 ConvertNDC(float width, float height, DirectX::XMFLOAT2 target_pos);

	 //論理座標に変換
	 static DirectX::XMFLOAT2 ConvertScreenToLogical(DirectX::XMFLOAT2 screen_pos, DirectX::XMFLOAT2 screen_size, DirectX::XMFLOAT2 logical_size, HWND__* hwnd);

	 //相対パス変換
	 static std::string ConvertRelativePath(const std::string& path, const std::string& base = "");

	 //パス文字列の正規化
	 static std::string NormalizationOfPathStrings(const std::string& path);

	 //0.0f～1.0fの間に変換
	 template<typename T>
	 static float ConvertNormalized(const T& current_value, const T& min_value, const T& max_value)
	 {
		 float value = static_cast<float>(current_value);
		 float max_val = static_cast<float>(max_value);
		 float min_val = static_cast<float>(min_value);
		 if (max_val < min_val)
		 {
			 LOG_WARNING({ u8"設定" }, u8"最大値が最小値未満です。(最大値:%f 最小値:%f)", max_val, min_val);
			 return 0.0f;
		 }
		 float ratio = (value - min_val) / (max_val - min_val);
		 ratio = std::clamp(ratio, 0.0f, 1.0f);
		 return ratio;
	 }

	 template<typename T>
	 static float ConvertInverseNormalized(const T& current_value, const T& min_value, const T& max_value)
	 {
		 float max_val = static_cast<float>(max_value);
		 float min_val = static_cast<float>(min_value);
		 if (max_val < min_val)
		 {
			 LOG_WARNING({ u8"設定" }, u8"最大値が最小値未満です。(最大値:%f 最小値:%f)", max_val, min_val);
			 return 0.0f;
		 }
		 return 1.0f - ConvertNormalized(current_value, min_value, max_value);
	 }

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

