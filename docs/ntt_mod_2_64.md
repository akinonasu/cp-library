---
title: "mod 2^64 の畳み込み用 NTT"
documentation_of: //components/ntt_mod_2_64.hpp
library_category: components/convolution
---

[mod 2^64 の畳み込み](https://qandori.github.io/cp-library/convolution/convolution_mod_2_64.hpp.html) で、素数ごとに巡回畳み込みを求める内部部品です。通常は `convolution_mod_2_64(a, b)` を使います。

`ntt_u64_detail::Kernel k(prime, table, n)` は `primes` の要素を法の情報として受け取り、長さ $$n$$ の変換に使う表を `table` に作ります。$$n$$ は $$2^{13} \le n \le 2^{20}$$ を満たす 2 の冪です。`table` は `Kernel::table_size(n)` 個の `std::uint32_t` を格納できる領域で、変換が終わるまで保持します。

`k.run(left, right, out, work, n, full, second, used = 0)` は 2 つの `std::uint64_t` 配列を符号付き 64 bit 整数のビット列として扱い、[係数復元](https://qandori.github.io/cp-library/components/convolution_mod_2_64_crt.hpp.html) に使う重みを掛けた剰余を `out` に書きます。返り値は `void` です。`full` と `second` はそれぞれ `left` と `right` の長さを指定し、真なら $$n$$、偽なら $$n/2$$ として残りを 0 とします。

既定の `used = 0` では全係数を求めます。積の非零係数が先頭 $$c$$ 個に収まると分かっている場合、$$1 \le c \le n$$ として、`Mode::Both` と `Mode::Square` では `used` に `Kernel::extent(n, c)` の返す `std::size_t` を指定できます。この場合は先頭 `used` 個が得られ、残りには書き込みません。`extent` は $$O(1)$$ 時間・空間です。

各領域は 32 byte 境界にそろえます。`out` と `work` はそれぞれ、全係数を求めるときは $$n+1$$ 個以上、範囲を指定するときは `used + 1` 個以上の `std::uint32_t` の領域で、末尾の余分な 1 個も読み取り可能にします。`work` は 256 bit ベクトルへのポインタで渡します。`left` は読み終えてから `work` として再利用でき、ほかの領域は重ねません。Linux x86_64 / GCC で AVX2 対応を確認してから使います。

既定の `Mode::Both` は両方の入力を変換します。`k.run<Mode::Square>(...)` は `left` を二乗します。同じ短い列を繰り返し掛ける場合は、右の入力の最初の段を `work` に計算してから `Mode::Keep` で残りの段を計算・保存し、同じ法と長さの `Mode::Reuse` にそのまま渡します。この 3 種類のモードでは `right` と `second` は使いません。

表の作成は $$O(n)$$ 時間・空間、巡回畳み込みは $$O(n\log n)$$ 時間です。入出力・表・作業配列を合わせた使用空間は $$O(n)$$ です。
