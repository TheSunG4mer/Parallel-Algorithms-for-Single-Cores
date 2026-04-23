
import json

MINI = 10
MAXI = 28
MAXP = 8

MULTI_CPU_STRING = "multi"

files = ["datadualM-hl", "datadualM", "datamultiM-hl", "datamultiM", "datanorM-hl", "datanorM", "datapredM-hl", "datapredM"]
current_size = 10
current_cpu_count = 1

def file_name(file, cpu_count):
    if MULTI_CPU_STRING in file:
        return file + "-" + str(cpu_count)
    else:
        return file

data = {}
for file in files:
    if MULTI_CPU_STRING in file:
        for i in range(1,MAXP+1):
            data[file + "-" + str(i)] = [{} for _ in range(MINI, MAXI + 1)] 
    else:
        data[file] = [{} for _ in range(MINI, MAXI + 1)]

for file in files:
    with open(file + ".txt") as f:
        for line in f:
            L = line.split()
            if len(L) == 0:
                continue
            if L[0] == "Test":
                current_size = int(L[2])
                current_cpu_count = int(L[3])
                continue
            if L[0] in ["<not", "#", "Some", "echo", "perf", "echo"]:
                continue
            if L[1] in ["context-switches", "cpu-migrations", "page-faults", "counter", "seconds", "second"]:
                continue
            if L[1] == "task-clock" or L[2] == "task-clock":
                continue
                print(L)
                curr_dict = data[file_name(file, current_cpu_count)][current_size - MINI]
                curr_dict["task-clock"] = curr_dict.get("task-clock", 0) + int(L[0].replace(",", ""))
                continue
            
            #print(L)
            #print(L[1].split("/"))
            cat = L[1]#.split("/")[1]
            curr_dict = data[file_name(file, current_cpu_count)][current_size - MINI]
            curr_dict[cat] = curr_dict.get(cat, 0) + int(L[0].replace(",", ""))


with open("data-pmsort.json", "w", encoding="utf-8") as f:
    json.dump(data, f, indent=2)