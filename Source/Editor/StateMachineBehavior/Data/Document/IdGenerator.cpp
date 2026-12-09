#include "IdGenerator.h"
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include <algorithm>

//コンストラクタ
EditorGraph::IdGenerator::IdGenerator(uint64_t initial_id)
	:initial_id(initial_id)
	, next_id(initial_id)
{

}

//デストラクタ
EditorGraph::IdGenerator::~IdGenerator() = default;

//IDの発行
uint64_t EditorGraph::IdGenerator::Generate()
{
	return next_id++;
}

//最大IDの同期
void EditorGraph::IdGenerator::SyncMaxId(uint64_t used_id)
{
	if (used_id < initial_id)return;
	next_id = (std::max)(next_id, used_id + 1);
}

//次のIDの確認
uint64_t EditorGraph::IdGenerator::PeekNextId() const
{
	return next_id;
}

//リセット
void EditorGraph::IdGenerator::Reset()
{
	next_id = initial_id;
}