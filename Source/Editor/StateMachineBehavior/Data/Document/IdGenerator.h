#pragma once
#include <cstdint>
#include <algorithm>

namespace EditorGraph
{
	template<typename T>
	class IdGenerator
	{
	public:
		//コンストラクタ
		explicit IdGenerator(T initial_id)
			:initial_id(initial_id)
			, next_id(initial_id)
		{
		}

		//デストラクタ
		~IdGenerator() = default;

		//IDの発行
		T Generate()
		{
			return next_id++;
		}

		//最大IDの同期
		void SyncMaxId(T used_id)
		{
			if (used_id < initial_id)return;
			next_id = (std::max)(next_id, used_id + 1);
		}

		//次のIDの確認
		T PeekNextId()const
		{
			return next_id;
		}

		//リセット
		void Reset()
		{
			next_id = initial_id;
		}

	private:
		T initial_id;	//初期ID
		T next_id;		//次のID
	};
}
