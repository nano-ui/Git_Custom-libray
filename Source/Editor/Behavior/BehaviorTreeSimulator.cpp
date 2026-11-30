#include "BehaviorTreeSimulator.h"
#include "BehaviorTreeBuilder.h"
#include "EditorActionNode.h"
#include "Gameplay/AI/BehaviorNode.h"

#include <cstdio>

//コンストラクタ
BehaviorTreeSimulator::BehaviorTreeSimulator()
	: tree_builder(std::make_unique<BehaviorTreeBuilder>())
	, runtime_root_node(nullptr)
	, active_node_id(UINT32_MAX)
{
}

//デストラクタ
BehaviorTreeSimulator::~BehaviorTreeSimulator() = default;

//グラフ情報の設定
void BehaviorTreeSimulator::SetupGraph(
	const std::vector<SimulatorRuntimeNode>& nodes,
	const std::vector<SimulatorRuntimeLink>& links)
{
	if (runtime_root_node &&
		current_runtime_nodes.size() == nodes.size() &&
		!nodes.empty() &&
		current_runtime_nodes.front().id == nodes.front().id)
	{
		current_runtime_links = links;
		return;
	}

	current_runtime_nodes = nodes;
	current_runtime_links = links;

	active_node_id = UINT32_MAX;
	current_animation_name = "";
	runtime_root_node.reset();
}

//シミュレーション更新処理
bool BehaviorTreeSimulator::UpdateSimulation(float elapsed_time, Blackboard* blackboard, bool is_anim_finished)
{
	//ビルダーの有効性チェック
	if (!tree_builder)
	{
		printf("[エラー] BehaviorTreeSimulator::UpdateSimulation - tree_builder が nullptr です。\n");
		return false;
	}

	tree_builder->SetActiveBlackboard(blackboard);

	//ツリー未構築の場合はランタイムノードを構築
	if (!runtime_root_node && !current_runtime_nodes.empty())
	{
		runtime_root_node = tree_builder->BuildTree(
			current_runtime_nodes,
			current_runtime_links,
			[this](uint32_t id, const std::string& anim, bool loop, bool root_motion)
			{
				this->OnActionExecuted(id, anim, loop, root_motion);
			});
	}

	if (!runtime_root_node)
	{
		printf("[警告] BehaviorTreeSimulator::UpdateSimulation - runtime_root_node の構築に失敗しました。\n");
		return false;
	}

	//現在実行中のアクションノードへアニメーション終了状態を伝達
	if (active_node_id != UINT32_MAX)
	{
		std::shared_ptr<BehaviorNode> active_node = runtime_root_node->SearchNode(static_cast<int>(active_node_id));
		if (auto action_node = std::dynamic_pointer_cast<EditorActionNode>(active_node))
		{
			action_node->SetAnimationFinished(is_anim_finished);
		}
	}

	//ツリーの実行更新
	runtime_root_node->Execute(elapsed_time);
	return true;
}
void BehaviorTreeSimulator::OnActionExecuted(uint32_t node_id, const std::string& anim_name, bool loop, bool root_motion)
{
	active_node_id = node_id;
	current_animation_name = anim_name;
	current_animation_loop = loop;
	current_root_motion = root_motion;
}
