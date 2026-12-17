---
title: 両端回文木（Double-Ended Eertree）
documentation_of: //string/double_ended_eertree.hpp
library_category: string/palindrome
---

文字列の両端で 1 バイトずつ追加・削除しながら、回文部分文字列の種類数・総出現回数と、最長の回文接頭辞・接尾辞の長さを求めます。

```cpp
#include "lib/string/double_ended_eertree.hpp"
#include <cassert>

int main() {
	DoubleEndedEertree tree;
	tree.push_back('b');
	tree.push_front('a');
	tree.push_back('a');
	assert(tree.distinct_count() == 3); // "a", "b", "aba"
	assert(tree.palindrome_count() == 4);
	tree.push_front('x');
	assert(tree.longest_prefix() == 1);
	assert(tree.longest_suffix() == 3);
	tree.pop_back();
	tree.pop_front();
	assert(tree.size() == 2);
}
```

現在の文字列長を $$n$$ とします。文字は `char` で指定し、NUL と 128 以上の値を含む全 256 種類のバイトを扱えます。文字列長と `reserve` に渡す長さは 0 以上 `INT_MAX-2` 以下としてください。引数に既定値はありません。

| 操作 | 内容・返り値 | 時間計算量 |
| --- | --- | --- |
| `DoubleEndedEertree()` | 空文字列で構築 | $$O(1)$$ |
| `reserve(k)` | 長さ `k` までの領域を確保。現在の文字列は変えず、領域を縮めない。`void` | $$O(k)$$ |
| `push_front(c)` / `push_back(c)` | 先頭／末尾に `c` を追加。`void` | 償却 $$O(\log n)$$ |
| `pop_front()` / `pop_back()` | 先頭／末尾を削除。空のときは呼べない。`void` | $$O(1)$$ |
| `size()` / `empty()` | 現在の文字列長 `int` ／空かどうか `bool` | $$O(1)$$ |
| `distinct_count()` | 異なる空でない回文部分文字列の個数 `int` | $$O(1)$$ |
| `palindrome_count()` | 空でない回文部分文字列の総出現回数 `std::uint64_t`。重なる出現も数える | $$O(1)$$ |
| `longest_prefix()` / `longest_suffix()` | 最長の回文接頭辞／回文接尾辞の長さ `int` | $$O(1)$$ |

空文字列では回文の種類数・総出現回数・両端の回文長はいずれも 0 です。長さ 0・1 のとき、追加にかかる時間は定数時間です。

構築は $$O(1)$$ 時間・空間です。追加は領域の拡張時に $$O(n)$$ 時間、拡張がなければ $$O(\log n)$$ 時間で、償却 $$O(\log n)$$ 時間です。削除・取得は $$O(1)$$ 時間・追加空間です。`reserve(k)` は $$O(k)$$ 時間・追加空間です。これまでの最大文字列長と `reserve` に指定した最大長の大きい方を $$N$$ とすると、領域の拡張中を含めた使用空間は $$O(N)$$ です。
