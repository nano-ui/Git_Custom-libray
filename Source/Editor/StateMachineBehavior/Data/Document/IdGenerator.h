#pragma once
#include <type_traits>

namespace EditorGraph
{
	template<typename T>
	class IdGenerator
	{
	public:
		static_assert(std::is_unsigned_v<T> && !std::is_same_v<T, bool>, "bool以外の符号なし型を指定してください");

		//コンストラクタ
		explicit IdGenerator(T init_id)
			:initial_id(init_id)
			, next_id(init_id)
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
			T value = static_cast<T>(used_id + 1);
			if (value > next_id)next_id = value;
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
