/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "adaptive_notch_filter_impl.h"
#include <gnuradio/io_signature.h> 

namespace gr {
namespace anis {

using input_type = gr_complex;
using output_type = gr_complex;

adaptive_notch_filter::sptr adaptive_notch_filter::make(float sample_rate_hz,
                                                        float threshold_multiplier,
                                                        float notch_bw_hz,
                                                        int max_notches)
{
    return gnuradio::make_block_sptr<adaptive_notch_filter_impl>(
        sample_rate_hz, threshold_multiplier, notch_bw_hz, max_notches);
}


/*
 * The private constructor
 */
adaptive_notch_filter_impl::adaptive_notch_filter_impl(float sample_rate_hz,
                                                       float threshold_multiplier,
                                                       float notch_bw_hz,
                                                       int max_notches)
    : gr::sync_block("adaptive_notch_filter",
                     gr::io_signature::make(
                         1 /* min inputs */, 1 /* max inputs */, sizeof(input_type)),
                     gr::io_signature::make(
                         1 /* min outputs */, 1 /*max outputs */, sizeof(output_type)))
{
    _fs = sample_rate_hz;
    threshold_multiplier_ = threshold_multiplier;
    notch_bw_hz_ = notch_bw_hz;
    max_notches_ = max_notches;

    fft_len = static_cast<int>(_fs * detection_interval_s);
    fft_buffer.reserve(fft_len);

    fft = std::make_unique<gr::fft::fft_complex_fwd>(fft_len);

    update_r_from_bw();

    notch_state n1 = notch_state{};
    notch_state n2 = notch_state{};

    n1.omega = 2.0f * M_PI * (6000.0f) / _fs;
    n1.omega_target = n1.omega;

    n2.omega = 2.0f * M_PI * (8000.0f) / _fs;
    n2.omega_target = n2.omega;

    notches.push_back(n1);
    notches.push_back(n2);

    fprintf(stderr, "adaptive_notch_filter constructed\n");
    fflush(stderr);
}


/*
 * Our virtual destructor.
 */
adaptive_notch_filter_impl::~adaptive_notch_filter_impl() {}

int adaptive_notch_filter_impl::work(int noutput_items,
                                     gr_vector_const_void_star& input_items,
                                     gr_vector_void_star& output_items)
{
    auto in = static_cast<const gr_complex*>(input_items[0]);
    auto out = static_cast<gr_complex*>(output_items[0]);

    // Build FFT buffer and run the detection stage when a full window is built
    for (int i = 0; i < noutput_items; i++) {
        if (fft_buffer.size() >= static_cast<size_t>(fft_len)) {
            detect_peaks();
            fft_buffer.clear();
        }
        fft_buffer.push_back(in[i]);
    }

    // Apply adaption to all notches
    update_notches(noutput_items, in, out);
   
    // Tell runtime system how many output items we produced.
    return noutput_items;
}

void adaptive_notch_filter_impl::detect_peaks()
{
    // Take fft of fft_buffer
    std::memcpy(
        fft->get_inbuf(),
        fft_buffer.data(),
        fft_len * sizeof(gr_complex)
    );

    fft->execute();
    gr_complex* fft_out = fft->get_outbuf();

    std::vector<float> fft_bin_powers(fft_len);
    for (int i = 0; i < fft_len; i++) {
        fft_bin_powers[i] = std::norm(fft_out[i]);
    }

    // Set threshold based on median of bins and rel_peak_threshold
    std::vector<float> tmp = fft_bin_powers;
    std::nth_element(tmp.begin(), tmp.begin() + tmp.size() / 2, tmp.end());
    float noise_floor = tmp[tmp.size() / 2];
    float abs_peak_threshold = noise_floor * threshold_multiplier_;

    // Identify peaks
    std::vector<float> peak_freqs{};
    for (int i = 1; i < fft_len - 1; i++) {
        if (fft_bin_powers[i] >= abs_peak_threshold 
            && fft_bin_powers[i] > fft_bin_powers[i-1] 
            && fft_bin_powers[i] > fft_bin_powers[i+1]) {

            float bin_freq = (i <= fft_len/2)
                ? (float(i) * _fs / fft_len)
                : (float(i - fft_len) * _fs / fft_len);

            peak_freqs.push_back(bin_freq);
        }
    }

    // Add notches to unattenuated peaks
    for (const auto& freq : peak_freqs) {
        bool is_notched{};
        for (auto& notch : notches) {
            float notch_freq_hz = notch.omega * _fs / (2.0f * M_PI);
            // If a notch exists that is within 50Hz of the peak frequency, we do not place a notch
            if (std::abs(freq - notch_freq_hz) <= 50.f) {
                notch.miss_ctr = 0;
                is_notched = true;
                break;
            }
        }
        if (!is_notched && notches.size() != static_cast<size_t>(max_notches_)) {
            notch_state new_notch{};
            new_notch.omega = 2.0f * M_PI * freq / _fs;
            new_notch.omega_target = new_notch.omega;
            new_notch.miss_ctr = 0;
            notches.push_back(new_notch);
        }
    }

    // Prune notches that are not near a peak
    constexpr int max_misses = 3;
    for (auto it = notches.begin(); it != notches.end(); ) {
        bool found_peak = false;
        float notch_freq_hz = it->omega * _fs / (2.0f * M_PI);

        for (float pf : peak_freqs) {
            if (std::abs(pf - notch_freq_hz) <= 50.f) {
                found_peak = true;
                break;
            }
        }

        if (found_peak) {
            it->miss_ctr = 0;
            ++it;
        } else {
            it->miss_ctr++;
            if (it->miss_ctr > max_misses)
                it = notches.erase(it);
            else
                ++it;
        }
    }
}

void adaptive_notch_filter_impl::update_r_from_bw()
{
    if (_fs <= 0.0f) {
        r = 0.0f;
        return;
    }

    float bw = std::max(0.0f, notch_bw_hz_);
    r = std::exp(-static_cast<float>(M_PI) * bw / _fs);
    r = std::clamp(r, 0.0f, 0.999999f);
}

void adaptive_notch_filter_impl::update_notches(int noutput_items,
                                                const gr_complex* in,
                                                gr_complex* out)
{
    for (int i = 0; i < noutput_items; i++) {
        gr_complex sample = in[i]; // gets cascaded by loop
        for (int n = 0; n < static_cast<int>(notches.size()); n++) {
            auto& curr = notches[n];
            gr_complex a = std::polar(1.f, curr.omega);
            gr_complex x = sample; // Cascade inputs
            gr_complex y = x - (a * curr.x_prev) + (r * a * curr.y_prev);

            // Compute output derivative (gradient)
            gr_complex ja = gr_complex(0.f,1.f) * a;
            gr_complex g = -(ja * curr.x_prev) + (r * ja * curr.y_prev) + (r * a * curr.g_prev);

            // Update gradient and move notch
            if (++curr.update_ctr >= UPDATE_INCREMENT) {
                curr.update_ctr = 0;

                float gradient = 2.f * std::real(std::conj(y) * g);
                float norm = epsilon + std::norm(g);

                float delta_omega = step * gradient / norm;

                float max_delta_omega = 2.0f * M_PI * (MAX_DELTA_OMEGA_HZ / _fs);
                delta_omega = std::clamp(delta_omega, -max_delta_omega, max_delta_omega);

                float min_delta_omega = 2.0f * M_PI * (MIN_DELTA_OMEGA_HZ / _fs);
                if (std::abs(delta_omega) < min_delta_omega)
                    delta_omega = 0.0f;

                curr.omega_target -= delta_omega;

                if (curr.omega_target >  M_PI) curr.omega_target -= 2*M_PI;
                if (curr.omega_target < -M_PI) curr.omega_target += 2*M_PI;

                float err = curr.omega_target - curr.omega;
                if (err >  M_PI) err -= 2*M_PI;
                if (err < -M_PI) err += 2*M_PI;

                float max_step_rad = (2.0f * M_PI * max_slew_hz_per_s) / _fs;
                float step_rad = std::clamp(err, -max_step_rad, max_step_rad);

                curr.omega += step_rad;

                if (curr.omega >  M_PI) curr.omega -= 2*M_PI;
                if (curr.omega < -M_PI) curr.omega += 2*M_PI;
                if (curr.omega_target >  M_PI) curr.omega_target -= 2*M_PI;
                if (curr.omega_target < -M_PI) curr.omega_target += 2*M_PI;

                print_debug_log();
            }

            // Update state
            curr.x_prev = x;
            curr.y_prev = y;
            curr.g_prev = g;

            sample = y;
        }
        out[i] = sample;
    }
}

void adaptive_notch_filter_impl::print_debug_log()
{
    log_counter++;

    if ((log_counter % REPORT_INTERVAL) == 0) {
        fprintf(stderr, "[adaptive_notch] ");
        for (size_t k = 0; k < notches.size(); k++) {
            const auto& n = notches[k];
            float freq_hz = n.omega * _fs / (2.0f * M_PI);
            fprintf(stderr,
                    "n%zu: %.2f Hz  ",
                    k,
                    freq_hz);
        }
        fprintf(stderr, "\n");
        fflush(stderr);
    }
}

void adaptive_notch_filter_impl::set_sample_rate(float sample_rate_hz)
{
    _fs = sample_rate_hz;
    update_r_from_bw();
}

float adaptive_notch_filter_impl::sample_rate() const
{
    return _fs;
}

void adaptive_notch_filter_impl::set_threshold_multiplier(float m)
{
    threshold_multiplier_ = std::max(0.0f, m);
}

float adaptive_notch_filter_impl::threshold_multiplier() const
{
    return threshold_multiplier_;
}

void adaptive_notch_filter_impl::set_notch_bw_hz(float bw_hz)
{
    notch_bw_hz_ = std::max(0.0f, bw_hz);
    update_r_from_bw();
}

float adaptive_notch_filter_impl::notch_bw_hz() const
{
    return notch_bw_hz_;
}

void adaptive_notch_filter_impl::set_max_notches(int n)
{
    max_notches_ = std::max(0, n);
    if (notches.size() > static_cast<size_t>(max_notches_)) {
        notches.resize(static_cast<size_t>(max_notches_));
    }
}

int adaptive_notch_filter_impl::max_notches() const
{
    return max_notches_;
}

} /* namespace anis */
} /* namespace gr */
