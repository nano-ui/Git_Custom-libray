#pragma once
#include <memory>
#include <string>

#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include "Editor\StateMachineBehavior\Data\Asset\AssetTypes.h"

class JsonSerializer;

namespace EditorGraph
{
	class StateMachineDocument;
	class BehaviorTreeDocument;
	class ConditionGraphDocument;
	class AssetRegistry;


	//エディタグラフの保存
	class GraphSerializer
	{
	public:
		//コンストラクタ
		GraphSerializer();

		//デストラクタ
		~GraphSerializer();

		//ヘッダ軽量読み込み
		bool LoadMetaInfo(const std::string& file_path, MetaInfo& out_meta);

	private:
		//文字列を列挙型へ変換
		GraphType ConvertGraphType(const std::string& graph_name);

	private:
		std::unique_ptr<JsonSerializer> json_serializer;	//JSON保存

	};
}
