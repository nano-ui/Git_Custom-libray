#include "GraphIdGenerator.h"

//コンストラクタ
NodeGraph::GraphIdGenerator::GraphIdGenerator()
	:node_id_generator(NodeGraph::InvalidNodeId + 1)
	, link_id_generator(NodeGraph::InvalidLinkId + 1)
{

}

//デストラクタ
NodeGraph::GraphIdGenerator::~GraphIdGenerator() = default;

//ノードIDの発行
NodeGraph::NodeId NodeGraph::GraphIdGenerator::NodeIdGenerate()
{
	return node_id_generator.Generate();
}

//リンクIDの発行
NodeGraph::LinkId NodeGraph::GraphIdGenerator::LinkIdGenerate()
{
	return link_id_generator.Generate();
}

//最大ノードIDの同期
void NodeGraph::GraphIdGenerator::SyncMaxNodeId(NodeGraph::NodeId used_id)
{
	node_id_generator.SyncMaxId(used_id);
}

//最大リンクIDの同期
void NodeGraph::GraphIdGenerator::SyncMaxLinkId(NodeGraph::LinkId used_id)
{
	link_id_generator.SyncMaxId(used_id);
}

//次のノードIDの確認
NodeGraph::NodeId NodeGraph::GraphIdGenerator::PeekNextNodeId() const
{
	return node_id_generator.PeekNextId();
}

//次のリンクIDの確認
NodeGraph::LinkId NodeGraph::GraphIdGenerator::PeekNextLinkId() const
{
	return link_id_generator.PeekNextId();
}

//リセット
void NodeGraph::GraphIdGenerator::Reset()
{
	node_id_generator.Reset();
	link_id_generator.Reset();
}