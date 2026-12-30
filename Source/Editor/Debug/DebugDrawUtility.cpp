#include "DebugDrawUtility.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
	//----- 色の自動生成 -----
	constexpr float GOLDEN_RATIO_CONJUGATE = 0.6180339887f;	//黄金比の小数部分（色相を均等にばらけさせる）
	constexpr float HUE_RANGE = 1.0f;						//色相の範囲（0〜1で一周）
	constexpr float INDEX_COLOR_SATURATION = 0.65f;			//自動生成する色の彩度
	constexpr float INDEX_COLOR_VALUE = 0.90f;				//自動生成する色の明るさ
	constexpr float OPAQUE_ALPHA = 1.0f;					//不透明

	//----- 共通の色 -----
	constexpr ImU32 BACKGROUND_COLOR = IM_COL32(40, 40, 40, 255);		//帯・目盛り・グラフの背景
	constexpr ImU32 HIGHLIGHT_COLOR = IM_COL32(255, 210, 80, 255);		//強調（金）
	constexpr ImU32 TEXT_COLOR = IM_COL32(220, 220, 220, 255);			//通常の文字
	constexpr ImU32 DIM_TEXT_COLOR = IM_COL32(150, 150, 150, 255);		//強調しない文字
	constexpr ImU32 CURRENT_VALUE_COLOR = IM_COL32(255, 255, 255, 255);	//今の値の印（白）
	constexpr ImU32 THRESHOLD_COLOR = IM_COL32(255, 80, 80, 255);		//境目の線（赤）
	constexpr ImU32 ARROW_COLOR = IM_COL32(255, 220, 60, 255);			//今の値から境目までの矢印（黄）
	constexpr ImU32 NEAREST_COLOR = IM_COL32(255, 220, 60, 255);		//強調する目盛りの枠（黄）
	constexpr ImU32 KEEP_ZONE_COLOR = IM_COL32(45, 120, 70, 255);		//今のまま続く範囲（緑）
	constexpr ImU32 STAY_ZONE_COLOR = IM_COL32(55, 60, 70, 255);		//変わらない範囲（灰）
	constexpr ImU32 SWITCH_ZONE_COLOR = IM_COL32(150, 45, 45, 255);		//切り替わる範囲（赤）
	constexpr ImU32 HOVER_LINE_COLOR = IM_COL32(255, 255, 255, 120);	//グラフのマウス位置の縦線

	//----- 大きさ（文字の大きさに対する倍率。文字サイズを変えても崩れないようにする） -----
	constexpr float HELP_WRAP_WIDTH_RATE = 25.0f;	//説明の折り返し幅
	constexpr float LABEL_WIDTH_RATE = 6.0f;		//左の名前の欄
	constexpr float LABEL_INDENT_RATE = 1.0f;		//目盛りの名前の字下げ
	constexpr float NUMBER_WIDTH_RATE = 3.0f;		//右の数字の欄
	constexpr float TEXT_PADDING_RATE = 0.4f;		//帯と数字の間
	constexpr float BAR_HEIGHT_RATE = 1.6f;			//積み上げ帯の高さ
	constexpr float GAUGE_HEIGHT_RATE = 1.4f;		//目盛りの高さ
	constexpr float MARKER_SIZE_RATE = 0.45f;		//今の値の三角・矢印の先の大きさ
	constexpr float ROW_SPACING_RATE = 0.2f;		//行と行の間
	constexpr float GRAPH_HEIGHT_RATE = 9.0f;		//折れ線グラフの高さ

	//----- 大きさ（ピクセル） -----
	constexpr float MIN_WIDGET_WIDTH = 50.0f;		//帯・目盛りの最小幅
	constexpr float MIN_GRAPH_WIDTH = 100.0f;		//グラフの最小幅
	constexpr float HIGHLIGHT_THICKNESS = 2.0f;		//強調の枠の太さ
	constexpr float HIGHLIGHT_PADDING = 1.0f;		//強調の枠と帯の間
	constexpr float THRESHOLD_THICKNESS = 3.0f;		//境目の線の太さ
	constexpr float THRESHOLD_OVERHANG = 3.0f;		//境目の線が目盛りからはみ出す長さ
	constexpr float ARROW_THICKNESS = 2.0f;			//矢印の太さ
	constexpr float ARROW_HEAD_RATE = 0.6f;			//矢印の先の幅（三角の大きさに対する割合）
	constexpr float CURRENT_LINE_THICKNESS = 2.0f;	//今の値の縦線の太さ
	constexpr float NEAREST_THICKNESS = 3.0f;		//強調する目盛りの枠の太さ
	constexpr float NEAREST_PADDING = 3.0f;			//強調する目盛りの枠と目盛りの間
	constexpr float GRAPH_LINE_THICKNESS = 2.5f;	//折れ線の太さ
	constexpr float LATEST_POINT_RADIUS = 4.0f;		//最新の値の点の半径
	constexpr float HOVER_LINE_THICKNESS = 1.0f;	//マウス位置の縦線の太さ
	constexpr float MIN_MARKER_BAND_WIDTH = 3.0f;	//印の縦帯の最小幅
	constexpr float LEGEND_SWATCH_SIZE = 10.0f;		//凡例の色見本の大きさ

	//----- その他 -----
	constexpr float HALF = 0.5f;					//中央にそろえるための半分
	constexpr float DIM_ALPHA = 0.45f;				//強調しない帯の濃さ
	constexpr float NORMALIZED_MIN = 0.0f;			//目盛りの左端の値
	constexpr float NORMALIZED_MAX = 1.0f;			//目盛りの右端の値
	constexpr float MIN_SCALE_VALUE = 0.01f;		//帯・グラフの基準の最小値（0で割らないため）
	constexpr size_t MIN_GRAPH_POINTS = 2;			//折れ線を描くのに必要な最少の件数
	constexpr size_t NUMBER_TEXT_SIZE = 16;			//数字を文字にするときの文字数

	//----- 頭上の表示 -----
	constexpr float POINT_W = 1.0f;					//位置として変換するときの w（1 なら平行移動も掛かる）
	constexpr float MIN_CLIP_W = 0.0001f;			//これ以下の w はカメラの後ろとみなす（0 で割らないためでもある）
	constexpr float NDC_MIN = -1.0f;				//画面の左端・下端（正規化デバイス座標）
	constexpr float NDC_MAX = 1.0f;					//画面の右端・上端（正規化デバイス座標）
	constexpr float DEPTH_MIN = 0.0f;				//奥行きの手前の端（DirectX は 0〜1）
	constexpr float DEPTH_MAX = 1.0f;				//奥行きの奥の端
	constexpr float LABEL_PADDING_RATE = 0.3f;		//頭上の文字と背景の間（文字の大きさに対する倍率）
	constexpr float LABEL_ROUNDING = 4.0f;			//頭上の背景の角の丸み
	constexpr ImU32 LABEL_BACKGROUND_COLOR = IM_COL32(20, 20, 20, 190);	//頭上の背景（少し透ける黒）

	//シーンが映っている画面の情報
	struct SceneView
	{
		DirectX::XMFLOAT4X4 view_projection = {};	//ビュー × プロジェクション
		ImVec2 screen_pos = { 0.0f, 0.0f };			//映っている場所の左上（画面座標）
		ImVec2 screen_size = { 0.0f, 0.0f };		//映っている場所の大きさ
		bool is_valid = false;						//シーンが映っているか
	};
	SceneView scene_view;
}

//番号から色を作る
ImU32 DebugDrawUtility::GetIndexColor(int index)
{
	//番号ごとに黄金比ずつ色相をずらす（何番目でも、それまでの色からなるべく離れた色相になる）
	const float hue = std::fmod(static_cast<float>(index) * GOLDEN_RATIO_CONJUGATE, HUE_RANGE);
	float red = 0.0f;
	float green = 0.0f;
	float blue = 0.0f;
	ImGui::ColorConvertHSVtoRGB(hue, INDEX_COLOR_SATURATION, INDEX_COLOR_VALUE, red, green, blue);
	return ImGui::ColorConvertFloat4ToU32(ImVec4(red, green, blue, OPAQUE_ALPHA));
}

//色の透明度のみを変える
ImU32 DebugDrawUtility::FadeColor(ImU32 color, float alpha)
{
	ImVec4 color_vec = ImGui::ColorConvertU32ToFloat4(color);
	color_vec.w *= alpha;
	return ImGui::ColorConvertFloat4ToU32(color_vec);
}

//「(?)」にマウスを乗せると説明を表示する（画面に常に出す文字を減らすため）
void DebugDrawUtility::HelpMarker(const char* text)
{
	ImGui::SameLine();
	ImGui::TextDisabled("(?)");
	if (!ImGui::IsItemHovered())return;
	ImGui::BeginTooltip();
	ImGui::PushTextWrapPos(ImGui::GetFontSize() * HELP_WRAP_WIDTH_RATE);
	ImGui::TextUnformatted(text);
	ImGui::PopTextWrapPos();
	ImGui::EndTooltip();
}

//積み上げ帯を1行描く
bool DebugDrawUtility::StackedBar(const char* id, const char* label, const std::vector<BarSegment>& segments, float total, float max_value, bool is_highlighted)
{
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	const float font_size = ImGui::GetFontSize();
	const float label_width = font_size * LABEL_WIDTH_RATE;
	const float number_width = font_size * NUMBER_WIDTH_RATE;
	const float bar_height = font_size * BAR_HEIGHT_RATE;
	const float full_width = (std::max)(ImGui::GetContentRegionAvail().x, label_width + number_width + MIN_WIDGET_WIDTH);
	const float bar_width = full_width - label_width - number_width;
	const float scale = (std::max)(max_value, MIN_SCALE_VALUE);
	const float alpha = is_highlighted ? OPAQUE_ALPHA : DIM_ALPHA;	//強調しない行は薄くする
	const ImU32 text_color = is_highlighted ? HIGHLIGHT_COLOR : DIM_TEXT_COLOR;

	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const float text_y = origin.y + (bar_height - font_size) * HALF;	//文字を帯の縦の中央にそろえる

	//左：名前
	draw_list->AddText(ImVec2(origin.x, text_y), text_color, label);

	//中央：帯（区間を左から順に積み上げる）
	const ImVec2 bar_min(origin.x + label_width, origin.y);
	const ImVec2 bar_max(bar_min.x + bar_width, origin.y + bar_height);
	draw_list->AddRectFilled(bar_min, bar_max, BACKGROUND_COLOR);
	float cursor_x = bar_min.x;
	for (const BarSegment& segment : segments)
	{
		const float width = (segment.value / scale) * bar_width;
		if (width <= 0.0f)continue;
		draw_list->AddRectFilled(ImVec2(cursor_x, bar_min.y), ImVec2(cursor_x + width, bar_max.y), FadeColor(segment.color, alpha));
		cursor_x += width;
	}

	//強調する行は金の枠で囲む
	if (is_highlighted)
	{
		draw_list->AddRect(ImVec2(bar_min.x - HIGHLIGHT_PADDING, bar_min.y - HIGHLIGHT_PADDING),
			ImVec2(bar_max.x + HIGHLIGHT_PADDING, bar_max.y + HIGHLIGHT_PADDING), HIGHLIGHT_COLOR, 0.0f, 0, HIGHLIGHT_THICKNESS);
	}

	//右：合計の数字
	char number_text[NUMBER_TEXT_SIZE] = {};
	snprintf(number_text, sizeof(number_text), "%.2f", total);
	draw_list->AddText(ImVec2(bar_max.x + font_size * TEXT_PADDING_RATE, text_y), text_color, number_text);

	//行全体をマウス判定の領域として確保
	ImGui::InvisibleButton(id, ImVec2(full_width, bar_height));
	const bool is_hovered = ImGui::IsItemHovered();
	ImGui::Dummy(ImVec2(0.0f, font_size * ROW_SPACING_RATE));
	return is_hovered;
}

//境目の目盛りを1行描く
bool DebugDrawUtility::ThresholdGauge(const char* id, const GaugeRow& row)
{
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	const float font_size = ImGui::GetFontSize();
	const float label_width = font_size * LABEL_WIDTH_RATE;
	const float number_width = font_size * NUMBER_WIDTH_RATE;
	const float gauge_height = font_size * GAUGE_HEIGHT_RATE;
	const float marker_size = font_size * MARKER_SIZE_RATE;
	const float full_width = (std::max)(ImGui::GetContentRegionAvail().x, label_width + number_width + MIN_WIDGET_WIDTH);
	const float gauge_width = full_width - label_width - number_width;

	//今の値の三角を描く分だけ、目盛りを下にずらす
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const float row_height = gauge_height + marker_size;
	const ImVec2 gauge_min(origin.x + label_width, origin.y + marker_size);
	const ImVec2 gauge_max(gauge_min.x + gauge_width, gauge_min.y + gauge_height);
	const float text_y = gauge_min.y + (gauge_height - font_size) * HALF;
	const float middle_y = (gauge_min.y + gauge_max.y) * HALF;

	//左：条件名
	draw_list->AddText(ImVec2(origin.x + font_size * LABEL_INDENT_RATE, text_y), TEXT_COLOR, row.label);

	//目盛りの塗り分け（境目の左右で「切り替わる範囲」と「そのままの範囲」を色分けする）
	const float threshold_x = gauge_min.x + std::clamp(row.threshold, NORMALIZED_MIN, NORMALIZED_MAX) * gauge_width;
	switch (row.zone)
	{
	case GaugeZone::SwitchBelow:
		draw_list->AddRectFilled(gauge_min, ImVec2(threshold_x, gauge_max.y), SWITCH_ZONE_COLOR);
		draw_list->AddRectFilled(ImVec2(threshold_x, gauge_min.y), gauge_max, KEEP_ZONE_COLOR);
		break;
	case GaugeZone::SwitchAbove:
		draw_list->AddRectFilled(gauge_min, ImVec2(threshold_x, gauge_max.y), STAY_ZONE_COLOR);
		draw_list->AddRectFilled(ImVec2(threshold_x, gauge_min.y), gauge_max, SWITCH_ZONE_COLOR);
		break;
	default:
		draw_list->AddRectFilled(gauge_min, gauge_max, STAY_ZONE_COLOR);
		break;
	}

	const float value_x = gauge_min.x + std::clamp(row.value, NORMALIZED_MIN, NORMALIZED_MAX) * gauge_width;

	if (row.is_reachable)
	{
		//境目の線（目盛りから少しはみ出させて目立たせる）
		draw_list->AddLine(ImVec2(threshold_x, gauge_min.y - THRESHOLD_OVERHANG), ImVec2(threshold_x, gauge_max.y + THRESHOLD_OVERHANG), THRESHOLD_COLOR, THRESHOLD_THICKNESS);

		//今の値 → 境目 の矢印（あとどれだけ動くと切り替わるか）
		const float direction = (threshold_x >= value_x) ? 1.0f : -1.0f;
		const float head_x = threshold_x - direction * marker_size;
		const float head_half_width = marker_size * ARROW_HEAD_RATE;
		draw_list->AddLine(ImVec2(value_x, middle_y), ImVec2(head_x, middle_y), ARROW_COLOR, ARROW_THICKNESS);
		draw_list->AddTriangleFilled(ImVec2(threshold_x, middle_y), ImVec2(head_x, middle_y - head_half_width), ImVec2(head_x, middle_y + head_half_width), ARROW_COLOR);
	}

	//今の値：目盛りの上の白い三角と白い縦線
	const float marker_half_width = marker_size * ARROW_HEAD_RATE;
	draw_list->AddTriangleFilled(ImVec2(value_x - marker_half_width, gauge_min.y - marker_size), ImVec2(value_x + marker_half_width, gauge_min.y - marker_size), ImVec2(value_x, gauge_min.y), CURRENT_VALUE_COLOR);
	draw_list->AddLine(ImVec2(value_x, gauge_min.y), ImVec2(value_x, gauge_max.y), CURRENT_VALUE_COLOR, CURRENT_LINE_THICKNESS);

	//強調する行は黄色の太い枠で囲む
	if (row.is_highlighted)
	{
		draw_list->AddRect(ImVec2(gauge_min.x - NEAREST_PADDING, gauge_min.y - NEAREST_PADDING),
			ImVec2(gauge_max.x + NEAREST_PADDING, gauge_max.y + NEAREST_PADDING), NEAREST_COLOR, 0.0f, 0, NEAREST_THICKNESS);
	}

	//右：境目までの距離（符号付き。届かない場合は「--」）
	char number_text[NUMBER_TEXT_SIZE] = {};
	if (row.is_reachable)snprintf(number_text, sizeof(number_text), "%+.2f", std::clamp(row.threshold, NORMALIZED_MIN, NORMALIZED_MAX) - row.value);
	else snprintf(number_text, sizeof(number_text), "--");
	draw_list->AddText(ImVec2(gauge_max.x + font_size * TEXT_PADDING_RATE, text_y), row.is_highlighted ? NEAREST_COLOR : TEXT_COLOR, number_text);

	//行全体をマウス判定の領域として確保
	ImGui::InvisibleButton(id, ImVec2(full_width, row_height));
	const bool is_hovered = ImGui::IsItemHovered();
	ImGui::Dummy(ImVec2(0.0f, font_size * ROW_SPACING_RATE));
	return is_hovered;
}

//折れ線グラフを描く
void DebugDrawUtility::LineGraph(const char* id, const std::vector<LineSeries>& series, const std::vector<LineMarker>& markers, size_t capacity)
{
	if (capacity < MIN_GRAPH_POINTS)return;

	//縦軸の最大値：全系列の中で最も高い値
	float max_value = MIN_SCALE_VALUE;
	for (const LineSeries& line : series)
	{
		if (!line.values)continue;
		for (size_t s = 0; s < line.values->Size(); ++s)max_value = (std::max)(max_value, line.values->At(s));
	}

	//グラフの領域
	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	const float font_size = ImGui::GetFontSize();
	const ImVec2 size((std::max)(ImGui::GetContentRegionAvail().x, MIN_GRAPH_WIDTH), font_size * GRAPH_HEIGHT_RATE);
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	draw_list->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), BACKGROUND_COLOR);

	//位置の変換：slot は右端が capacity − 1。件数 n の系列の s 番目（0が最古）は slot ＝ capacity − n ＋ s
	//こうすると、件数が違う系列どうしでも「最新の値」が右端でそろう
	const size_t last_slot = capacity - 1;
	const float step_x = size.x / static_cast<float>(last_slot);
	auto to_x = [&](size_t slot) { return origin.x + static_cast<float>(slot) * step_x; };
	auto to_y = [&](float value) { return origin.y + size.y - (std::clamp(value, 0.0f, max_value) / max_value) * size.y; };

	//印の縦帯
	const float band_half_width = (std::max)(step_x, MIN_MARKER_BAND_WIDTH) * HALF;
	for (const LineMarker& marker : markers)
	{
		if (marker.slot_from_newest > last_slot)continue;
		const float x = to_x(last_slot - marker.slot_from_newest);
		draw_list->AddRectFilled(ImVec2(x - band_half_width, origin.y), ImVec2(x + band_half_width, origin.y + size.y), marker.color);
	}

	//折れ線と、最新の値の点
	for (const LineSeries& line : series)
	{
		if (!line.values)continue;
		const size_t count = line.values->Size();
		if (count == 0)continue;
		const size_t first_slot = capacity - count;
		for (size_t s = 1; s < count; ++s)
		{
			draw_list->AddLine(ImVec2(to_x(first_slot + s - 1), to_y(line.values->At(s - 1))), ImVec2(to_x(first_slot + s), to_y(line.values->At(s))), line.color, GRAPH_LINE_THICKNESS);
		}
		draw_list->AddCircleFilled(ImVec2(to_x(last_slot), to_y(line.values->At(count - 1))), LATEST_POINT_RADIUS, line.color);
	}

	//マウスを乗せた位置の値を表示
	ImGui::InvisibleButton(id, size);
	if (ImGui::IsItemHovered())
	{
		const float mouse_slot = (ImGui::GetIO().MousePos.x - origin.x) / step_x + HALF;	//一番近い位置に丸める
		const size_t slot = static_cast<size_t>(std::clamp(mouse_slot, 0.0f, static_cast<float>(last_slot)));
		draw_list->AddLine(ImVec2(to_x(slot), origin.y), ImVec2(to_x(slot), origin.y + size.y), HOVER_LINE_COLOR, HOVER_LINE_THICKNESS);

		bool is_tooltip_open = false;
		for (const LineSeries& line : series)
		{
			if (!line.values)continue;
			const size_t count = line.values->Size();
			if (slot + count < capacity)continue;	//この位置にはまだ記録が無い
			if (!is_tooltip_open)
			{
				ImGui::BeginTooltip();
				is_tooltip_open = true;
			}
			ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(line.color), "%s %.2f", line.name, line.values->At(slot + count - capacity));
		}
		if (is_tooltip_open)ImGui::EndTooltip();
	}

	//凡例：色と名前だけを1行に並べる
	for (size_t i = 0; i < series.size(); ++i)
	{
		if (i > 0)ImGui::SameLine();
		ImGui::PushID(static_cast<int>(i));
		ImGui::ColorButton("##legend", ImGui::ColorConvertU32ToFloat4(series[i].color), ImGuiColorEditFlags_NoTooltip, ImVec2(LEGEND_SWATCH_SIZE, LEGEND_SWATCH_SIZE));
		ImGui::PopID();
		ImGui::SameLine();
		ImGui::TextUnformatted(series[i].name);
	}
}

//シーンが映っている画面の情報を設定する
void DebugDrawUtility::SetSceneView(const DirectX::XMFLOAT4X4& view_projection, const ImVec2& screen_pos, const ImVec2& screen_size)
{
	scene_view.view_projection = view_projection;
	scene_view.screen_pos = screen_pos;
	scene_view.screen_size = screen_size;
	//大きさが 0 の画面には映せない（エディタの起動直後など、プレビューの大きさがまだ決まっていないとき）
	scene_view.is_valid = (screen_size.x > 0.0f && screen_size.y > 0.0f);
}

//シーンが映っていないときに呼ぶ。頭上の表示を出さなくなる
void DebugDrawUtility::DisableSceneView()
{
	scene_view.is_valid = false;
}

//ワールド座標を画面座標に変換する（戻り値：画面に映っているか。カメラの後ろや画面の外なら false）
bool DebugDrawUtility::WorldToScreen(const DirectX::XMFLOAT3& world_position, ImVec2& screen_position)
{
	if (!scene_view.is_valid)return false;

	//① ワールド座標 × ビュー × プロジェクション ＝ クリップ座標（x, y, z, w）
	const DirectX::XMVECTOR world = DirectX::XMVectorSet(world_position.x, world_position.y, world_position.z, POINT_W);
	const DirectX::XMMATRIX view_projection = DirectX::XMLoadFloat4x4(&scene_view.view_projection);
	const DirectX::XMVECTOR clip = DirectX::XMVector4Transform(world, view_projection);

	//② w が 0 以下 ＝ カメラの後ろ（そのまま割ると、画面の反対側に映ってしまう）
	const float clip_w = DirectX::XMVectorGetW(clip);
	if (clip_w <= MIN_CLIP_W)return false;

	//③ w で割る ＝ 正規化デバイス座標（x, y は −1〜1、z は 0〜1 なら画面に映る）
	DirectX::XMFLOAT3 ndc = {};
	DirectX::XMStoreFloat3(&ndc, DirectX::XMVectorScale(clip, POINT_W / clip_w));
	if (ndc.x < NDC_MIN || ndc.x > NDC_MAX || ndc.y < NDC_MIN || ndc.y > NDC_MAX)return false;
	if (ndc.z < DEPTH_MIN || ndc.z > DEPTH_MAX)return false;

	//④ −1〜1 を、映っている場所の左上〜右下に直す（画面座標は y が下向きなので、y だけ反転する）
	screen_position.x = scene_view.screen_pos.x + (ndc.x * HALF + HALF) * scene_view.screen_size.x;
	screen_position.y = scene_view.screen_pos.y + (HALF - ndc.y * HALF) * scene_view.screen_size.y;
	return true;
}

//ワールド座標の位置に、背景つきの文字を出す（文字の下の真ん中が、指定した位置に来る）
void DebugDrawUtility::WorldLabel(const DirectX::XMFLOAT3& world_position, const char* text, ImU32 text_color)
{
	if (!text || text[0] == '\0')return;
	ImVec2 anchor = {};
	if (!WorldToScreen(world_position, anchor))return;

	//どのウィンドウよりも手前に描く（ゲームの画面の上に重ねるため）
	ImDrawList* draw_list = ImGui::GetForegroundDrawList();
	const float padding = ImGui::GetFontSize() * LABEL_PADDING_RATE;
	const ImVec2 text_size = ImGui::CalcTextSize(text);
	//文字の下の真ん中を、頭の位置に合わせる
	const ImVec2 text_pos(anchor.x - text_size.x * HALF, anchor.y - text_size.y);

	//シーンが映っている場所の外には描かない（プレビューの外の、別のウィンドウに重ならないように）
	const ImVec2 clip_min = scene_view.screen_pos;
	const ImVec2 clip_max(clip_min.x + scene_view.screen_size.x, clip_min.y + scene_view.screen_size.y);
	draw_list->PushClipRect(clip_min, clip_max, true);
	draw_list->AddRectFilled(ImVec2(text_pos.x - padding, text_pos.y - padding),
		ImVec2(text_pos.x + text_size.x + padding, text_pos.y + text_size.y + padding), LABEL_BACKGROUND_COLOR, LABEL_ROUNDING);
	draw_list->AddText(text_pos, text_color, text);
	draw_list->PopClipRect();
}
