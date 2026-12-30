#pragma once
#include "Engine\Core\Log\RingBuffer.h"

#include <imgui.h>
#include <vector>
#include <DirectXMath.h>

//デバッグ表示用の汎用描画（ImGui専用）
class DebugDrawUtility
{
public:
	//----- 積み上げ帯 -----
	//帯の1区間
	struct BarSegment
	{
		float value;	//区間の長さ（スコアなどの値）
		ImU32 color;	//区間の色
	};

	//----- 境目の目盛り -----
	//目盛りの塗り分け方
	enum class GaugeZone
	{
		None,		//境目なし（全体を灰色）
		SwitchBelow,//境目より下が「切り替わる範囲」（上は「今のまま続く範囲」）
		SwitchAbove,//境目より上が「切り替わる範囲」（下は「変わらない範囲」）
	};

	//境目の目盛り1行の情報
	struct GaugeRow
	{
		const char* label;		//条件名
		float value;			//今の値（0〜1）
		float threshold;		//境目の値（0〜1の外になることもある）
		GaugeZone zone;			//塗り分け方
		bool is_reachable;		//0〜1の範囲で境目に届くか（届くときだけ線と矢印を描く）
		bool is_highlighted;	//黄色の枠で強調するか
	};

	//----- 折れ線グラフ -----
	//折れ線1本の情報
	struct LineSeries
	{
		const char* name;			//凡例に出す名前
		ImU32 color;				//線の色
		RingBuffer<float>* values;	//値の履歴（At(0)が最古）
	};

	//縦の帯で印を付ける時点
	struct LineMarker
	{
		size_t slot_from_newest;	//最新から何個前か（0が最新）
		ImU32 color;				//帯の色
	};

public:
	//番号から色を作る（黄金比で色相をずらすので、いくつ増えても隣と離れた色になる）
	static ImU32 GetIndexColor(int index);

	//色の透明度だけを変える
	static ImU32 FadeColor(ImU32 color, float alpha);

	//直前の項目の右に「(?)」を出し、マウスを乗せると説明を表示する
	static void HelpMarker(const char* text);

	//積み上げ帯を1行描く（戻り値：その行にマウスが乗っているか）
	static bool StackedBar(const char* id, const char* label, const std::vector<BarSegment>& segments, float total, float max_value, bool is_highlighted);

	//境目の目盛りを1行描く（戻り値：その行にマウスが乗っているか）
	static bool ThresholdGauge(const char* id, const GaugeRow& row);

	//折れ線グラフを描く（capacity：横軸に並べる最大件数）
	static void LineGraph(const char* id, const std::vector<LineSeries>& series, const std::vector<LineMarker>& markers, size_t capacity);

	//----- 頭上の表示（ワールド座標 → 画面座標）-----
	//シーンが映っている画面の情報を設定する
	static void SetSceneView(const DirectX::XMFLOAT4X4& view_projection, const ImVec2& screen_pos, const ImVec2& screen_size);

	//シーンが映っていないときに呼ぶ。頭上の表示を出さなくなる
	static void DisableSceneView();

	//ワールド座標を画面座標に変換する（戻り値：画面に映っているか。カメラの後ろや画面の外なら false）
	static bool WorldToScreen(const DirectX::XMFLOAT3& world_position, ImVec2& screen_position);

	//ワールド座標の位置に、背景つきの文字を出す（文字の下の真ん中が、指定した位置に来る）
	static void WorldLabel(const DirectX::XMFLOAT3& world_position, const char* text, ImU32 text_color);
};