---
title: KMP 法（パターン検索）
documentation_of: //string/kmp.hpp
library_category: string/pattern_matching
---

`kmp_search(text,pattern)` は、本文 `text` にパターン `pattern` が連続して現れる開始位置を `std::vector<int>` で返します。位置は 0 始まりの昇順です。出現が重なってもすべて数え、同じ位置は一度だけ返します。

```cpp
#include "lib/string/kmp.hpp"
#include <cassert>
#include <vector>

int main() {
	assert((kmp_search("ababa", "aba") == std::vector<int>{0, 2}));
	std::vector<int> text{-1, 8, 8, -1}, pattern{8};
	assert((kmp_search(text, pattern) == std::vector<int>{1, 2}));
}
```

本文の長さを $$n$$、パターンの長さを $$m$$ とします。パターンが空なら 0 から $$n$$ までの全位置を返し、両方が空なら `{0}` を返します。一致しなければ空配列です。

引数に既定値はありません。各列は `std::string_view`、`std::vector<T, Allocator>`、固定長・動的長の `std::span<T>` または `std::span<const T>` で指定します。同じ要素型を使い、`==` は同値関係としてください。`vector<bool>` は対象外です。各列の長さは `INT_MAX` 以下です。文字列はバイト単位で扱い、長さを指定した `string_view` なら NUL を含む全バイトを検索できます。

要素の比較を定数時間とすると、[Prefix Function](prefix_function.md) の前計算を含む時間は $$O(n+m)$$ です。追加空間は $$O(m)$$ で、別途、出現数を $$k$$ として返り値に $$O(k)$$ の空間を使います。
