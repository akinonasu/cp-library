---
title: 一括素数判定の基数表
documentation_of: //components/is_prime_batch_bases.hpp
library_category: components/math
---

[一括素数判定](is_prime_batch.md)で、Miller–Rabin 法の 2 番目の底を選ぶ表です。通常は公開ヘッダーを include してください。

`is_prime_batch_detail::second_base(n)` は $$2^{32} \le n < 2^{60}$$ の奇数を `std::uint64_t` で受け取り、底を `std::uint32_t` で返します。この範囲では底 2 と返された底の両方で検査します。返された底だけでは判定できません。

表の作成には、Jan Feitsma と William Galway による列挙に基づく[底 2 の強擬素数一覧](https://miller-rabin.appspot.com/)（`2-SPRP-2-to-64.zip`）を使います。底 2 の強擬素数とは、底 2 の検査を通る合成数です。上記の範囲の全ての強擬素数を、`n` に `0x9e3779b97f4a7c15` を掛けた下位 64 bit のうち上位 17 bit で分類し、各組の合成数を全て棄却できる底を選びます。底の上位バイトを 16 組で共有し、下位バイトを組ごとに持ちます。

[生成プログラム](https://github.com/qandori/cp-library/blob/main/tools/generate_is_prime_batch_bases.cpp)に展開した一覧を標準入力で渡すと、ヘッダーを再生成できます。

```sh
g++ -O2 -std=c++23 tools/generate_is_prime_batch_bases.cpp -o /tmp/gen_bases
unzip -p 2-SPRP-2-to-64.zip 2-SPRP-2-to-64.txt | /tmp/gen_bases > /tmp/bases.hpp
cmp /tmp/bases.hpp components/is_prime_batch_bases.hpp
```

参照は $$O(1)$$ 時間・追加空間です。終端文字を含む表の保持領域は 139,777 バイトで、実行時の前計算・動的なメモリ確保はありません。
