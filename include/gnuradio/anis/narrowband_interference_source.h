/* -*- c++ -*- */
/*
 * Copyright 2025 Jack Payne.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_H
#define INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_H

#include <gnuradio/anis/api.h>
#include <gnuradio/sync_block.h>

namespace gr {
namespace anis {

/*!
 * \brief <+description of block+>
 * \ingroup anis
 *
 */
class ANIS_API narrowband_interference_source : virtual public gr::sync_block
{
public:
    typedef std::shared_ptr<narrowband_interference_source> sptr;

    /*!
     * \brief Return a shared_ptr to a new instance of
     * anis::narrowband_interference_source.
     *
     * To avoid accidental use of raw pointers, anis::narrowband_interference_source's
     * constructor is in a private implementation
     * class. anis::narrowband_interference_source::make is the public interface for
     * creating new instances.
     */
    static sptr make(float frequency, float amplitude, float bandwidth, int sample_rate);
};

} // namespace anis
} // namespace gr

#endif /* INCLUDED_ANIS_NARROWBAND_INTERFERENCE_SOURCE_H */
