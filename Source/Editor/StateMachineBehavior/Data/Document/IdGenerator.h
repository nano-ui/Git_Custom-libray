#pragma once
#include <cstdint>

namespace EditorGraph
{
	class IdGenerator
	{
	public:
		//コンストラクタ
		explicit IdGenerator();

		//デストラクタ
		~IdGenerator();

		//初期64ビットIDの設定
		void SetInitialize64BitId(uint64_t id);

		//初期32ビットIDの設定
		void SetInitialize32BitId(uint32_t id);

		//IDの発行
		uint64_t Generate64Bit();

		//32ビットIDの発行
		uint32_t Generate32Bit();

		//最大IDの同期
		void SyncMax64BitId(uint64_t used_id);

		//32ビットの最大IDの同期
		void SyncMax32BitId(uint32_t used_id);

		//次のIDの確認
		uint64_t PeekNext64BitId()const;

		//次の32ビットIDの確認
		uint32_t PeekNext32BitId()const;

		//リセット
		void Reset();

	private:
		uint64_t bit64_initial_id;	//64ビットの初期ID
		uint64_t bit64_next_id;		//64ビットの次のID
		uint32_t bit32_initial_id;	//32ビットの初期ID
		uint32_t bit32_next_id;		//32ビットの次のID
	};
}
