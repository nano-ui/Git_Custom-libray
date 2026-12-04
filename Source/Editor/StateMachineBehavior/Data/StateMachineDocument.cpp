#include "StateMachineDocument.h"
#include <algorithm>

//コンストラクタ
EditorGraph::StateMachineDocument::StateMachineDocument(AssetId id)
	:GraphDocumentBase(GraphType::StateMachine, id)
{

}

//デストラクタ
EditorGraph::StateMachineDocument::~StateMachineDocument() = default;

//リセット
void EditorGraph::StateMachineDocument::Reset()
{
	GraphDocumentBase::Reset();
	states.clear();
	transitions.clear();
	layer_entries.clear();
}

//ステートノードの追加
void EditorGraph::StateMachineDocument::AddState(const StateData& state)
{
	states.push_back(state);
}

//遷移ノードの追加
void EditorGraph::StateMachineDocument::AddTransition(const TransitionData& transition)
{
	transitions.push_back(transition);
}

//入退出ノードノードの設定
void EditorGraph::StateMachineDocument::SetLayerEntryExit(NodeId parent_id, const LayerEntryExit& layer_entry_exit)
{
	layer_entries[parent_id] = layer_entry_exit;
}

//対象のステート情報を取得
EditorGraph::StateData* EditorGraph::StateMachineDocument::FindState(const NodeId target_node_id)
{
	for (uint64_t node = 0; node < states.size(); ++node)
	{
		if (states[node].id == target_node_id)return &states[node];
	}
	return nullptr;
}

//対象のステート情報を取得(読み取り専用)
const EditorGraph::StateData* EditorGraph::StateMachineDocument::FindState(const NodeId target_node_id) const
{
	for (uint64_t node = 0; node < states.size(); ++node)
	{
		if (states[node].id == target_node_id)return &states[node];
	}
	return nullptr;
}

//対象の遷移情報を取得
EditorGraph::TransitionData* EditorGraph::StateMachineDocument::FindTransition(const LinkId target_link_id)
{
	for (uint64_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)return &transitions[link];
	}
	return nullptr;
}

//対象の遷移情報を取得(読み取り専用)
const EditorGraph::TransitionData* EditorGraph::StateMachineDocument::FindTransition(const LinkId target_link_id) const
{
	for (uint64_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)return &transitions[link];
	}
	return nullptr;
}

//対象の入退出情報を取得
EditorGraph::LayerEntryExit* EditorGraph::StateMachineDocument::FindLayerEntryExit(const NodeId target_parent_id)
{
	auto found = layer_entries.find(target_parent_id);
	if (found != layer_entries.end())return &found->second;
	return nullptr;
}

//対象の入退出情報を取得(読み取り専用)
const EditorGraph::LayerEntryExit* EditorGraph::StateMachineDocument::FindLayerEntryExit(const NodeId target_parent_id) const
{
	auto found = layer_entries.find(target_parent_id);
	if (found != layer_entries.end())return &found->second;
	return nullptr;
}

//対象ステートと関連する要素を削除
void EditorGraph::StateMachineDocument::RemoveState(const NodeId target_node_id)
{
	RemoveStateRecursive(target_node_id);
}

//対象の遷移情報を削除
void EditorGraph::StateMachineDocument::RemoveTransition(const LinkId target_link_id)
{
	for (uint64_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)
		{
			transitions.erase(transitions.begin() + link);
			return;
		}
	}
}

//子階層から遡って削除
void EditorGraph::StateMachineDocument::RemoveStateRecursive(const NodeId target_node_id)
{
	//子ステートのIDリストを集める
	std::vector<NodeId> child_ids = {};
	for (uint64_t child_node = 0; child_node < states.size(); ++child_node)
	{
		if (states[child_node].parent_state_id == target_node_id)child_ids.push_back(states[child_node].id);
	}

	//子ステートを先に再帰削除
	for (uint64_t child = 0; child < child_ids.size(); ++child)
	{
		RemoveStateRecursive(child_ids[child]);
	}

	//自分自身に繋がる遷移リンクを一括削除
	std::erase_if(transitions, [target_node_id](const TransitionData& transition) {return transition.from_state_id == target_node_id || transition.to_state_id == target_node_id; });

	//自分の階層情報・見た目情報・ステート本体を削除
	layer_entries.erase(target_node_id);
	RemoveNodeLayout(target_node_id);
	std::erase_if(states, [target_node_id](const StateData& state) {return state.id == target_node_id; });
}
