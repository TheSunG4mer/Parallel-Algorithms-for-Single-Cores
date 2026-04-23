import json
import matplotlib.pyplot as plt


MINI = 10
MAXI = 28
REPS = 10
MULTI_CPU_STRING = "multi"

PS = [2,4,8]
SKIP = 5

HIGH_LATENCY = True



with open("data-pmsort.json", "r", encoding="utf-8") as f:
    loaded_data = json.load(f)


if HIGH_LATENCY:
    files = ["datadualM-hl", "datamultiM-hl", "datanorM-hl", "datapredM-hl"]
    output_name = "pmsort-hl"
else:
    files = ["datadualM", "datamultiM", "datanorM", "datapredM"]
    output_name = "pmsort"

attributes = [
            #   'task-clock', 
              'instructions', 
              'cycles', 
              #'branches', 
              'branch-misses', 
              #'L1-dcache-loads', 
              #'L1-dcache-load-misses', 
              #'LLC-loads', 
              'LLC-load-misses'
              ]

print(attributes)

fig, axes = plt.subplots(2, 2, figsize=(18, 12))
axes = axes.flatten()

for idx, attr in enumerate(attributes):
    str_attr = attr[0].upper() + attr[1:]
    ax = axes[idx]
    ax.set_xscale('log', base=2)
    ax.set_yscale('log', base=2)
    if idx == 0:
        ax.set_ylim(2**4, 2**6)
    for file in files:
        if MULTI_CPU_STRING in file:
            for i in PS:
                values = [entry[attr] / (2**(MINI+j+SKIP)*10)  
                          for j, entry in enumerate(loaded_data[file + "-" + str(i)][SKIP:])]
                ax.plot([2 ** val for val in range(MINI + SKIP, MAXI + 1)], 
                        values, label=file[4:] + "-" + str(i))
        else:
            values = [entry[attr] /(2**(MINI+j+SKIP)*REPS)  
                      for j, entry in enumerate(loaded_data[file][SKIP:])]
            ax.plot([2 ** val for val in range(MINI + SKIP, MAXI + 1)], 
                    values, label=file[4:])
    ax.set_title(str_attr, fontsize = 25)
    ax.set_xlabel("n", fontsize=18)
    ax.set_ylabel(f"{str_attr}/n", fontsize=18)
    ax.tick_params(axis='both', which='major', labelsize=15)



handles, labels = axes[0].get_legend_handles_labels()
fig.legend(handles, labels, loc='center left', ncol=1, fontsize=17, frameon=False,
           bbox_to_anchor=(0.86, 0.5), borderaxespad=0)
plt.tight_layout(rect=[0, 0, 0.86, 1])
plt.savefig(f"{output_name}-i5-1345-160GHZ.png", dpi=150, bbox_inches='tight')
plt.show()