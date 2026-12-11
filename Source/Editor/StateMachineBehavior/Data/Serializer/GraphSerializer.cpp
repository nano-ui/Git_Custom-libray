#include "GraphSerializer.h"
#include "Serialization\JsonSerializer.h"
#include "Editor\NodeGraph\Data\NodeGraphFormat.h"
#include "Editor\StateMachineBehavior\Data\Document\StateMachineDocument.h"
#include "Editor\StateMachineBehavior\Data\Document\BehaviorTreeDocument.h"
#include "Editor\StateMachineBehavior\Data\Document\ConditionGraphDocument.h"
#include "Editor\StateMachineBehavior\Data\Asset\AssetRegistry.h"
#include "Engine\Core\Log\Log.h"

namespace GraphTypeName
{
	std::string statemachine = u8"ステートマシン";
	std::string behavior = u8"ビヘイビアツリー";
	std::string condition = u8"コンディション";
}

//コンストラクタ
EditorGraph::GraphSerializer::GraphSerializer()
{
	json_serializer = std::make_unique<JsonSerializer>();
}

//デストラクタ
EditorGraph::GraphSerializer::~GraphSerializer() = default;

//ヘッダ軽量読み込み
bool EditorGraph::GraphSerializer::LoadMetaInfo(const std::string& file_path, MetaInfo& out_meta)
{
	//ゴミ情報の削除
	json_serializer->Clear();

	//受け皿とバインドのセットアップ
	float version = 0.0f;
	NodeGraph::AssetId id = NodeGraph::InvalidAssetId;
	std::string asset_name = "";
	std::string graph_name = "";
	json_serializer->RegisterVariable(u8"フォーマットバージョン", &version, SerializeTarget::Base);
	json_serializer->RegisterVariable(u8"アセットID", &id, SerializeTarget::Base);
	json_serializer->RegisterVariable(u8"アセット名", &asset_name, SerializeTarget::Base);
	json_serializer->RegisterVariable(u8"グラフ種別", &graph_name, SerializeTarget::Base);

	//ファイル読み込み
	if (!json_serializer->LoadFromFile(file_path, SerializeTarget::Base))
	{
		LOG_WARNING({ u8"読み込み" }, u8"設定されたファイルパスを読み込めませんでした(パス:%s)", file_path.c_str());
		json_serializer->Clear();
		return false;
	}
	if (id == NodeGraph::InvalidAssetId)
	{
		LOG_WARNING({ u8"読み込み" }, u8"無効なアセットIDを読み込んでいます(パス:%s ID:" NODEGRAPH_FORMAT_ASSETID ")", file_path.c_str(), id);
		json_serializer->Clear();
		return false;
	}

	//列挙型への変換
	out_meta.type = ConvertGraphType(graph_name);
	out_meta.id = id;
	out_meta.path = file_path;
	out_meta.asset_name = asset_name;

	//ゴミ情報の削除
	json_serializer->Clear();

	return true;
}

//文字列を列挙型へ変換
EditorGraph::GraphType EditorGraph::GraphSerializer::ConvertGraphType(const std::string& graph_name)
{
	GraphType type = GraphType::StateMachine;

	if (graph_name == GraphTypeName::statemachine)		type = GraphType::StateMachine;
	else if (graph_name == GraphTypeName::behavior)		type = GraphType::BehaviorTree;
	else if (graph_name == GraphTypeName::condition)	type = GraphType::ConditionGraph;
	else
	{
		LOG_WARNING({ u8"引数" }, u8"変換できない文字列が引数に渡されています(名:%s)", graph_name.c_str());
		type = GraphType::StateMachine;
	}
	return type;
}
