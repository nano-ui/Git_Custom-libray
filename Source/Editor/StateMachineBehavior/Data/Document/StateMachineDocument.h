#pragma once
#include "GraphDocumentBase.h"
#include "StateMachineTypes.h"

namespace EditorGraph
{
	class StateMachineDocument : public EditorGraph::GraphDocumentBase
	{
	public:
		//コンストラクタ
		StateMachineDocument(NodeGraph::AssetId id = NodeGraph::InvalidAssetId);

		//デストラクタ
		~StateMachineDocument()override;

		//リセット
		void Reset()override;

		//ルートノードの種別IDを取得
		const NodeGraph::NodeTypeId GetRootNodeTypeId()override;

	public:
		//ステートノードの追加
		void AddState(const StateData& state);

		//遷移ノードの追加
		void AddTransition(const TransitionData& transition);

		//入退出ノードの設定
		void SetLayerEntryExit(NodeGraph::NodeId parent_id, const LayerEntryExit& layer_entry_exit);

		//指定階層にアクションを追加
		void AddActionNode(NodeGraph::NodeId parent_id, const ActionNodeData& action);

	private:
		//IDの重複確認
		bool IsUsedNodeId(NodeGraph::NodeId id)const;

	public:
		//対象のステート情報を取得
		StateData* FindState(const NodeGraph::NodeId target_node_id);

		//対象のステート情報を取得(読み取り専用)
		const StateData* FindState(const NodeGraph::NodeId target_node_id)const;

		//対象の遷移情報を取得
		TransitionData* FindTransition(const NodeGraph::LinkId target_link_id);

		//対象の遷移情報を取得(読み取り専用)
		const TransitionData* FindTransition(const NodeGraph::LinkId target_link_id)const;

		//対象の入退出情報を取得
		LayerEntryExit* FindLayerEntryExit(const NodeGraph::NodeId target_parent_id);

		//対象の入退出情報を取得(読み取り専用)
		const LayerEntryExit* FindLayerEntryExit(const NodeGraph::NodeId target_parent_id)const;

		//対象のアクション情報を取得
		ActionNodeData* FindActionNode(const NodeGraph::NodeId target_id);

		//対象のアクション情報を取得(読み取り専用)
		const ActionNodeData* FindActionNode(const NodeGraph::NodeId target_id)const;

		//指定階層のアクション配列を取得
		ActionNodeList* FindLayerActions(const NodeGraph::NodeId parent_id);

		//指定階層のアクション配列を取得(読み取り専用)
		const ActionNodeList* FindLayerActions(const NodeGraph::NodeId parent_id)const;

	public:
		//対象ステートと関連する要素を削除
		void RemoveState(const NodeGraph::NodeId target_node_id);

		//対象の遷移情報を削除
		void RemoveTransition(const NodeGraph::LinkId target_link_id);

		//対象のアクションノードと関連する要素を削除
		void RemoveActionNode(NodeGraph::NodeId target_node_id);

	private:
		//子階層から遡って削除
		void RemoveStateRecursive(const NodeGraph::NodeId target_node_id);

	public:
		//全階層のステート一覧を取得
		const StateList& GetStates()const { return states; }

		//全科層の遷移リンク一覧を取得
		const TransitionList& GetTransitions()const { return transitions; }

		//アクションノードの辞書を取得
		const LayerActionMap& GetActionMap()const { return action_map; }

	private:
		StateList states;			//全階層のステート一覧
		TransitionList transitions;	//全階層の遷移リンク一覧
		LayerEntryMap layer_entries;//入退出ノードIDの辞書
		LayerActionMap action_map;	//アクションノードの辞書
	};
}