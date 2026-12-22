---
title: "2 進の多倍長整数演算"
documentation_of: //components/bigint_binary.hpp
library_category: components/math
---

[16 進文字列の多倍長整数乗除算](bigint_hex.md) から使う内部部品です。`bigint_detail::binary::Words` は `std::vector<std::uint32_t>` で、基数 $$2^{26}$$ の桁を下位桁から格納します。各桁は $$[0,2^{26})$$ の範囲に収め、零は空配列、非零では末尾を非零とします。各入力は $$2^{22}$$ 桁以下とします。

`bigint_detail::binary` 名前空間で次の操作を使えます。引数には同じ値を指定でき、引数の配列は変更しません。

| 操作 | 内容・返り値 |
| --- | --- |
| `multiply(a, b)` | 2 つの `const Words &` を受け取り、積を `Words` で返す。一方が空なら空配列を返す |
| `divide(a, d)` | 被除数 `Words a` と除数 `const Words &d` を受け取り、商と余りを `std::pair<Words, Words>` で返す。除数が空なら `std::domain_error` を送出する |

乗算は筆算、[FFT 乗算](bigint_fft.md)、3 つの法を使う NTT のいずれかで求めます。FFT では 13 ビットずつに分割して各係数の絶対値を 4096 以下に抑えます。変換長は乗算で $$2^{19}$$ 以下、[ブロック除算](bigint_division.md) の中では $$2^{18}$$ 以下なので、丸め誤差は各係数で 0.5 未満です。NTT を使う場合は、繰り上げ前の係数の個数が $$2^{24}$$ 以下となり、各係数は 3 つの法の積より小さいので一意に復元できます。

## 計算量

入力の桁数の和を $$N$$、除数の桁数を $$M$$ とします。`multiply` は最悪 $$O(N\log N)$$ 時間です。`divide` は逆数を使って商を上位桁から求め、最悪 $$O(N\log M)$$ 時間です。除数が 1 桁なら $$O(N)$$ 時間です。両操作とも返り値を含む追加空間は $$O(N)$$ で、FFT の回転因子などの共有表は初回の準備・保持量ともに $$O(1)$$ です。
