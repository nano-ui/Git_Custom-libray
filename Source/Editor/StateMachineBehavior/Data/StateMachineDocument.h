#pragma once
#include "GraphDocumentBase.h"
#include "StateMachineTypes.h"

namespace EditorGraph
{
	class StateMachineDocument : public EditorGraph::GraphDocumentBase
	{
	public:
		//コンストラクタ
		StateMachineDocument(AssetId id = InvalidAssetId);

		//デストラクタ
		~StateMachineDocument()override;

		//リセット
		void Reset()override;

	public:
		//ステートノードの追加
		void AddState(const StateData& state);

		//遷移ノードの追加
		void AddTransition(const TransitionData& transition);

		//入退出ノードノードの設定
		void SetLayerEntryExit(NodeId parent_id, const LayerEntryExit& layer_entry_exit);

	public:
		//対象のステート情報を取得
		StateData* FindState(const NodeId target_node_id);

		//対象のステート情報を取得(読み取り専用)
		const StateData* FindState(const NodeId target_node_id)const;

		//対象の遷移情報を取得
		TransitionData* FindTransition(const LinkId target_link_id);

		//対象の遷移情報を取得(読み取り専用)
		const TransitionData* FindTransition(const LinkId target_link_id)const;

		//対象の入退出情報を取得
		LayerEntryExit* FindLayerEntryExit(const NodeId target_parent_id);

		//対象の入退出情報を取得(読み取り専用)
		const LayerEntryExit* FindLayerEntryExit(const NodeId target_parent_id)const;

	public:
		//対象ステートと関連する要素を削除
		void RemoveState(const NodeId target_node_id);

		//対象の遷移情報を削除
		void RemoveTransition(const LinkId target_link_id);

	private:
		//子階層から遡って削除
		void RemoveStateRecursive(const NodeId target_node_id);

	public:
		//全階層のステート一覧を取得
		const StateList& GetStates()const { return states; }

		//全科層の遷移リンク一覧を取得
		const TransitionList& GetTransitions()const { return transitions; }

	private:
		StateList states;			//全階層のステート一覧
		TransitionList transitions;	//全階層の遷移リンク一覧
		LayerEntryMap layer_entries;//入退出ノードIDのマップ
	};
}
