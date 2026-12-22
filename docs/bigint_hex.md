---
title: "16 進文字列の多倍長整数乗除算"
documentation_of: //math/bigint_hex.hpp
library_category: math
---

符号付きの 16 進整数を文字列で受け取り、積や商と余りを同じ形式で返します。加算には [bigint_add_hex](bigint_add.md) を使えます。

```cpp
#include "lib/math/bigint_hex.hpp"
#include <cassert>
#include <string_view>
#include <vector>

assert(bigint_multiply_hex("-123", "F") == "-110D");
auto [q, r] = bigint_divmod_hex("-123", "F");
assert(q == "-13" && r == "-6");

std::string_view pairs = "FF 10  -12 5";
std::vector<char> buffer(2 * pairs.size());
auto products = bigint_multiply_hex_batch(pairs, buffer, '/');
assert(products == "FF0/-5A/");
auto results = bigint_divmod_hex_batch(pairs, buffer, '/', ',');
assert(results == "F,F/-3,-3/");
```

各整数は `0`〜`9` と大文字の `A`〜`F` を使い、1 桁以上で表します。先頭に `+` または `-` を 1 つ付けられ、先頭の 0 も許します。`0x` は付けません。結果には先頭の余分な 0 や正の符号を付けず、零は常に `0` とします。各整数は符号と先頭の余分な 0 を除いて $$13\cdot 2^{21}$$ 桁以下とし、入力の形式は呼び出し側で保証してください。

除算は `a / b` の商を零に向かって丸め、余りは零または被除数 `a` と同符号です。商を $$q$$、余りを $$r$$ とすると $$a=qb+r$$、$$\lvert r\rvert < \lvert b\rvert$$ です。除数が零なら `std::domain_error` を送出します。

## 操作

入力の合計バイト数を $$N$$、1 組の整数の合計バイト数の最大値を $$L$$、除数の桁数の最大値を $$M$$ とします。$$N$$ には一括入力の空白も含めます。単体の演算では $$L=N$$ です。

| 操作 | 内容・返り値 | 最悪時間 | 追加空間 |
| --- | --- | --- | --- |
| `bigint_multiply_hex(a, b)` | 2 つの `std::string_view` の表す整数の積を `std::string` で返す | $$O(N\log N)$$ | $$O(N)$$ |
| `bigint_divmod_hex(a, b)` | 2 つの `std::string_view` を被除数・除数の順に指定し、商と余りを `std::pair<std::string, std::string>` で返す | $$O(N\log M)$$ | $$O(N)$$ |
| `bigint_multiply_hex_batch(input, buffer, separator = '\n')` | 入力の各組の積の後に `separator` を付け、書き込んだ範囲を `std::string_view` で返す | $$O(N\log L)$$ | $$O(L)$$ |
| `bigint_divmod_hex_batch(input, buffer, separator = '\n', between = ' ')` | 各組の商・`between`・余り・`separator` の順に書き込み、その範囲を `std::string_view` で返す | $$O(N\log M)$$ | $$O(L)$$ |

一括入力 `std::string_view input` には空白・タブ・改行などの空白文字で区切った偶数個の整数を渡します。先頭・末尾・連続した空白を許します。先頭から 2 個ずつ組にして同じ順序で処理し、同じ組の重複も許します。区切り文字 `separator`・`between` は `char` 型で、最後の組にも `separator` が付きます。空入力と空白だけの入力では空のビューを返します。

`std::span<char> buffer` は入力と重ならない領域を乗算では $$N$$ バイト以上、除算では $$2N$$ バイト以上用意します。出力は `buffer` の末尾にあり、終端のヌル文字は付きません。結果より前の領域も書き換えることがあります。返り値を使う間は参照先を保持してください。零除算の例外が発生した場合も `buffer` の一部を書き換えていることがあります。

## 計算量

[2 進の多倍長整数演算](bigint_binary.md) を使います。乗算は単体で $$O(N\log N)$$ 時間、一括で $$O(N\log L)$$ 時間です。除算はどちらも $$O(N\log M)$$ 時間で、除数が全て 1 桁なら $$O(N)$$ 時間です。整数がない場合は入力の走査だけを行います。追加空間は単体で返り値を含め $$O(N)$$、一括で `buffer` を除き $$O(L)$$ です。16 進 2 桁への変換表（256 要素、1024 バイト）や FFT の回転因子などの共有表は固定長で、初回の準備と保持量はともに $$O(1)$$ です。
