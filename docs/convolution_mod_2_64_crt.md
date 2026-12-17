---
title: "mod 2^64 の畳み込みの係数復元"
documentation_of: //components/convolution_mod_2_64_crt.hpp
library_category: components/convolution
---

[mod 2^64 の畳み込み](https://qandori.github.io/cp-library/convolution/convolution_mod_2_64.hpp.html) で 5 つの素数について得た剰余から積の下位 64 bit を復元する内部部品です。通常は `convolution_mod_2_64(a, b)` を使います。

入力長を $$n,m$$ とします。Linux x86_64 / GCC で AVX2 対応を確認し、`ntt_u64_detail::Product::fits(n, m)` が `true` を返すときに使えます。どちらかが空のときは `false` です。

`ntt_u64_detail::Product product(n, m)` の `large()` と `small()` は長い方と短い方の入力先を `std::uint64_t *` で返します。長さが同じならどちらにどちらの入力を置いても構いません。両方を定数項から順に埋め、次のいずれかを 1 回だけ呼びます。計算中に入力領域を書き換えます。

- `product.values<T>()` は符号なし 64 bit 整数型 `T` の `std::vector<T>` で積の係数を返します。長さは $$n+m-1$$ です。
- `product.multiply(emit)` は係数を先頭から順に分けて `emit(data, count)` に渡し、`void` を返します。`data` は `const std::uint64_t *`、`count` は `std::size_t` です。各回で先頭から `count` 個をコールバック内で読み取れます。ポインタの指す先は呼び出しが終わると再利用されます。

$$L=n+m$$ とすると、適用条件の判定と入力先の取得は $$O(1)$$ 時間、入力領域の準備は $$O(L)$$ 時間です。積の計算はコールバック内の処理を除いて $$O(L\log L)$$ 時間です。入力領域と変換表を含む使用空間は $$O(L)$$ で、共有する定数は $$O(1)$$ 空間です。

長い方を `a`、短い方を `b` として、長さがそれぞれ $$n,m$$ で $$65 \le m \le 65536$$、$$n \ge 8m$$ の場合は `ntt_u64_detail::blocked(a, b)` も使えます。両方とも同じ符号なし 64 bit 整数型 `T` の `std::vector<T>` を渡します。入力を変更せず、積を長さ $$n+m-1$$ の `std::vector<T>` で返します。時間は $$O(n\log m)$$、返り値を除いた追加空間は $$O(m)$$ です。
