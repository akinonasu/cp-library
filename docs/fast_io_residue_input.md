---
title: 剰余列の一括入力
documentation_of: //components/fast_io_residue_input.hpp
library_category: components/util
---

[整数の一括入出力](https://qandori.github.io/cp-library/components/fast_io_bulk.hpp.html) を使って、空白で区切られた非負整数を読み込む内部部品です。

`fast_io_detail::ResidueInput input(file)` の既定の入力元は `stdin` です。`input.read(value)` は整数 1 個の読み取りに成功すると `true` を返します。`read_unsigned(input,values)` は `std::span<unsigned>` の全要素を順に埋めます。返り値は `void` で、空なら値を読みません。要素数分の有効な入力が必要で、法による変換は行いません。

通常ファイルではメモリマップを利用でき、固定桁数で読めない部分は汎用の読み取りに切り替えます。Linux x86_64 / GCC では第 2 引数 `populate_limit` に、先頭から読む通常ファイルをマップ時に先読みするサイズの上限をバイト単位で指定できます。型は `std::size_t`、既定値は $$2^{24}$$ です。

Linux x86_64 / GCC では、読み取った範囲を再利用しないときに `input.discard_read_pages()` を呼べます。マップした通常ファイルで読み終えたページの解放を OS に依頼します。実際の解放は保証されません。入力位置は変わらず、返り値は `void` です。

読み取るバイト数を $$B$$、ファイルサイズを $$F$$ とします。先読みするときは初期化に $$O(F)$$ 時間、それ以外の初期化は $$O(1)$$ 時間です。読み取りは $$O(B)$$ 時間、ページ解放の依頼は $$C$$ 回の呼び出し全体で $$O(F+C)$$ 時間です。マップ領域は $$O(F)$$、出力先とマップを除いた作業空間は固定幅整数の有効な入力で $$O(1)$$ です。
