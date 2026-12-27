#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Recording {

// Brings the user's side of a call to the loudness of the other side. The
// microphones of phones differ by 30 dB and more: some codecs record at a low
// fixed level. The gain follows the loudest speech of the last seconds, so it
// doesn't pump between words, and it never lifts the noise of a silent room
// to where it would be heard.
class Loudness {
public:
    explicit Loudness(int rate)
        : m_block(rate / 50), m_forget(std::exp(-1. / (rate * 3.))), m_rise(1. - std::exp(-1. / (rate * .05))) {}

    int16_t operator()(int16_t x) {
        const double size = std::abs(double(x));
        m_loud = std::max(size, m_loud * m_forget);
        m_peak = std::max(m_peak, size);
        if (++m_count == m_block) {
            // The quietest moments are the noise. Without any it is taken to
            // be louder, by 6 dB a second.
            m_noise = std::clamp(m_peak, 1., m_noise * 1.014);
            m_peak = 0.;
            m_count = 0;
        }
        const double wanted = std::max(1., std::min({Most, Quietest / m_noise, Ceiling / std::max(1., m_loud)}));
        m_gain = wanted < m_gain && m_loud * m_gain > Ceiling ? wanted : m_gain + m_rise * (wanted - m_gain);
        return int16_t(std::lround(std::clamp(x * m_gain, -32767., 32767.)));
    }

private:
    static constexpr double Most = 24., Ceiling = 12500., Quietest = 100.;
    const int m_block;
    const double m_forget, m_rise;
    double m_loud = 0., m_noise = 1., m_peak = 0., m_gain = 1.;
    int m_count = 0;
};
} // namespace Recording
