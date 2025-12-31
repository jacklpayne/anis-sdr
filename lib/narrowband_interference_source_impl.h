/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_IMPL_H
#define INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_IMPL_H

#include <gnuradio/anis/narrowband_interference_source.h>
#include <gnuradio/filter/fir_filter.h>
#include <gnuradio/filter/firdes.h>
#include <gnuradio/fft/window.h>
#include <random>
#include <memory>

namespace gr {
namespace anis {

class narrowband_interference_source_impl : public narrowband_interference_source
{
private:
    float _center_frequency;
    float _phase{0.f};
    float _drift_vel{200.f}; // Hz/s
    float _amplitude;
    float _bandwidth;
    int _fs{32000};

    // Noise filter
    std::unique_ptr<gr::filter::kernel::fir_filter_ccf> _lp_filter;
    std::mt19937 _rng;
    std::normal_distribution<float> _dist;


public:
    narrowband_interference_source_impl(float frequency, float amplitude, 
        float bandwidth, int sample_rate);
    ~narrowband_interference_source_impl();

    // Where all the action really happens
    int work(int noutput_items,
             gr_vector_const_void_star& input_items,
             gr_vector_void_star& output_items);
};

} // namespace anis
} // namespace gr

#endif /* INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_IMPL_H */
