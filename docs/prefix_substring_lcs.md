---
title: Prefix-Substring LCS
documentation_of: //string/prefix_substring_lcs.hpp
library_category: string/distance
---

片方の列の接頭辞と、もう片方の列の連続した区間を指定し、最長共通部分列の長さを繰り返し求めます。共通部分列を選ぶときは、順序を保って要素を飛ばせます。

```cpp
#include "lib/string/prefix_substring_lcs.hpp"
#include <cassert>

int main() {
	PrefixSubstringLCS index("abcde", "xacez");
	assert(index.query(4, 1, 4) == 2); // "abcd", "ace"
	assert(index.query(5, 1, 4) == 3);
	assert(index.query(5, 2, 2) == 0);
}
```

列 `s` の長さを $$m$$、列 `t` の長さを $$n$$ とします。添字は 0 始まり、区間は半開です。引数に既定値はありません。

- `PrefixSubstringLCS(s,t)` で構築します。空列も指定でき、構築後は入力を参照しません。
- `query(a,l,r)` は `s[0,a)` と `t[l,r)` の最長共通部分列の長さを `int` で返します。$$0\le a\le m$$、$$0\le l\le r\le n$$ としてください。重複する要素も別の位置として使えます。片方の範囲が空、または共通の要素がない場合は 0 を返します。

各列は `std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` で指定します。同じ要素型を使い、`==` は同値関係としてください。`vector<bool>` は対象外です。文字列はバイト単位で扱い、長さを指定した `string_view` では NUL も扱えます。各列の長さは `INT_MAX` 以下とし、前計算の表を確保できる範囲で使ってください。

要素の比較を定数時間とすると、構築時間・保持空間は $$O(mn)$$ です。片方の列が空なら表は不要で、構築時間・保持空間は $$O(1)$$ です。`query` は $$n\le 2048$$ では $$O(r-l)$$ 時間、それより長い列では $$O(\sqrt n)$$ 時間です。いずれも追加空間は $$O(1)$$ です。
