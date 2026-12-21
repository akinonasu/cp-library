---
title: "10 進文字列の多倍長整数加算"
documentation_of: //math/bigint_add.hpp
library_category: math
---

符号付きの 10 進文字列を足し、和を 10 進文字列で返します。積や商も計算する場合や、途中結果を整数として使い続ける場合は [BigInt](bigint.md) を使えます。

```cpp
#include "lib/math/bigint_add.hpp"
#include <cassert>
#include <string_view>
#include <vector>

assert(bigint_add("-99999999999999999999", "+100000000000000000000") == "1");
assert(bigint_add("-000", "+0") == "0");

std::string_view pairs = "999 1  -80 3  9 -9";
std::vector<char> buffer(pairs.size());
auto sums = bigint_add_batch(pairs, buffer, ',');
assert(sums == "1000,-77,0,");
```

整数は 1 桁以上の半角数字で表し、先頭に `+` または `-` を 1 つ付けられます。先頭の 0 を許します。和には先頭の余分な 0 や正の符号を付けず、零は常に `0` とします。入力の書式は呼び出し側で保証してください。

引数に渡す文字列の合計バイト数を $$N$$ とします。一括加算では入力の区切り文字も数えます。

| 操作 | 内容・返り値 | 時間計算量 | 追加空間 |
| --- | --- | --- | --- |
| `bigint_add(a, b)` | 2 つの `std::string_view` の表す整数の和を `std::string` で返す | $$O(N)$$ | 返り値を含めて $$O(N)$$ |
| `bigint_add_batch(input, buffer, separator = '\n')` | `std::string_view input` 内の整数を先頭から 2 個ずつ足し、和の後に毎回 `char separator` を付けた結果を `std::span<char> buffer` に書く。結果の範囲を `std::string_view` で返す | $$O(N)$$ | `buffer` を除いて $$O(1)$$ |

一括加算には、空白・タブ・改行などの空白文字で区切った偶数個の整数を渡します。先頭・末尾・連続した空白を許します。入力順を保ち、同じ組もその都度処理します。最後の和にも区切り文字が付きます。空入力と空白だけの入力では空のビューを返します。

`buffer` は入力と重ならない領域を $$N$$ バイト以上用意してください。返り値は `buffer` の末尾にある結果を参照し、終端のヌル文字は付きません。結果より前の領域も書き換えることがあります。返り値を使う間は、参照先のメモリを保持してください。

通常版・軽量版ともに、各操作の最悪時間は $$O(N)$$ です。単体の加算は返り値を含めて $$O(N)$$、一括加算は呼び出し側の出力領域以外に $$O(1)$$ の空間を使います。実行時の前計算はなく、AVX2 を使う場合は一括加算で 64 バイトの定数表を共有します。
