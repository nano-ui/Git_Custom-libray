#pragma once

#include <vector>
#include <stdexcept>

template<typename  T>
class RingBuffer {
public:
	RingBuffer(size_t size) : buffer(size), max_size(size), head(0), tail(0), full(false) {}

	// データ追加(最大のとき、データは上書きする)
	void Add(const T& item) {
		// データ登録
		// ヘッダにデータを保存
		buffer[head] = item;

		// ヘッダをずらす(最大値を越えた場合は循環するように)
		head = (head + 1) % max_size;

		// バッファ領域が最大まで登録されている場合
		if (full) {
			// 取り出し位置をずらす。
			// ずらした位置が最大値を越えた場合は循環するように
			tail = (tail + 1) % max_size;
		}

		// 書き出し位置と呼び出し位置が同じときfullのフラグを立てる
		full = (head == tail) ? true : false;
	}

	// データ削除
	bool Delete(T& item) {
		// データが空の場合falseを返す
		if (Empty()) {
			return false;
		}

		// 呼び出し位置からデータを取り出す
		item = buffer[tail];

		// 呼び出し位置をずらす(最大値を越えた場合は循環するように)
		tail = (tail + 1) % max_size;

		// fullフラグをおろす
		full = false;

		return true;
	}
	// インデックスを指定して参照
	// 登録データが取り出されたときや最大値以上追加されたときは参照位置が変わるので注意
	T& At(size_t index) {
		// 空の場合、throw std::out_of_range("Buffer is empty");を実行する
		if (Empty()) {
			throw std::out_of_range("Buffer is empty");
		}
		// 登録されているデータ数を越えた値が指定された場合、throw std::out_of_range("Index out of range");を実行する
		if (index >= Size())
		{
			throw std::out_of_range("Index out of range");
		}

		// 取り出し位置からインデックスの値ずらした位置を計算(最大値を越えた場合は循環するように)
		size_t current_tail = (tail + index) % max_size;

		return buffer.at(current_tail);
	}

	bool Empty() const {
		return (!full && (head == tail));
	}

	bool FullBuffer() const {
		return full;
	}

	//バッファサイズ取得
	size_t Size() const {
		size_t size = max_size;

		if (!full) {
			if (head >= tail) {
				size = head - tail;
			}
			else {
				size = max_size + tail - head;
			}
		}

		return size;
	}

	size_t Capacity() const {
		return max_size;
	}

	//クリア
	void Clear()
	{
		head = 0;
		tail = 0;
		full = false;
	}

private:
	std::vector<T> buffer;	// バッファ保存領域
	size_t max_size;		// 最大値
	size_t head;			// 次のデータの書き込み先
	size_t tail;			// データの取り出し先
	bool full;				// データがバッファ領域最大まで入っているか
};