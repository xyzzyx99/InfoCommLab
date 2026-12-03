#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
source hpc/load_env.sh
mode=${1:-cpu}; port=${2:-8080}; ranks=${3:-2}
export OMP_THREAD_LIMIT="${SLURM_CPUS_PER_TASK:-2}"
export OMP_NUM_THREADS="$OMP_THREAD_LIMIT"
export OMP_DYNAMIC=FALSE
case "$mode" in
  cpu) exec ./build-hpc/infocomm --serve "$port" web ;;
  cuda) exec ./build-hpc/infocomm_cuda --serve "$port" web ;;
  mpi) if [[ -n ${SLURM_JOB_ID:-} ]]; then
      # Open MPI uses the Slurm allocation. Check cluster's MPI launch guidance.
      exec mpirun -np "$ranks" --map-by "slot:PE=$OMP_THREAD_LIMIT" --bind-to core ./build-hpc/infocomm_mpi --serve "$port" web
    else
      # Direct node only, if permitted. Two local ranks by default.
      [[ $ranks =~ ^[1-9][0-9]*$ ]] || exit 2
      exec mpirun -np "$ranks" --host "localhost:$ranks" --bind-to none --mca pml ob1 --mca btl self,vader ./build-hpc/infocomm_mpi --serve "$port" web
    fi ;;
  *) echo 'Usage: hpc/start.sh cpu|cuda|mpi [port] [ranks]' >&2; exit 2 ;;
esac
