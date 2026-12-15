---
title: FFT と NTT を併用する畳み込み
documentation_of: //components/convolution_mod_mixed.hpp
library_category: components/convolution
---

[3 素数による畳み込みの復元](https://qandori.github.io/cp-library/components/convolution_mod_crt.hpp.html) から利用する内部部品です。法は $$1\,000\,000\,007$$ です。

`convolution_mod_detail::mixed::Product::multiply(left,right,out,scratch,n)` は長さ $$n$$ にゼロ埋めした入力を中心化し、FFT による近似値と NTT による剰余を組み合わせます。AVX2 対応を確認した上で `enabled(n)` が真の場合に使います。最近接丸め、入力のノルム、復元時の判定のいずれかが条件を満たさない場合は、入力を元の状態にして `false` を返します。呼び出し元は 3 素数で再計算します。成功時は `out` に結果を書いて `true` を返し、入力領域は変更されることがあります。

時間は最悪 $$O(n\log n)$$、作業バッファを含む追加空間は $$O(n)$$ です。
