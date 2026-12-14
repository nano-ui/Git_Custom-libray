#pragma once

#include <memory>
#include <string>
#include <unordered_set>

class Blackboard;
struct GraphData;

//ステートマシンのブラックボード変数を監視・編集するインスペクターウィンドウ
class BlackboardInspectorWindow
{
public:
	//コンストラクタ
	BlackboardInspectorWindow() = default;

	//デストラクタ
	~BlackboardInspectorWindow() = default;

	//グラフ内の遷移条件変数がブラックボードに登録済みか検証
	void SyncBlackboardVariablesFromGraph(const GraphData* current_graph, Blackboard* blackboard);

	//インスペクターウィンドウのImGui描画
	void DrawInspector(Blackboard* blackboard);

private:
	//変数の型に応じたImGui操作UIの描画
	void DrawVariableControl(Blackboard* blackboard, const std::string& var_name);

private:
	std::unordered_set<std::string> warned_variable_names;	//警告済みの変数名
	const Blackboard* last_checked_blackboard = nullptr;	//前回検証したブラックボード
};