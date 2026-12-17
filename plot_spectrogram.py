import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

BIN_START = 1
BIN_END = 15

FREQ_MAX = 1000
DYNAMIC_RANGE = 60

data = {}
global_max = 0

# Doc toan bo ket qua STFT
for r in range(BIN_START, BIN_END + 1):

    df = pd.read_csv(f"stft_bin_{r:02d}.csv")

    matrix = df.pivot(
        index="frequency",
        columns="time",
        values="magnitude"
    )

    freq = matrix.index.to_numpy()
    time = matrix.columns.to_numpy()
    S = matrix.to_numpy()

    data[r] = (time, freq, S)

    # Tim cuc dai chung trong dai 0-1000 Hz
    visible = S[freq <= FREQ_MAX, :]
    finite = visible[np.isfinite(visible)]

    if finite.size > 0:
        global_max = max(global_max, finite.max())

if global_max <= 0:
    raise ValueError("Khong co du lieu pho hop le")

# Tao 15 bieu do
fig, axes = plt.subplots(
    5, 3,
    figsize=(16, 13),
    sharex=True,
    sharey=True,
    constrained_layout=True
)

# Ve spectrogram tung range bin
for i, r in enumerate(range(BIN_START, BIN_END + 1)):

    time, freq, S = data[r]

    # Chuyen sang dB voi cung muc tham chieu
    S_db = 20 * np.log10(
        np.maximum(S / global_max, 1e-12)
    )

    ax = axes.flat[i]

    im = ax.pcolormesh(
        time,
        freq,
        S_db,
        shading="auto",
        cmap="jet",
        vmin=-DYNAMIC_RANGE,
        vmax=0
    )

    ax.set_title(f"Range Bin {r}")
    ax.set_ylim(0, FREQ_MAX)
    ax.set_yticks([0, 250, 500, 750, 1000])

    if i % 3 == 0:
        ax.set_ylabel("Frequency (Hz)")

    if i >= 12:
        ax.set_xlabel("Time (s)")

fig.colorbar(
    im,
    ax=axes.ravel().tolist(),
    label="Relative STFT Magnitude (dB)"
)

fig.suptitle(
    "Phase Difference Spectrograms - Range Bins 1-15",
    fontsize=16
)

plt.savefig(
    "spectrogram_all_bins.png",
    dpi=300
)

plt.show()