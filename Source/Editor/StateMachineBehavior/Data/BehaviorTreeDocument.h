#pragma once
#include "GraphDocumentBase.h"
#include "BehaviorTreeTypes.h"

namespace EditorGraph
{
	class BehaviorTreeDocument : public EditorGraph::GraphDocumentBase
	{
	public:
		//コンストラクタ
		BehaviorTreeDocument(AssetId id = InvalidAssetId);

		//デストラクタ
		~BehaviorTreeDocument()override;

		//リセット
		void Reset()override;

	public:


	private:

	};
}

