#pragma once
#include "GraphTypes.h"
#include <cstdint>

namespace EditorGraph
{
	class IdGenerator
	{
	public:
		//コンストラクタ
		explicit IdGenerator(uint64_t initial_id);

		//デストラクタ
		~IdGenerator();

		//IDの発行
		uint64_t Generate();

		//最大IDの同期
		void SyncMaxId(uint64_t used_id);

		//次のIDの確認
		uint64_t PeekNextId()const;

		//リセット
		void Reset();

	private:
		uint64_t initial_id;	//初期ID
		uint64_t next_id;		//次のID
	};
}
