import numpy as np
import pandas as pd
import matplotlib.pyplot as plt

FREQ_LIMIT = 40
DYNAMIC_RANGE = 70

def read_stft(filename):
    df = pd.read_csv(filename)

    matrix = df.pivot(
        index="frequency",
        columns="time",
        values="magnitude"
    )

    return (
        matrix.columns.to_numpy(),
        matrix.index.to_numpy(),
        matrix.to_numpy()
    )

# Doc pho truoc va sau loc
t1, f1, S1 = read_stft("motion_stft.csv")
t2, f2, S2 = read_stft("motion_filtered.csv")

peak = pd.read_csv("motion_peak.csv")

# Su dung cung muc tham chieu
reference = np.max(S1)

S1_db = 20 * np.log10(
    np.maximum(S1 / reference, 1e-12)
)

S2_db = 20 * np.log10(
    np.maximum(S2 / reference, 1e-12)
)

fig, ax = plt.subplots(
    3, 1,
    figsize=(14, 10),
    sharex=True,
    constrained_layout=True
)

# Pho truoc loc
im = ax[0].pcolormesh(
    t1, f1, S1_db,
    shading="auto",
    cmap="jet",
    vmin=-DYNAMIC_RANGE,
    vmax=0
)

ax[0].set_title("(a) Before Motion Demodulation")

# Pho sau loc
ax[1].pcolormesh(
    t2, f2, S2_db,
    shading="auto",
    cmap="jet",
    vmin=-DYNAMIC_RANGE,
    vmax=0
)

ax[1].set_title("(b) After Conditional DC Removal")

for a in ax[:2]:
    a.set_ylim(-FREQ_LIMIT, FREQ_LIMIT)
    a.set_ylabel("Frequency (Hz)")

fig.colorbar(
    im,
    ax=ax[:2],
    label="Relative Magnitude (dB)"
)

# Trang thai kich hoat bo loc
ax[2].step(
    peak["time"],
    peak["activated"],
    where="mid"
)

ax[2].set_yticks([0, 1])
ax[2].set_yticklabels(["OFF", "ON"])
ax[2].set_ylim(-0.2, 1.2)

ax[2].set_title("(c) Filter Activation")
ax[2].set_xlabel("Time (s)")
ax[2].grid(alpha=0.3)

print("Activated segments:",
      peak["activated"].sum())

plt.savefig("motion_comparison.png", dpi=300)
plt.show()