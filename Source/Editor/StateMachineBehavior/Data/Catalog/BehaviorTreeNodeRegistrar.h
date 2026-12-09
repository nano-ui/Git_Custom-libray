#pragma once

namespace EditorGraph
{
	class NodeCatalog;

	class BehaviorTreeNodeRegistrar
	{
	public:
		//コンストラクタ
		BehaviorTreeNodeRegistrar();

		//デストラクタ
		~BehaviorTreeNodeRegistrar();

		//登録
		static void RegisterAll(NodeCatalog& catalog);

	private:
		//ルートノード登録
		static void RegistrarRootNode(NodeCatalog& catalog);

		//中間ノード登録
		static void RegistrarCompositeNode(NodeCatalog& catalog);

		//優先順位ノード登録
		static void RegistrarSelectorNode(NodeCatalog& catalog);

		//重み付きノード登録
		static void RegisterWeightedNode(NodeCatalog& catalog);

		//アクションノード登録
		static void RegistrarActionNode(NodeCatalog& catalog);

		//アニメーションノード登録
		static void RegistrarAnimationNode(NodeCatalog& catalog);
	};
}
