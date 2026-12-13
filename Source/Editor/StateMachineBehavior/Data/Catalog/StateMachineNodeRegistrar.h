#pragma once
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"

namespace EditorGraph
{
	class NodeCatalog;

	class StateMachineNodeRegistrar
	{
	public:
		//コンストラクタ
		StateMachineNodeRegistrar();

		//デストラクタ
		~StateMachineNodeRegistrar();

		//登録
		static void RegisterAll(NodeCatalog& catalog);

	private:
		//最上位(開始)ノードの登録
		static void RegisterTopNode(NodeCatalog& catalog);

		//ステートノードの登録
		static void RegisterStateNode(NodeCatalog& catalog);

		//サブステートノードの登録
		static void RegisterSubStateNode(NodeCatalog& catalog);

		//入退出ノードの登録
		static void RegisterEntryExitNode(NodeCatalog& catalog);
	};
}
