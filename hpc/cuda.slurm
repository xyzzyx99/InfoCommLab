#!/usr/bin/env bash
#SBATCH --job-name=infocomm-cuda
#SBATCH --partition=gpu4
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=2
#SBATCH --gres=gpu:tesla:1
#SBATCH --mem=2G
#SBATCH --time=00:30:00
#SBATCH --output=infocomm-cuda-%j.log
set -eo pipefail
cd "$SLURM_SUBMIT_DIR"
echo "Allocated node: $(hostname); port: 8080"
exec bash hpc/start.sh cuda 8080
