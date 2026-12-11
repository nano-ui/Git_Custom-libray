#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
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
		NodeId NodeIdGenerate();

		//リンクIDの発行
		LinkId LinkIdGenerate();

		//最大ノードIDの同期
		void SyncMaxNodeId(NodeId used_id);

		//最大リンクIDの同期
		void SyncMaxLinkId(LinkId used_id);

		//次のノードIDの確認
		NodeId PeekNextNodeId()const;

		//次のリンクIDの確認
		LinkId PeekNextLinkId()const;

		//リセット
		void Reset();

	private:
		IdGenerator<NodeId> node_id_generator;	//ノードIDの生成
		IdGenerator<LinkId> link_id_generator;	//リンクIDの生成
	};
}
