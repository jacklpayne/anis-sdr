#!/usr/bin/env python3

import numpy as np
import scipy.io

# input .mat file
mat_path = "BCICIV_eval_ds1a.mat"

# load data
mat = scipy.io.loadmat(mat_path)
cnt = mat["cnt"]  # shape: (samples, channels), int16

# generate files for channels 0–5
for ch in range(6):
    eeg = cnt[:, ch].astype(np.float32)
    eeg *= 0.1  # scale to microvolts
    eeg.tofile(f"eeg_ch{ch}.f32")
