/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_IMPL_H
#define INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_IMPL_H

#include <gnuradio/anis/adaptive_notch_filter.h>
#include <gnuradio/fft/fft.h>
#include <cmath>
#include <vector>
#include <memory>
#include <algorithm>
#include <cstring>

#define UPDATE_INCREMENT 1

namespace gr {
namespace anis {

class adaptive_notch_filter_impl : public adaptive_notch_filter
{
private:

/*
=============================================================
Detection Stage
=============================================================
*/
    float detection_interval_s{1.f};

    // detector threshold multiplier (median bin power * threshold_multiplier)
    float threshold_multiplier_{20.f};

    std::vector<gr_complex> fft_buffer{};
    int fft_len{};
    std::unique_ptr<gr::fft::fft_complex_fwd> fft;

    int max_notches_{8};

    void detect_peaks();
    void rebuild_fft_plan();

/*
=============================================================
Adaptive Stage
=============================================================
*/
    struct notch_state {
        float omega{440.f};
        float omega_target{440.f};
        int miss_ctr{};

        gr_complex x_prev{};
        gr_complex y_prev{};
        gr_complex g_prev{};
        int update_ctr{}; // update increment count

    };
    std::vector<notch_state> notches{};

    // expose bandwidth in Hz; derive r from it
    float notch_bw_hz_{5.f};
    float r{0.97f};

    float epsilon{1e-12f};
    float step{0.001f};

    float _fs{32000.f};

    static constexpr uint64_t REPORT_INTERVAL = 32000;
    static constexpr float MAX_DELTA_OMEGA_HZ = 5.f;
    static constexpr float MIN_DELTA_OMEGA_HZ = 0.f;

    static constexpr float omega_smooth_alpha = 0.001f;
    static constexpr float max_slew_hz_per_s = 50.0f;

    void update_notches(int noutput_items, const gr_complex* in, gr_complex* out);

    void update_r_from_bw();

/*
=============================================================
Debugging
=============================================================
*/
    bool debug_log_enabled{true};
    uint64_t log_counter{};
    void print_debug_log();

public:
    adaptive_notch_filter_impl(float sample_rate_hz,
                              float threshold_multiplier,
                              float notch_bw_hz,
                              int max_notches);
    ~adaptive_notch_filter_impl();

    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items);

    void set_sample_rate(float sample_rate_hz) override;
    float sample_rate() const override;

    void set_threshold_multiplier(float m) override;
    float threshold_multiplier() const override;

    void set_notch_bw_hz(float bw_hz) override;
    float notch_bw_hz() const override;

    void set_max_notches(int n) override;
    int max_notches() const override;
};

} // namespace anis
} // namespace gr

#endif /* INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_IMPL_H */
