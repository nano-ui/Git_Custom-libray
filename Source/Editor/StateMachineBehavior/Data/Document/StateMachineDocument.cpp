#include "StateMachineDocument.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Editor\NodeGraph\Data\NodeGraphConvert.h"
#include "Editor\StateMachineBehavior\Data\Catalog\StateMachineNodeNames.h"
#include "Engine\Core\Log\Log.h"
#include <algorithm>

//コンストラクタ
EditorGraph::StateMachineDocument::StateMachineDocument(NodeGraph::AssetId id)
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
	action_map.clear();
}

//ルートノードの種別IDを取得
NodeGraph::NodeTypeId EditorGraph::StateMachineDocument::GetRootNodeTypeId() const
{
	constexpr NodeGraph::NodeTypeId id = NodeGraph::ToNodeTypeId(EditorGraph::StateMachineTopContainer);
	return id;
}

//ステートノードの追加
void EditorGraph::StateMachineDocument::AddState(const StateData& state)
{
	//ガード処理
	if (IsUsedNodeId(state.id))return;
	//追加
	states.push_back(state);
	GetGraphIdGenerator()->SyncMaxNodeId(state.id);
}

//遷移ノードの追加
void EditorGraph::StateMachineDocument::AddTransition(const TransitionData& transition)
{
	//ガード処理
	if (FindTransition(transition.id) || transition.id == NodeGraph::InvalidLinkId)return;
	//追加
	transitions.push_back(transition);
	GetGraphIdGenerator()->SyncMaxLinkId(transition.id);
}

//入退出ノードの設定
void EditorGraph::StateMachineDocument::SetLayerEntryExit(NodeGraph::NodeId parent_id, const LayerEntryExit& layer_entry_exit)
{
	if (IsUsedNodeId(layer_entry_exit.entry_node_id) || IsUsedNodeId(layer_entry_exit.exit_node_id))return;
	layer_entries[parent_id] = layer_entry_exit;
	GetGraphIdGenerator()->SyncMaxNodeId(layer_entry_exit.entry_node_id);
	GetGraphIdGenerator()->SyncMaxNodeId(layer_entry_exit.exit_node_id);
}

//指定階層にアクションを追加
void EditorGraph::StateMachineDocument::AddActionNode(NodeGraph::NodeId parent_id, const ActionNodeData& action)
{
	if (IsUsedNodeId(action.id))return;
	action_map[parent_id].push_back(action);
	GetGraphIdGenerator()->SyncMaxNodeId(action.id);
}

//IDの重複確認
bool EditorGraph::StateMachineDocument::IsUsedNodeId(NodeGraph::NodeId id) const
{
	if (id == NodeGraph::InvalidNodeId)
	{
		LOG_WARNING({ u8"設定" }, u8"無効なノードIDが設定されました(ID:" NODEGRAPH_FORMAT_NODEID ")", id);
		return true;
	}
	if (FindState(id))
	{
		LOG_WARNING({ u8"検索" }, u8"ステートノードIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", id);
		return true;
	}
	if (FindActionNode(id))
	{
		LOG_WARNING({ u8"検索" }, u8"アクションノードIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", id);
		return true;
	}
	for (const auto& [parent_id, entry_exit] : layer_entries)
	{
		if (entry_exit.entry_node_id == id || entry_exit.exit_node_id == id)
		{
			LOG_WARNING({ u8"設定" }, u8"入退出ノードIDが重複しています(ID:" NODEGRAPH_FORMAT_NODEID ")", id);
			return true;
		}
	}
	return false;
}

//対象のステート情報を取得
EditorGraph::StateData* EditorGraph::StateMachineDocument::FindState(const NodeGraph::NodeId target_node_id)
{
	for (size_t node = 0; node < states.size(); ++node)
	{
		if (states[node].id == target_node_id)return &states[node];
	}
	return nullptr;
}

//対象のステート情報を取得(読み取り専用)
const EditorGraph::StateData* EditorGraph::StateMachineDocument::FindState(const NodeGraph::NodeId target_node_id) const
{
	for (size_t node = 0; node < states.size(); ++node)
	{
		if (states[node].id == target_node_id)return &states[node];
	}
	return nullptr;
}

//対象の遷移情報を取得
EditorGraph::TransitionData* EditorGraph::StateMachineDocument::FindTransition(const NodeGraph::LinkId target_link_id)
{
	for (size_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)return &transitions[link];
	}
	return nullptr;
}

//対象の遷移情報を取得(読み取り専用)
const EditorGraph::TransitionData* EditorGraph::StateMachineDocument::FindTransition(const NodeGraph::LinkId target_link_id) const
{
	for (size_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)return &transitions[link];
	}
	return nullptr;
}

//対象の入退出情報を取得
EditorGraph::LayerEntryExit* EditorGraph::StateMachineDocument::FindLayerEntryExit(const NodeGraph::NodeId target_parent_id)
{
	auto found = layer_entries.find(target_parent_id);
	if (found != layer_entries.end())return &found->second;
	return nullptr;
}

//対象の入退出情報を取得(読み取り専用)
const EditorGraph::LayerEntryExit* EditorGraph::StateMachineDocument::FindLayerEntryExit(const NodeGraph::NodeId target_parent_id) const
{
	auto found = layer_entries.find(target_parent_id);
	if (found != layer_entries.end())return &found->second;
	return nullptr;
}

//対象のアクション情報を取得
EditorGraph::ActionNodeData* EditorGraph::StateMachineDocument::FindActionNode(const NodeGraph::NodeId target_id)
{
	for (auto& [parent_id, action_list] : action_map)
	{
		for (auto& action : action_list)
		{
			if (action.id == target_id)return &action;
		}
	}
	return nullptr;
}

//対象のアクション情報を取得(読み取り専用)
const EditorGraph::ActionNodeData* EditorGraph::StateMachineDocument::FindActionNode(const NodeGraph::NodeId target_id) const
{
	for (auto& [parent_id, action_list] : action_map)
	{
		for (auto& action : action_list)
		{
			if (action.id == target_id)return &action;
		}
	}
	return nullptr;
}

//指定階層のアクション配列を取得
EditorGraph::ActionNodeList* EditorGraph::StateMachineDocument::FindLayerActions(const NodeGraph::NodeId parent_id)
{
	auto found = action_map.find(parent_id);
	if (found != action_map.end())return &found->second;
	return nullptr;
}

//指定階層のアクション配列を取得(読み取り専用)
const EditorGraph::ActionNodeList* EditorGraph::StateMachineDocument::FindLayerActions(const NodeGraph::NodeId parent_id) const
{
	auto found = action_map.find(parent_id);
	if (found != action_map.end())return &found->second;
	return nullptr;
}

//対象ステートと関連する要素を削除
void EditorGraph::StateMachineDocument::RemoveState(const NodeGraph::NodeId target_node_id)
{
	RemoveStateRecursive(target_node_id);
}

//対象の遷移情報を削除
void EditorGraph::StateMachineDocument::RemoveTransition(const NodeGraph::LinkId target_link_id)
{
	for (size_t link = 0; link < transitions.size(); ++link)
	{
		if (transitions[link].id == target_link_id)
		{
			transitions.erase(transitions.begin() + link);
			return;
		}
	}
}

//対象のアクションノードと関連する要素を削除
void EditorGraph::StateMachineDocument::RemoveActionNode(NodeGraph::NodeId target_node_id)
{
	//アクションノード本体の削除
	for (auto& [parent_id, action_list] : action_map)
	{
		if (std::erase_if(action_list, [target_node_id](const ActionNodeData& action) {return action.id == target_node_id; }) > 0)
		{
			//自分自身に繋がる遷移リンクを一括削除
			std::erase_if(transitions, [target_node_id](const TransitionData& transition) {return transition.from_state_id == target_node_id || transition.to_state_id == target_node_id; });
			//見た目情報（レイアウト）の削除
			RemoveNodeLayout(target_node_id);
			return;
		}
	}
	LOG_WARNING({ u8"削除" }, u8"削除対象のアクションノードが見つかりません(対象のノードID:" NODEGRAPH_FORMAT_NODEID ")", target_node_id);
}

//子階層から遡って削除
void EditorGraph::StateMachineDocument::RemoveStateRecursive(const NodeGraph::NodeId target_node_id)
{
	//子ステートのIDリストを集める
	std::vector<NodeGraph::NodeId> child_ids = {};
	for (size_t child_node = 0; child_node < states.size(); ++child_node)
	{
		if (states[child_node].parent_state_id == target_node_id)child_ids.push_back(states[child_node].id);
	}

	//子ステートを先に再帰削除
	for (size_t child = 0; child < child_ids.size(); ++child)
	{
		RemoveStateRecursive(child_ids[child]);
	}

	//自分自身に繋がる遷移リンクを一括削除
	std::erase_if(transitions, [target_node_id](const TransitionData& transition) {return transition.from_state_id == target_node_id || transition.to_state_id == target_node_id; });

	auto found = action_map.find(target_node_id);
	if (found != action_map.end())
	{
		std::vector<NodeGraph::NodeId> actions = {};
		for (size_t action = 0; action < found->second.size(); ++action)
		{
			actions.push_back(found->second[action].id);
		}
		for (size_t action = 0; action < actions.size(); ++action)
		{
			RemoveActionNode(actions[action]);
		}
		action_map.erase(found);
	}

	//自分の階層情報・見た目情報・ステート本体を削除
	auto entry_it = layer_entries.find(target_node_id);
	if (entry_it != layer_entries.end())
	{
		const NodeGraph::NodeId entry_id = entry_it->second.entry_node_id;
		const NodeGraph::NodeId exit_id = entry_it->second.exit_node_id;
		if (entry_id != NodeGraph::InvalidNodeId) std::erase_if(transitions, [entry_id](const TransitionData& transition) {return transition.from_state_id == entry_id || transition.to_state_id == entry_id; });
		if (exit_id != NodeGraph::InvalidNodeId) std::erase_if(transitions, [exit_id](const TransitionData& transition) {return transition.from_state_id == exit_id || transition.to_state_id == exit_id; });
		RemoveNodeLayout(entry_id);
		RemoveNodeLayout(exit_id);
		layer_entries.erase(entry_it);
	}
	RemoveNodeLayout(target_node_id);
	std::erase_if(states, [target_node_id](const StateData& state) {return state.id == target_node_id; });
}
