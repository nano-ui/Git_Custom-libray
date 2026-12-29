#include "ConvertUtility.h"
#include "Engine\Core\Log\Log.h"

#include <Windows.h>
#include <filesystem>
#include <cctype>

//NDC座標に変換
DirectX::XMFLOAT2 ConvertUtility::ConvertNDC(float width, float height, DirectX::XMFLOAT2 target_pos)
{
	if (height <= 0.0f || width <= 0.0f)
	{
		LOG_WARNING({ u8"設定" }, u8"横幅または縦幅が0以下です(横幅:%f.2 縦幅:%f.2)", height, width);
		return { 0.0f,0.0f };
	}

	DirectX::XMFLOAT2 ndc = { 0.0f,0.0f };
	DirectX::XMFLOAT2 ratio = { 0.0f,0.0f };

	ratio.x = target_pos.x / width;			//画面の比率（0.0 ～ 1.0）への正規化
	ratio.x *= 2.0f;						//範囲を2倍に拡張（0.0 ～ 2.0）
	ndc.x = ratio.x - 1.0f;					//中央を原点にシフト（-1.0 ～ +1.0）

	ratio.y = target_pos.y / height;
	ratio.y *= 2.0f;
	ndc.y = 1.0f - ratio.y;

	return ndc;
}

//論理座標に変換
DirectX::XMFLOAT2 ConvertUtility::ConvertScreenToLogical(
	DirectX::XMFLOAT2 screen_pos,
	DirectX::XMFLOAT2 screen_size,
	DirectX::XMFLOAT2 logical_size,
	HWND__* hwnd)
{
	//スクリーン座標からクライアント座標への変換
	POINT point = { static_cast<LONG>(screen_pos.x),static_cast<LONG>(screen_pos.y) };
	if (!ScreenToClient(hwnd, &point))
	{
		LOG_WARNING({ u8"取得" }, u8"hwndがnullptrでした");
		return screen_pos;
	}

	//倍率 (scale) と余白 (offset) の計算
	if (logical_size.x > 0.0f && logical_size.y > 0.0f && screen_size.x > 0.0f && screen_size.y > 0.0f)
	{
		//比率の統一
		float scale_x = screen_size.x / logical_size.x;
		float scale_y = screen_size.y / logical_size.y;
		float scale = (std::min)(scale_x, scale_y);
		//中央寄せ
		DirectX::XMFLOAT2 offset = { 0.0f,0.0f };
		offset.x = (screen_size.x - logical_size.x * scale) * 0.5f;
		offset.y = (screen_size.y - logical_size.y * scale) * 0.5f;
		//クライアント座標から論理座標への逆算
		DirectX::XMFLOAT2 result_pos = { 0.0f,0.0f };
		result_pos.x = (static_cast<float>(point.x) - offset.x) / scale;
		result_pos.y = (static_cast<float>(point.y) - offset.y) / scale;
		return result_pos;
	}
	else return screen_pos;
}

//相対パス変換
std::string ConvertUtility::ConvertRelativePath(const std::string& path, const std::string& base)
{
	//ガード処理
	if (path.empty())
	{
		LOG_WARNING({ u8"引数" }, u8"引数の文字列が空です");
		return "";
	}
	//基準パスの確認
	std::filesystem::path current_path;
	std::error_code error;
	if (base.empty())
	{
		error.clear();
		current_path = std::filesystem::current_path(error);
		if (error || current_path.empty())
		{
			LOG_ERROR({ u8"変換" }, u8"%s", error.message().c_str());
			return path;
		}
	}
	else
	{
		current_path = base;
		error.clear();
		if (std::filesystem::is_regular_file(base, error))
		{
			if (current_path.has_parent_path())
			{
				current_path = current_path.parent_path();
			}
		}
		if (error || current_path.empty())
		{
			LOG_ERROR({ u8"変換" }, u8"%s", error.message().c_str());
			return path;
		}
	}
	//相対パスに変換
	std::filesystem::path relative_path;
	error.clear();
	relative_path = std::filesystem::relative(path, current_path, error);

	if (error || relative_path.empty())
	{
		LOG_ERROR({ u8"変換" }, u8"%s", error.message().c_str());
		return path;
	}
	return relative_path.generic_string();
}

//パス文字列の正規化
std::string ConvertUtility::NormalizationOfPathStrings(const std::string& path)
{
	//ガード処理
	if (path.empty())
	{
		LOG_WARNING({ u8"引数" }, u8"引数の文字列が空です");
		return "";
	}
	//構造整理と/に統一
	std::filesystem::path normaliza_path = path;
	normaliza_path = normaliza_path.lexically_normal();
	std::string result_path = normaliza_path.generic_string();

	//ASCII文字の小文字化
	std::transform(result_path.begin(), result_path.end(), result_path.begin(),
		[](unsigned char c)
		{
			return static_cast<char>(std::tolower(c));
		}
	);
	return result_path;
}
