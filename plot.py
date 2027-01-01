import re
import matplotlib.pyplot as plt

results, memory = {}, {}
n = None
for line in open("result.txt", encoding="utf-8"):
    if m := re.match(r"N=(\d+)", line):
        n = int(m[1])
        results[n] = []
    elif m := re.search(r"vectors ([\d.]+) MB, copy ([\d.]+) MB, index ([\d.]+) MB", line):
        memory[n] = [float(x) for x in m.groups()]
    elif m := re.match(r"nprobe (\d+) recall ([\d.]+) time ([\d.]+) ms", line):
        results[n].append((int(m[1]), float(m[2]), float(m[3])))

# Graph 1: accuracy vs speed
fig, axes = plt.subplots(1, 3, figsize=(13, 4))
for ax, (n, rows) in zip(axes, results.items()):
    times = [t for _, _, t in rows]
    recalls = [r for _, r, _ in rows]
    ax.plot(times, recalls, marker="o")
    for p, r, t in rows:
        ax.annotate(f"nprobe={p}", (t, r), fontsize=8,
                    xytext=(4, -12), textcoords="offset points")
    ax.set_title(f"N={n}")
    ax.set_xlabel("Query time (ms)")
    ax.margins(0.2)
axes[0].set_ylabel("Recall@10")
fig.suptitle("IVF: recall vs query time")
fig.savefig("recall_vs_time.png", dpi=150, bbox_inches="tight")
# Graph 2: memory
plt.figure()
sizes = list(memory)
plt.plot(sizes, [memory[s][0] for s in sizes], marker="o", label="vectors")
plt.plot(sizes, [memory[s][2] for s in sizes], marker="o", label="IVF index")
plt.xscale("log")
plt.yscale("log")
plt.xlabel("Number of vectors")
plt.ylabel("Memory (MB)")
plt.title("Estimated memory usage")
plt.legend()
plt.savefig("memory.png", dpi=150, bbox_inches="tight")
print("saved recall_vs_time.png and memory.png")