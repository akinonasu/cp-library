---
title: 相異なる部分文字列の個数
documentation_of: //string/distinct_substrings.hpp
library_category: string/substring
---

```cpp
#include "lib/string/distinct_substrings.hpp"
#include <cassert>

int main() {
	assert(distinct_substrings("banana") == 15);
	assert(distinct_substrings("aaaa") == 4);
	assert(distinct_substrings("") == 0);
}
```

`distinct_substrings(std::string_view s)` は、`s` の空でない連続部分文字列が何種類あるかを `std::uint64_t` で返します。出現位置が異なっても内容が同じなら 1 回だけ数えます。空文字列の答えは 0 です。引数の既定値はありません。

長さ $$n$$ はバイト単位で、`INT_MAX` 未満とします。値 0 を含む任意のバイト列を渡せます。入力を変更せず、呼び出し後に入力への参照を保持しません。

通常版・軽量版ともに最悪 $$O(n)$$ 時間・追加空間です。前計算や共有表はありません。
