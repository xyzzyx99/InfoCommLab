# Verification status — v0.2

Executed for this release in the Linux development environment:

- Native C++ Release build with OpenMP and CTest: passed.
- Native C++ Release build with OpenMP disabled and CTest: passed.
- New core checks: all three channel codes and all 16 possible four-bit input words under complete BSC inversion; no inversion for BEC or p=0.5; zero aware-BSC failures at p=1; all BEC blocks unresolved at p=1; exact endpoint theory; raw versus inverted stream; invalid probability rejection; reproducibility of aware simulation across thread counts. Existing source/coding/capacity tests also passed.
- Actual Chromium UI with frontend assets and a local test bridge to the native HTTP API: passed BSC/BEC switching, raw received bit highlighting, slider/number/presets, automatic refresh, decoder selection, stale experiment state, CPU/OpenMP benchmark comparison, all five pages and ABAC trial preset. Direct navigation is not a tested deployment path in this environment.
- JavaScript and HPC smoke-script syntax checks: passed.
- Updated WASM and HPC smoke tests are included but were not run in this environment. MPI/CUDA/WASM toolchains, Windows/MSVC, GitHub deployment, multi-node communication, Slurm and SSH connectivity remain unverified for v0.2.

The existing saved example is from v0.1 with the standard decoder. The two screenshots provided separately are actual v0.2 UI runs with the native CPU engine, not mockups or HPC performance measurements.
