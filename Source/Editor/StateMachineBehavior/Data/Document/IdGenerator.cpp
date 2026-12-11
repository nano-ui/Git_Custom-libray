#include "IdGenerator.h"
#include "Editor\StateMachineBehavior\Data\Document\GraphTypes.h"
#include <algorithm>

//コンストラクタ
EditorGraph::IdGenerator::IdGenerator()
	:bit64_initial_id(0)
	, bit64_next_id(0)
	, bit32_initial_id(0)
	, bit32_next_id(0)
{

}

//デストラクタ
EditorGraph::IdGenerator::~IdGenerator() = default;

//初期64ビットIDの設定
void EditorGraph::IdGenerator::SetInitialize64BitId(uint64_t id)
{
	bit64_initial_id = id;
	bit64_next_id = id;
}

//初期32ビットIDの設定
void EditorGraph::IdGenerator::SetInitialize32BitId(uint32_t id)
{
	bit32_initial_id = id;
	bit32_next_id = id;
}

//IDの発行
uint64_t EditorGraph::IdGenerator::Generate64Bit()
{
	return bit64_next_id++;
}

//32ビットIDの発行
uint32_t EditorGraph::IdGenerator::Generate32Bit()
{
	return bit32_next_id++;
}

//最大IDの同期
void EditorGraph::IdGenerator::SyncMax64BitId(uint64_t used_id)
{
	if (used_id < bit64_initial_id)return;
	bit64_next_id = (std::max)(bit64_next_id, used_id + 1);
}

//32ビットの最大IDの同期
void EditorGraph::IdGenerator::SyncMax32BitId(uint32_t used_id)
{
	if (used_id < bit32_initial_id)return;
	bit32_next_id = (std::max)(bit32_next_id, used_id + 1);
}

//次のIDの確認
uint64_t EditorGraph::IdGenerator::PeekNext64BitId() const
{
	return bit64_next_id;
}

//次の32ビットIDの確認
uint32_t EditorGraph::IdGenerator::PeekNext32BitId() const
{
	return bit32_next_id;
}

//リセット
void EditorGraph::IdGenerator::Reset()
{
	bit64_next_id = bit64_initial_id;
	bit32_next_id = bit64_initial_id;
}