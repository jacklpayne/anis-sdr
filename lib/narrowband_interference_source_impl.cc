/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "narrowband_interference_source_impl.h"
#include <gnuradio/io_signature.h>
#include <gnuradio/math.h>

namespace gr {
namespace anis {

using output_type = gr_complex;

narrowband_interference_source::sptr
narrowband_interference_source::make(float frequency,
                                     float amplitude,
                                     float bandwidth,
                                     int sample_rate)
{
    return gnuradio::make_block_sptr<narrowband_interference_source_impl>(
        frequency, amplitude, bandwidth, sample_rate);
}

/*
 * The private constructor
 */
narrowband_interference_source_impl::narrowband_interference_source_impl(
    float frequency,
    float amplitude,
    float bandwidth,
    int sample_rate)
    : gr::sync_block("narrowband_interference_source",
                     gr::io_signature::make(0, 0, 0),
                     gr::io_signature::make(1, 1, sizeof(output_type))),
      _center_frequency(frequency),
      _amplitude(amplitude),
      _bandwidth(bandwidth),
      _fs(sample_rate),
      _rng(std::random_device{}()),
      _dist(0.0f, 1.0f)
{
    auto taps = gr::filter::firdes::low_pass(
        1.0f,
        _fs,
        0.5f * _bandwidth,   // cutoff
        35.0f,               // fixed transition
        fft::window::WIN_BLACKMAN_HARRIS   // stronger sidelobe suppression
    );

    _lp_filter = std::make_unique<gr::filter::kernel::fir_filter_ccf>(taps);
}

/*
 * Our virtual destructor.
 */
narrowband_interference_source_impl::~narrowband_interference_source_impl() {}

int narrowband_interference_source_impl::work(int noutput_items,
                                              gr_vector_const_void_star&,
                                              gr_vector_void_star& output_items)
{
    auto out = static_cast<output_type*>(output_items[0]);

    std::vector<gr_complex> noise(noutput_items);
    for (int i = 0; i < noutput_items; ++i) {
        noise[i] = {_dist(_rng), _dist(_rng)};
    }

    // Narrowband noise at DC
    _lp_filter->filterN(out, noise.data(), noutput_items);

    float freq = _center_frequency;
    const float df_per_sample = _drift_vel / static_cast<float>(_fs);

    for (int i = 0; i < noutput_items; ++i) {
        const float phase_inc = 2.0f * M_PI * freq / static_cast<float>(_fs);
        const gr_complex phasor(std::cos(_phase), std::sin(_phase));

        out[i] *= phasor * _amplitude;

        _phase += phase_inc;
        if (_phase > 2.0f * M_PI)
            _phase -= 2.0f * M_PI;

        freq += df_per_sample;
    }

    _center_frequency = freq;

    return noutput_items;
}

} // namespace anis
} // namespace gr
