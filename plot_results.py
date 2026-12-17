import numpy as np
import matplotlib.pyplot as plt

NUM_BINS = 93
NUM_CHIRPS = 32240
FS_SLOW = 10000

M = np.fromfile(
    "range_magnitude.bin",
    dtype="<f8"
)

M = M.reshape(NUM_CHIRPS, NUM_BINS).T
M_db = 20 * np.log10(
    np.maximum(M / np.max(M), 1e-12)
)

plt.figure(figsize=(12, 5))

plt.imshow(
    M_db,
    origin="lower",
    aspect="auto",
    extent=[0, NUM_CHIRPS / FS_SLOW,
            -0.5, NUM_BINS - 0.5],
    cmap="viridis",
    vmin=-60,
    vmax=0
)
plt.savefig("range_time_windows.png", dpi=300)

plt.xlabel("Time (s)")
plt.ylabel("Range bin")
plt.title("Range-Time Heatmap")
plt.colorbar(label="Relative Magnitude (dB)")
plt.tight_layout()
plt.show()