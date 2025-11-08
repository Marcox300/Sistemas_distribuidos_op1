import os
import pandas as pd
import matplotlib.pyplot as plt


def compare_latency(mutex, sem, folder=".", title="mutex vs semáforo", num_threads=1):
    # Load data
    data_mutex = pd.read_csv(os.path.join(folder, mutex))
    data_sem = pd.read_csv(os.path.join(folder, sem))

    # Convert ns to us
    lat_mutex = data_mutex["LATENCIA"] / 1000.0
    lat_sem = data_sem["LATENCIA"] / 1000.0

    # mean and standard deviation
    mean_nort, std_mutex = lat_mutex.mean(), lat_mutex.std()
    mean_sem, std_sem = lat_sem.mean(), lat_sem.std()

    # Plot histograms
    bins = 200 * (num_threads)
    plt.figure(figsize=(8, 5))
    plt.hist(lat_mutex, bins=bins, alpha=0.6, label=f"mutex (mean={mean_nort:.2f}us, std={std_mutex:.2f})")
    plt.hist(lat_sem, bins=bins, alpha=0.6, label=f"semáforo (mean={mean_sem:.2f} us, std={std_sem:.2f})")

    plt.xlabel("Latency (us - microsecond)")
    plt.ylabel("Frequency")
    plt.title(title)
    plt.legend()
    plt.grid(True)
    plt.xlim(0, 4)
    plt.ylim(0, None)

    plt.show()


if __name__ == "__main__":
    pairs = [
        ("cyclictest_mutex_1.csv", "cyclictest_sem_1.csv"),
        ("cyclictest_mutex_10.csv", "cyclictest_sem_10.csv"),
        ("cyclictest_mutex_100.csv", "cyclictest_sem_100.csv"),
    ]
    sequence = [1, 10, 100]

    for i, (mutex, sem) in enumerate(pairs):
        print(f"Comparing: {mutex} vs {sem}")
        compare_latency(mutex, sem, title=f"{mutex} vs {sem}", num_threads=sequence[i])