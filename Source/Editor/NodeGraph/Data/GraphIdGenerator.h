#pragma once
#include "Editor\NodeGraph\Data\NodeGraphIdTypes.h"
#include "IdGenerator.h"

namespace EditorGraph
{
	class GraphIdGenerator
	{
	public:
		//コンストラクタ
		GraphIdGenerator();

		//デストラクタ
		~GraphIdGenerator();

		//ノードIDの発行
		NodeGraph::NodeId NodeIdGenerate();

		//リンクIDの発行
		NodeGraph::LinkId LinkIdGenerate();

		//最大ノードIDの同期
		void SyncMaxNodeId(NodeGraph::NodeId used_id);

		//最大リンクIDの同期
		void SyncMaxLinkId(NodeGraph::LinkId used_id);

		//次のノードIDの確認
		NodeGraph::NodeId PeekNextNodeId()const;

		//次のリンクIDの確認
		NodeGraph::LinkId PeekNextLinkId()const;

		//リセット
		void Reset();

	private:
		IdGenerator<NodeGraph::NodeId> node_id_generator;	//ノードIDの生成
		IdGenerator<NodeGraph::LinkId> link_id_generator;	//リンクIDの生成
	};
}
