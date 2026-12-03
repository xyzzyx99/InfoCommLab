#!/usr/bin/env bash
# Source this file, or run build.sh / start.sh which source it automatically.
# Baseline verified by the user's node700 probes.
if ! type module >/dev/null 2>&1; then
  for init in /etc/profile.d/lmod.sh /etc/profile.d/modules.sh /usr/share/lmod/lmod/init/bash; do
    if [[ -r $init ]]; then source "$init"; break; fi
  done
fi
if ! type module >/dev/null 2>&1; then echo 'Environment module command not available' >&2; return 1; fi
module load gcc/9.3.0 || return 1
module load cmake/3.31.4 || return 1
module load openmpi/4.1.6 || return 1
module load cuda/12.2 || return 1
hash -r
