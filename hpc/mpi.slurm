#!/usr/bin/env bash
#SBATCH --job-name=infocomm-mpi
#SBATCH --partition=general
#SBATCH --nodes=2
#SBATCH --ntasks-per-node=2
#SBATCH --cpus-per-task=2
#SBATCH --mem=2G
#SBATCH --time=00:30:00
#SBATCH --output=infocomm-mpi-%j.log
set -eo pipefail
cd "$SLURM_SUBMIT_DIR"
echo "Allocated nodes: $SLURM_JOB_NODELIST; port: 8080"
exec bash hpc/start.sh mpi 8080 "$SLURM_NTASKS"
