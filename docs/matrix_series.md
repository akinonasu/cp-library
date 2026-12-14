---
title: 行列累乗和の二分法
documentation_of: //components/matrix_series.hpp
library_category: components/math
---

[行列](matrix.md)・[軽量版](matrix_light.md)・[mod 2 行列](matrix_mod2.md) の `pow_sum(k)` で共有する内部処理です。

`matrix_detail::binary_sum(const M& a, std::uint64_t k)` は正方行列 $$A$$ の累乗和 $$\displaystyle\sum_{i=0}^{k-1} A^i$$ を型 `M` で返します。`k = 0` では零行列、空の正方行列では空の正方行列を返します。型 `M` は零行列・単位行列の構築と加算・行列積に対応している必要があります。

次数を $$n$$ とすると、要素の演算が定数時間の場合、通常版・軽量版は最悪 $$O(n^3\log k)$$ 時間、追加空間 $$O(n^2)$$ です。mod 2 版は 1 行の 64 ビット語数を $$w=\lceil n/64\rceil$$ として最悪 $$O(n^2 w\log k)$$ 時間、追加空間 $$O(nw)$$ です。`k <= 2` では通常版・軽量版は $$O(n^2)$$ 時間、mod 2 版は $$O(nw)$$ 時間です。
