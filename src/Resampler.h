#pragma once
// Resampler.h
//
// SPDX-License-Identifier: MIT
// Copyright (c) 2026 FmGenEngine contributors
//
// チップ本来のレートの列を、出力のレートの列に変換する。
//
// 補間の方式を足すには:
//   1. 核 (LinearKernel と同じ形の構造体) を書く
//   2. ResampleMethod に番号を足し、makeResampler に対応を足す
// 変換の枠 (ソースの持ち越し、位置の計算) は KernelResampler が持つので、核は
// 連続する kTaps 個のソースから 1 つの値を作る所だけを書けばよい。

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <memory>
#include <stdexcept>
#include <vector>

// =========================================================
//  補間の方式
// =========================================================
enum class ResampleMethod : uint32_t {
    Linear,
};
constexpr ResampleMethod kDefaultResampleMethod = ResampleMethod::Linear;

// =========================================================
//  変換の元になる列
// =========================================================
class NativeSource {
public:
    // 本来のレートで n サンプル進め、l / r に書く (加算ではない)
    virtual void generateNative(float* l, float* r, uint32_t n) = 0;
protected:
    ~NativeSource() = default;
};

class StereoResampler {
public:
    virtual ~StereoResampler() = default;
    // ソースのレートは src_num / src_den Hz の分数で渡す。clock/64 や clock/144 は
    // 整数にならないため。
    virtual void setup(uint64_t src_num, uint32_t src_den, uint32_t dst_rate) = 0;
    virtual void process(NativeSource& source, float* out_l, float* out_r, uint32_t samples) = 0;
};

// =========================================================
//  核
//
//  kTaps  : 使うソースの数 (2 以上の偶数)
//  setup(): ソースのレート / 出力のレートを受け取る。遮断周波数をこの比で変える
//           方式のためのもの
//  at()   : w[0] 〜 w[kTaps-1] から、w[kTaps/2-1] と w[kTaps/2] の間を frac (0 以上
//           1 未満) で分ける点の値を返す
// =========================================================
struct LinearKernel {
    static constexpr uint32_t kTaps = 2;
    void setup(double /*ratio*/) {}
    float at(const float* w, float frac) const { return w[0] + (w[1] - w[0]) * frac; }
};

// =========================================================
//  KernelResampler<Kernel>
//
//  チップは呼び出しをまたいで連続した 1 本の列を出すので、ソースは必要な分だけ
//  生成し、まだ使い終わっていないサンプルを m_carry に持ち越す。生成したサンプルを
//  捨てると、捨てた分だけチップの時間が先に進み、音程がずれて呼び出しの境目で波形が
//  跳ぶ。
//
//  始まりは、ソースの前に 0 が kTaps-1 個あるものとして扱う。そのぶん出力は
//  kTaps/2 ソースサンプル遅れるが、どの核でも、チップの時間が出力の時間より
//  1 サンプルより先に進むことはない。
//
//  レートが等しいときは、ソースをそのまま出す。
// =========================================================
template<class Kernel>
class KernelResampler final : public StereoResampler {
    static constexpr uint32_t kTaps = Kernel::kTaps;
    static_assert(kTaps >= 2 && kTaps % 2 == 0, "kTaps は 2 以上の偶数");

public:
    void setup(uint64_t src_num, uint32_t src_den, uint32_t dst_rate) override {
        const uint64_t dst = static_cast<uint64_t>(src_den) * dst_rate;
        m_passthrough = src_num == dst;
        m_phase_inc   = (src_num << 32) / dst;
        // m_carry と m_phase は残す。実行中にレートが変わったとき (OPN 系の prescale) に、
        // 直前の値から続けるため。
        m_kernel.setup(static_cast<double>(src_num) / static_cast<double>(dst));
    }

    void process(NativeSource& source, float* out_l, float* out_r, uint32_t samples) override {
        if (samples == 0) return;
        if (m_passthrough) {
            source.generateNative(out_l, out_r, samples);
            return;
        }

        // 位置 (32.32 固定小数) は m_carry の先頭を 0 番とした添字。位置 p の値には、
        // floor(p) から kTaps 個のソースを使う。
        const uint64_t last_pos = m_phase + static_cast<uint64_t>(samples - 1) * m_phase_inc;
        const uint64_t end_pos  = m_phase + static_cast<uint64_t>(samples) * m_phase_inc;
        const uint32_t consumed = static_cast<uint32_t>(end_pos >> 32);
        // 次回の先頭は consumed 番。そこから kTaps-1 個は、今回使わなくても持ち越す
        const uint32_t total = (std::max)(static_cast<uint32_t>(last_pos >> 32) + kTaps,
                                          consumed + kTaps - 1);
        const uint32_t fresh = total > m_carry_n ? total - m_carry_n : 0;
        const uint32_t have  = m_carry_n + fresh;

        for (size_t c = 0; c < 2; ++c) {
            if (m_work[c].size() < have) m_work[c].resize(have);
            std::copy_n(m_carry[c].data(), m_carry_n, m_work[c].data());
        }
        if (fresh > 0)
            source.generateNative(m_work[0].data() + m_carry_n, m_work[1].data() + m_carry_n, fresh);

        float* const out[2] = { out_l, out_r };
        for (size_t c = 0; c < 2; ++c) {
            const float* const w = m_work[c].data();
            uint64_t p = m_phase;
            for (uint32_t i = 0; i < samples; ++i) {
                const float frac = static_cast<float>(static_cast<uint32_t>(p)) * (1.0f / 4294967296.0f);
                out[c][i] = m_kernel.at(w + (p >> 32), frac);
                p += m_phase_inc;
            }
        }

        m_carry_n = have - consumed;
        assert(m_carry_n >= kTaps - 1 && m_carry_n <= kTaps);
        for (size_t c = 0; c < 2; ++c)
            std::copy_n(m_work[c].data() + consumed, m_carry_n, m_carry[c].data());
        m_phase = end_pos - (static_cast<uint64_t>(consumed) << 32);
    }

private:
    Kernel   m_kernel;
    bool     m_passthrough = true;
    uint64_t m_phase_inc = 0, m_phase = 0;
    std::array<std::array<float, kTaps>, 2> m_carry{};
    uint32_t                                m_carry_n = kTaps - 1;
    std::array<std::vector<float>, 2>       m_work;
};

inline std::unique_ptr<StereoResampler> makeResampler(ResampleMethod method) {
    switch (method) {
        case ResampleMethod::Linear: return std::make_unique<KernelResampler<LinearKernel>>();
    }
    throw std::invalid_argument("unknown resample method");
}
