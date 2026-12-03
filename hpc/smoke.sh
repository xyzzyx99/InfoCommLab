#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
source hpc/load_env.sh
export OMP_THREAD_LIMIT=2
base='op=simulate&code=hamming&noise=0,0.1,0.5,0.9,1&trials=100000&seed=42&threads=2'
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
for mode in 'channel=bsc&decoder=standard' 'channel=bsc&decoder=aware' 'channel=bec&decoder=standard'; do
q="$base&$mode"
echo "Checking $mode"
./build-hpc/infocomm --query "$q&backend=cpu" > "$work/cpu.json"
./build-hpc/infocomm --query "$q&backend=omp" > "$work/omp.json"
if [[ -n ${SLURM_JOB_ID:-} ]]; then
  mpirun -np 2 ./build-hpc/infocomm_mpi --query "$q&backend=mpi" > "$work/mpi.json"
else
  mpirun -np 2 --host localhost:2 --bind-to none --mca pml ob1 --mca btl self,vader ./build-hpc/infocomm_mpi --query "$q&backend=mpi" > "$work/mpi.json"
fi
./build-hpc/infocomm_cuda --query "$q&backend=cuda" > "$work/cuda.json"
# Each backend returns the same row values, differing only in the backend field.
for backend in omp mpi cuda; do
  diff -u <(sed 's/"backend":"cpu"/"backend":"ENGINE"/' "$work/cpu.json") <(sed "s/\"backend\":\"$backend\"/\"backend\":\"ENGINE\"/" "$work/$backend.json")
  echo "[PASS] $backend matches CPU"
done
done
