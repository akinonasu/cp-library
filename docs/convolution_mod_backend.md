---
title: 任意法畳み込みの変換方式の選択
documentation_of: //components/convolution_mod_backend.hpp
library_category: components/convolution
---

[任意法・整数畳み込み](https://qandori.github.io/cp-library/convolution/convolution_mod.hpp.html) の内部部品です。`convolution_mod_detail::FullBackend` は、係数の上界と入力長に応じて使う素数と作業領域を決めます。

`convolution(a,b,mod,bound)` は非負整数列の積の各係数が $$bound$$ 以下で、`fits(bound)` が真のときに使います。法は正とし、1 個または 2 個の素数で求めた積を復元して、法で割った余りを `std::vector<Word>` で返します。上界が大きい場合は呼び出し元が別の経路を選びます。

入力長の和を $$n$$ として、時間は $$O(n\log n)$$、追加空間は $$O(n)$$ です。
