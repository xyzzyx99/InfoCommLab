#!/usr/bin/env bash
#SBATCH --job-name=infocomm
#SBATCH --partition=general
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=4
#SBATCH --mem=2G
#SBATCH --time=00:30:00
#SBATCH --output=infocomm-%j.log
set -eo pipefail
cd "$SLURM_SUBMIT_DIR"
echo "Allocated node: $(hostname); port: 8080"
exec bash hpc/start.sh cpu 8080
