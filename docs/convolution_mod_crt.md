---
title: 3 素数による畳み込みの復元
documentation_of: //components/convolution_mod_crt.hpp
library_category: components/convolution
---

[任意法・整数畳み込み](https://qandori.github.io/cp-library/convolution/convolution_mod.hpp.html) で法が $$1\,000\,000\,007$$ のときに使う内部部品です。Linux x86_64 の GCC で AVX2 を使います。

`convolution_mod_detail::DenseProduct<Hybrid>::fits(n,m)` で非空の入力長と CPU の対応を確認します。出力長は $$2^{13}$$ より大きく $$2^{20}$$ 以下で、長い方の入力長は短い方の 8 倍未満に限ります。`run(a,b)` は長い方を先に渡し、積の係数を低次から `std::vector<Word>` で返します。

両方が定数列なら各次数に寄与する項数を使います。`CrtProduct` はそれ以外の積を 3 素数で求め、中国剰余定理で復元します。`Hybrid` を指定すると、対応する長さでは先にその方式を試します。

出力長を $$L$$ として、定数列同士は $$O(L)$$ 時間、それ以外は最悪 $$O(L\log L)$$ 時間です。追加空間は $$O(L)$$ です。
