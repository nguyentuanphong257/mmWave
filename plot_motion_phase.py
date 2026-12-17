import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

FREQ_LIMIT = 1000
DYNAMIC_RANGE = 60

def read_stft(filename):

    df = pd.read_csv(filename)

    matrix = df.pivot(
        index="frequency",
        columns="time",
        values="magnitude"
    )

    freq = matrix.index.to_numpy()
    time = matrix.columns.to_numpy()
    S = matrix.to_numpy()

    mask = freq <= FREQ_LIMIT

    return time, freq[mask], S[mask, :]


# Doc STFT truoc va sau xu ly
t1, f1, S1 = read_stft(
    "motion_phase_stft_before.csv"
)

t2, f2, S2 = read_stft(
    "motion_phase_stft_after.csv"
)

# Kiem tra truc thoi gian va tan so
if not np.array_equal(t1, t2):
    raise ValueError("Time axes do not match")

if not np.array_equal(f1, f2):
    raise ValueError("Frequency axes do not match")

# Cung muc tham chieu cho hai bieu do
valid = np.concatenate([
    S1[np.isfinite(S1)],
    S2[np.isfinite(S2)]
])

if valid.size == 0 or valid.max() <= 0:
    raise ValueError("Invalid STFT data")

reference = valid.max()

# Chuyen sang dB
S1_db = 20 * np.log10(
    np.maximum(S1 / reference, 1e-12)
)

S2_db = 20 * np.log10(
    np.maximum(S2 / reference, 1e-12)
)

fig, ax = plt.subplots(
    2, 1,
    figsize=(14, 8),
    sharex=True,
    sharey=True,
    constrained_layout=True
)

# Pho truoc Motion Demodulation
im = ax[0].pcolormesh(
    t1, f1, S1_db,
    shading="auto",
    cmap="jet",
    vmin=-DYNAMIC_RANGE,
    vmax=0
)

ax[0].set_title(
    "(a) Before Body Motion Demodulation"
)

# Pho sau Motion Demodulation
ax[1].pcolormesh(
    t2, f2, S2_db,
    shading="auto",
    cmap="jet",
    vmin=-DYNAMIC_RANGE,
    vmax=0
)

ax[1].set_title(
    "(b) After Body Motion Demodulation"
)

for a in ax:

    a.set_ylim(0, FREQ_LIMIT)

    a.set_ylabel("Frequency (Hz)")

    a.set_yticks([0, 250, 500, 750, 1000])

ax[1].set_xlabel("Time (s)")

fig.colorbar(
    im,
    ax=ax,
    label="Relative STFT Magnitude (dB)"
)

fig.suptitle(
    "Phase Difference Spectrograms - Range Bin 2"
)

plt.savefig(
    "motion_phase_comparison.png",
    dpi=300
)

plt.show()