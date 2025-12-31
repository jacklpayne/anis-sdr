# -*- coding: utf-8 -*-
#
# SPDX-License-Identifier: GPL-3.0
#

import math
from gnuradio import analog
from gnuradio import blocks
from gnuradio import gr


class interference_source(gr.hier_block2):
    def __init__(self, amp=1.0, center_freq=0.0, drift_range=50.0,
                 drift_vel=0.0, samp_rate=32000):
        gr.hier_block2.__init__(
            self,
            "Interference Source",
            gr.io_signature(0, 0, 0),
            gr.io_signature(1, 1, gr.sizeof_gr_complex),
        )

        # parameters
        self.amp = amp
        self.center_freq = center_freq
        self.drift_range = drift_range
        self.drift_vel = drift_vel      # interpreted as Hz/s
        self.samp_rate = samp_rate

        # blocks
        self.blocks_vco_c_0 = blocks.vco_c(self.samp_rate, 2 * math.pi, 1.0)
        self.blocks_multiply_const_vxx_1 = blocks.multiply_const_cc(
            pow(10.0, self.amp / 20.0)
        )
        self.blocks_multiply_const_vxx_0 = blocks.multiply_const_ff(self.drift_range)
        self.blocks_add_const_vxx_0 = blocks.add_const_ff(self.center_freq)
        self.analog_sig_source_x_1 = analog.sig_source_f(
            self.samp_rate, analog.GR_COS_WAVE, 0.0, 1.0, 0.0, 0
        )

        # connections
        self.connect(self.analog_sig_source_x_1, self.blocks_multiply_const_vxx_0)
        self.connect(self.blocks_multiply_const_vxx_0, self.blocks_add_const_vxx_0)
        self.connect(self.blocks_add_const_vxx_0, self.blocks_vco_c_0)
        self.connect(self.blocks_vco_c_0, self.blocks_multiply_const_vxx_1)
        self.connect(self.blocks_multiply_const_vxx_1, self)

        # initialize LFO frequency from parameters
        self._update_lfo_freq()

    # internal helper
    def _update_lfo_freq(self):
        if self.drift_range > 0.0:
            f_lfo = self.drift_vel / (2.0 * math.pi * self.drift_range)
        else:
            f_lfo = 0.0
        self.analog_sig_source_x_1.set_frequency(f_lfo)

    # getters / setters
    def get_amp(self):
        return self.amp

    def set_amp(self, amp):
        self.amp = amp
        self.blocks_multiply_const_vxx_1.set_k(pow(10.0, self.amp / 20.0))

    def get_center_freq(self):
        return self.center_freq

    def set_center_freq(self, center_freq):
        self.center_freq = center_freq
        self.blocks_add_const_vxx_0.set_k(self.center_freq)

    def get_drift_range(self):
        return self.drift_range

    def set_drift_range(self, drift_range):
        self.drift_range = drift_range
        self.blocks_multiply_const_vxx_0.set_k(self.drift_range)
        self._update_lfo_freq()

    def get_drift_vel(self):
        return self.drift_vel

    def set_drift_vel(self, drift_vel):
        self.drift_vel = drift_vel
        self._update_lfo_freq()

    def get_samp_rate(self):
        return self.samp_rate

    def set_samp_rate(self, samp_rate):
        self.samp_rate = samp_rate
        self.analog_sig_source_x_1.set_sampling_freq(self.samp_rate)
        self._update_lfo_freq()
