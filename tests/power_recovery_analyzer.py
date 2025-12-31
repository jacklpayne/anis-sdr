import numpy as np
from gnuradio import gr

class blk(gr.basic_block):
    def __init__(self, window_len=4096):
        gr.basic_block.__init__(
            self,
            name="Power Recovery Analyzer",
            in_sig=[np.complex64, np.complex64, np.complex64],  # clean, polluted, filtered
            out_sig=[np.float32],
        )

        self.window_len = int(window_len)

        self._buf_clean = np.zeros(self.window_len, dtype=np.complex64)
        self._buf_poll  = np.zeros(self.window_len, dtype=np.complex64)
        self._buf_filt  = np.zeros(self.window_len, dtype=np.complex64)

        self._fill = 0
        self.eps = 1e-20

    def general_work(self, input_items, output_items):
        x = input_items[0]
        p = input_items[1]
        y = input_items[2]
        z = output_items[0]

        n = min(len(x), len(p), len(y))
        produced = 0
        i = 0

        while i < n and produced < len(z):
            take = min(self.window_len - self._fill, n - i)

            self._buf_clean[self._fill:self._fill + take] = x[i:i + take]
            self._buf_poll[self._fill:self._fill + take]  = p[i:i + take]
            self._buf_filt[self._fill:self._fill + take]  = y[i:i + take]

            self._fill += take
            i += take

            if self._fill == self.window_len:
                e_int = self._buf_poll - self._buf_clean
                e_res = self._buf_filt - self._buf_clean

                p_int = np.mean(np.abs(e_int) ** 2)
                p_res = np.mean(np.abs(e_res) ** 2)

                recovery = 1.0 - (p_res / (p_int + self.eps))
                z[produced] = np.float32(recovery)

                produced += 1
                self._fill = 0

        # Tell scheduler exactly how many samples were consumed
        self.consume_each(i)

        # Tell scheduler how many outputs were produced
        return produced
