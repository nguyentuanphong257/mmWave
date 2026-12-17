import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

FREQ_LIMIT = 1000
DYNAMIC_RANGE = 60
FC = 80

files = [
    "motion_phase_stft_before.csv",
    "motion_phase_stft_after.csv",
    "highpass_stft_C.csv",
    "highpass_stft_D.csv"
]

titles = [
    "(A) Original Phase Difference",
    "(B) Body Motion Demodulation",
    "(C) High-pass Filtering Only",
    "(D) Motion Demodulation + High-pass"
]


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


# Doc du lieu cua 4 truong hop
data = [read_stft(f) for f in files]

# Kiem tra truc thoi gian va tan so
for time, freq, S in data:

    if not np.array_equal(time, data[0][0]):
        raise ValueError("Time axes do not match")

    if not np.array_equal(freq, data[0][1]):
        raise ValueError("Frequency axes do not match")


# Tim muc tham chieu chung
valid = np.concatenate([
    S[np.isfinite(S)]
    for _, _, S in data
])

if valid.size == 0 or valid.max() <= 0:
    raise ValueError("Invalid STFT data")

reference = valid.max()


# Tao 4 spectrogram
fig, axes = plt.subplots(
    2, 2,
    figsize=(15, 9),
    sharex=True,
    sharey=True,
    constrained_layout=True
)

for i, ax in enumerate(axes.flat):

    time, freq, S = data[i]

    S_db = 20 * np.log10(
        np.maximum(S / reference, 1e-12)
    )

    im = ax.pcolormesh(
        time,
        freq,
        S_db,
        shading="auto",
        cmap="jet",
        vmin=-DYNAMIC_RANGE,
        vmax=0
    )

    ax.set_title(titles[i])

    ax.set_ylim(0, FREQ_LIMIT)

    ax.set_yticks([0, 250, 500, 750, 1000])

    # Danh dau tan so cat cua bo loc
    ax.axhline(
        FC,
        color="white",
        linestyle="--",
        linewidth=0.8,
        alpha=0.8
    )

    if i % 2 == 0:
        ax.set_ylabel("Frequency (Hz)")

    if i >= 2:
        ax.set_xlabel("Time (s)")


fig.colorbar(
    im,
    ax=axes.ravel().tolist(),
    label="Relative STFT Magnitude (dB)"
)

fig.suptitle(
    "Vocal Signal Extraction - Ablation Study",
    fontsize=16
)

plt.savefig(
    "highpass_comparison.png",
    dpi=300
)

plt.show()