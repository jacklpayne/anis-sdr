/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_H
#define INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_H

#include <gnuradio/anis/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace anis {

class ANIS_API adaptive_notch_filter : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<adaptive_notch_filter> sptr;

    static sptr make(float sample_rate_hz,
                     float threshold_multiplier,
                     float notch_bw_hz,
                     int max_notches);

    virtual void set_sample_rate(float fs) = 0;
    virtual float sample_rate() const = 0;

    virtual void set_threshold_multiplier(float m) = 0;
    virtual float threshold_multiplier() const = 0;

    virtual void set_notch_bw_hz(float bw_hz) = 0;
    virtual float notch_bw_hz() const = 0;

    virtual void set_max_notches(int n) = 0;
    virtual int max_notches() const = 0;
};

} // namespace anis
} // namespace gr

#endif /* INCLUDED_ANIS_ADAPTIVE_NOTCH_FILTER_H */
