## Group A

| metric | q1 | w1 | w4 | w8 |
|---|---|---|---|---|
| completed | 200 | 80 | 80 | 80 |
| elapsed_ms | 194.352 | 1622.554 | 546.485 | 547.888 |
| throughput | 1029.061 | 49.305 | 146.39 | 146.015 |
| mean_resource_ms | 0.246 | 0.002 | 6.558 | 32.089 |
| max_queue | 1 | 4 | 4 | 4 |
| max_active | 3 | 1 | 3 | 3 |

## Group B

| metric | gpu1 | gpu2 | cpu16 | mixed |
|---|---|---|---|---|
| completed | 36 | 36 | 36 | 60 |
| elapsed_ms | 1276.467 | 640.075 | 1274.757 | 870.05 |
| throughput | 28.203 | 56.243 | 28.241 | 68.962 |
| mean_resource_ms | 214.51 | 89.404 | 214.705 | 60.797 |

### mixed: resource wait by job type

| metric | mixed |
|---|---|
| light_resource_ms | 39.149 |
| heavy_resource_ms | 77.694 |

## Group C

| metric | global15 | rw15 | global0 | rw0 |
|---|---|---|---|---|
| completed | 60 | 60 | 60 | 60 |
| elapsed_ms | 1073.825 | 881.909 | 890.984 | 875.73 |
| throughput | 55.875 | 68.034 | 67.341 | 68.514 |
| max_readers | 1 | 6 | 1 | 5 |
| bad_reads | 0 | 0 | 0 | 0 |
| mean_commit_wait_ms | 82.382 | 7.692 | 0.004 | 0.004 |

## Commands

- `q1`: `./minijudge --input workloads/burst.csv --queue 1 --workers 8 --mode slots --board global --out runs/experiments/q1/runN`
- `w1`: `./minijudge --input workloads/light.csv --mode slots --board global --readers 0 --queue 4 --slots 3 --workers 1 --out runs/experiments/w1/runN`
- `w4`: `./minijudge --input workloads/light.csv --mode slots --board global --readers 0 --queue 4 --slots 3 --workers 4 --out runs/experiments/w4/runN`
- `w8`: `./minijudge --input workloads/light.csv --mode slots --board global --readers 0 --queue 4 --slots 3 --workers 8 --out runs/experiments/w8/runN`
- `gpu1`: `./minijudge --input workloads/gpu_busy.csv --mode multi --board global --gpu 1 --out runs/experiments/gpu1/runN`
- `gpu2`: `./minijudge --input workloads/gpu_busy.csv --mode multi --board global --gpu 2 --out runs/experiments/gpu2/runN`
- `cpu16`: `./minijudge --input workloads/gpu_busy.csv --mode multi --board global --gpu 1 --cpu 16 --out runs/experiments/cpu16/runN`
- `mixed`: `./minijudge --input workloads/mixed.csv --mode multi --board rw --out runs/experiments/mixed/runN`
- `global15`: `./minijudge --mode multi --readers 6 --board global --read-ms 15 --out runs/experiments/global15/runN`
- `rw15`: `./minijudge --mode multi --readers 6 --board rw --read-ms 15 --out runs/experiments/rw15/runN`
- `global0`: `./minijudge --mode multi --readers 6 --board global --read-ms 0 --out runs/experiments/global0/runN`
- `rw0`: `./minijudge --mode multi --readers 6 --board rw --read-ms 0 --out runs/experiments/rw0/runN`
