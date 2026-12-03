#!/usr/bin/env bash
set -eo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
source hpc/load_env.sh
cmake -S . -B build-hpc -DCMAKE_BUILD_TYPE=Release -DENABLE_OPENMP=ON -DENABLE_MPI=ON -DENABLE_CUDA=ON -DCMAKE_CUDA_HOST_COMPILER="$(command -v g++)"
cmake --build build-hpc --parallel "${SLURM_CPUS_PER_TASK:-2}"
ctest --test-dir build-hpc --output-on-failure
