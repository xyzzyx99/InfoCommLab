# InfoComm Lab — v0.2

An interactive information theory and communication-system laboratory with a common C++17 computational core. The public WebAssembly frontend runs without a backend; native CPU, OpenMP, MPI and CUDA are optional acceleration engines. This is a first implementation, not a completed course report or a measured HPC performance study.

## v0.2 channel controls and decoding

- The System Simulator has a synchronized slider and numeric entry with 0.001 resolution, plus common probability presets. The channel diagram, transition matrix, capacity and labels change immediately. Channel or decoder changes and committed probability changes rerun the small transmission automatically.
- BSC shows flipped bits in orange. BEC shows erasures in blue and reports the number of compatible codewords. The raw channel output is distinct from the decoder input when inversion is used.
- The standard decoder remains the default. The optional channel-aware BSC mode inverts every received bit before ordinary decoding when the configured crossover probability is greater than 0.5. At p=0.5 there is no information about the input; at p=1 the aware decoder can recover perfectly if no extra manual flips are applied. BEC never uses inversion; selecting BEC resets and disables the BSC decoder choice.
- The original manual position 3 is retained for the ABAC demonstration. Clear the field to test random noise alone. Manual errors are applied after random noise, so a manual BSC flip can cancel a random flip. The channel capacity display refers only to the random channel, not manual injection or a particular finite code.
- Experiments include the optional decoder mode, consistent Monte Carlo counts and exact BLER enumeration, and a stale-results notice when controls change. Experiments do not automatically run when settings change. The request field is `decoder=standard` or `decoder=aware`; default is `standard`.
- The native, OpenMP, MPI, CUDA and WebAssembly engines share the decoding policy. Rebuild all backends after updating. The MSVC UTF-8 and legacy OpenMP fixes are included.

## Quick start — local CPU / OpenMP (Linux, WSL, macOS with suitable compiler)

From this repository's root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
./build/infocomm --serve 8080 web
```

Open `http://localhost:8080` in a browser. Stop with Ctrl+C. The native server serves both the frontend and API; no Python, Node, Conda, Docker or external web server is required. CMake and a C++17 compiler are required to build; OpenMP is optional. CMake detects OpenMP. The UI lists the capabilities of the running executable. It does not claim unavailable engines are ready.

Windows (Visual Studio 2026 with C++ workload and CMake 4.2 or newer; for VS 2022 use `Visual Studio 17 2022`):

```powershell
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --parallel 4
.\build\Release\infocomm.exe --serve 8080 web
```

Open the same URL. Windows compilation is included in CI but was not executed in the development container.

## GitHub Pages (standalone web version)

1. Create a GitHub repository and commit the contents of this directory (including `.github/workflows/pages.yml`). Use `main` or `master` as the default branch.
2. In repository Settings → Pages, choose **GitHub Actions** as the source. Use a public repository or an appropriately accessible Pages configuration.
3. Push a commit or run **Build, test and deploy** from Actions. The workflow builds and tests native Windows/Linux, compiles the C++ engine with the pinned Emscripten SDK, runs a WASM smoke test using Node, then deploys `web/` with `engine.js` and `engine.wasm`. The published URL is shown by the deployment job; no live URL exists until deployment succeeds.

Pages hosts static files only. Computation occurs inside a Web Worker in the user's browser. The engine works independently of an HPC server. Browser experiments are limited to two million total trials to keep interactive workloads bounded. Native experiments permit up to one billion total trials. This release does not implement a pool of browser workers or WebAssembly pthreads.

To build the browser assets manually after installing and activating Emscripten 3.1.74:

```bash
emcmake cmake -S . -B build-wasm -DCMAKE_BUILD_TYPE=Release
cmake --build build-wasm --parallel 2
cp build-wasm/engine.js build-wasm/engine.wasm web/
node tests/wasm_smoke.cjs
```

Serve `web/` over HTTP, not `file://`. For example, use the native server above to expose both WebAssembly and native engines in one UI. On GitHub Pages, the web engine works without any native server. GitHub-hosted HTTPS does not directly call a remote private HTTP API in this release; native/HPC mode serves the same frontend from the backend through localhost, avoiding CORS and mixed-content issues.

## HPC (node700 environment)

Baseline modules selected from the successful environment probes: `gcc/9.3.0`, `cmake/3.31.4`, `openmpi/4.1.6`, `cuda/12.2`; CentOS 7, glibc 2.17. CUDA is configured for the Tesla T4 (`sm_75`). The build scripts source these modules automatically. Build on the target HPC to avoid glibc incompatibility.

```bash
bash hpc/build.sh
bash hpc/smoke.sh
```

The second command runs actual identical simulation trials on CPU, OpenMP, two MPI ranks and one CUDA GPU and compares the results. Run it only on an authorized node or allocation with two CPU processes and a GPU. It does not submit jobs automatically. The prior hardware probes tested basic tools, not this application. `hpc/smoke.sh` must still be run on the target system.

Manual direct-node start (only if permitted by your HPC):

```bash
bash hpc/start.sh cpu 8080
# OR, stop the previous server first:
bash hpc/start.sh mpi 8080 2
# OR:
bash hpc/start.sh cuda 8080
```

Default direct-node OpenMP limit: two threads per process. MPI local mode explicitly declares slots and uses `self,vader` (shared memory) to avoid the observed OpenFabrics initialization warning. In the MPI server, rank 0 serves HTTP; workers wait for simulation requests and reduce counts. CUDA mode accelerates the independent Monte Carlo trials on the first visible GPU. The rest of the educational algorithms run on the host CPU. Select the active engine in the browser. MPI and CUDA are separate executable builds in this version; they are not combined into one MPI+CUDA engine.

If on a remote node, open an SSH tunnel from the workstation (replace login and compute host as appropriate; SSH forwarding must be allowed by the site):

```bash
ssh -N -L 8080:127.0.0.1:8080 -J USER@LOGIN_HOST USER@COMPUTE_HOST
```

Then visit `http://localhost:8080`. The server binds to IPv4 loopback only, validates the Host and Origin headers, and does not expose a public HTTP service. Do not make it public or use it as a general-purpose HTTP server. It is a single-user teaching/demo server, processing requests sequentially. Long jobs block subsequent requests; no cancellation, authentication beyond the SSH connection, TLS, or persistent job manager is included.

Slurm alternatives (run from the project root):

```bash
sbatch hpc/backend.slurm
# or sbatch hpc/mpi.slurm
# or sbatch hpc/cuda.slurm
squeue -u "$USER"
```

The selected Slurm partition, access, account and resource constraints may need changing. `cuda.slurm` uses `gpu4` as a candidate, not an access guarantee. `mpi.slurm` requests two nodes, two ranks per node, two threads per rank. The scripts use the allocation, not a fixed node. Use `scontrol show job JOB_ID` and the job log to locate rank 0 / batch host, and open the SSH tunnel. Stop the allocated server with `scancel JOB_ID`. Multi-node interconnect, mapping, Slurm scheduling and SSH tunneling have not been verified. If OpenFabrics initialization fails across nodes, consult site guidance; do not disable an inter-node transport blindly.

For CPU-only building without MPI or CUDA, the ordinary local CMake commands work after `module load gcc/9.3.0 cmake/3.31.4`. Optional CMake flags: `-DENABLE_OPENMP=OFF`, `-DENABLE_MPI=ON`, `-DENABLE_CUDA=ON`. Build CUDA on a supported toolchain; `-DCMAKE_CUDA_ARCHITECTURES=75` is the T4 target (currently set by CMakeLists).

## Laboratory pages

| Page | Implemented functionality |
|---|---|
| System simulator | Text → source bits → channel blocks → BSC/BEC → channel decode → source decode; manual 1-based bit flips/erasures; seed; padding; Hamming syndrome and matrices; codebook and prefix tree |
| Source coding | Huffman, Shannon, Shannon–Fano, Shannon–Fano–Elias, fixed-length coding, integer arithmetic coding; entropy, mean length or actual bits/symbol, Kraft sum where applicable; code tree and arithmetic interval trace |
| Channel analysis | Arbitrary DMC up to 32×32; input/output/joint distributions; conditional entropy, mutual information, Blahut–Arimoto capacity lower/upper bounds; one-use confusable input pairs |
| Experiments | Uncoded, Hamming (7,4), and repetition (12,4); BSC/BEC; reproducible noise sweep; exact block-error probability by enumeration; conditional BER, erasures, standard error; actual backend timing and JSON/CSV export, import saved results |
| Verification | Exhaustive small-code round trips/single-bit correction; ABAC example; conventions and edge cases |

## Examples and test conventions

The default UI input is `ABAC`, Huffman, Hamming, BSC, p=0, manual flip at position 3. It is a built-in engineering test fixture (not a submitted hand-worked report). The known outputs are asserted in `tests/core_tests.cpp`. The course requires the student's own hand-worked trial and report; independently work through your chosen example and document AI use according to the guide.

All logarithms base 2. Huffman ties are broken by smallest ASCII symbol of the subtree; the first popped node receives 0. For a one-symbol alphabet we use one bit, so the usual strict upper bound needs the special convention. Source symbols are printable ASCII, max 4096 characters. Shannon and SFE bit truncation use integer frequency fractions to avoid cumulative floating-point rounding. Arithmetic coding uses a 32-bit inclusive interval, E1/E2/E3 renormalization, termination and implicit zero padding at the decoder; the first 30 interval updates are shown. Prefix-code and Kraft statements do not apply to message-level arithmetic coding. Source probability model, message length and padding metadata are assumed known and not charged to transmission length. Source-decoder validity is not an integrity guarantee.

Channel coding uses binary linear Hamming with parity positions 1,2,4, repetition of each of four bits three times, or an uncoded four-bit block. BSC flips independently; BEC erases independently, and decoding enumerates compatible codewords for unique recovery. Hamming BSC syndrome decoding can miscorrect multiple errors. Theory enumerates every possible error/erasure mask for the all-zero codeword, valid here by linearity/symmetry. Unresolved erasures count as block errors; BER is conditional on decoded blocks (null if none decoded). Monte Carlo uses a deterministic SplitMix-style hash keyed by seed and trial index; partitioning trials across ranks or threads does not change the samples. Noise sweep points reuse the same random streams (correlated estimates across points). The plug-in standard error is not a confidence interval and is zero when all observations are identical; rare-error conclusions need adequate sample sizes.

The capacity optimization is iterative; the lower/upper bound gap indicates convergence. One-use support overlap is not the asymptotic zero-error capacity. Code rate below Shannon capacity does not imply zero error for finite block length.

### CLI and saved HPC experiments

```bash
./build/infocomm --query 'op=simulate&backend=omp&code=hamming&channel=bsc&noise=0,0.01,0.1,0.2&trials=100000&threads=4&seed=42' > experiment.json
```

Import `experiment.json` into the web Experiments page. CLI elapsed seconds are printed to stderr, so the JSON file contains only the computed results. The UI distinguishes imported data from a newly run experiment. JSON exported from the UI contains parameters and measured wall time as well. The `examples/` file is a locally measured CPU simulation, not an HPC benchmark.

### Automated tests

```bash
ctest --test-dir build --output-on-failure
```

`tests/core_tests.cpp` checks all 16 data words for each of the three block codes; all single-bit errors for Hamming and repetition; every erasure mask for every codeword; exact agreement between sequential/parallel/partitioned random trials; source round trips; ABAC fixture; capacity and invalid probability input. `tests/wasm_smoke.cjs` runs after WASM compilation in CI. `hpc/smoke.sh` compares native, OpenMP, MPI, CUDA simulation results.

## Architecture and scope

- `core/`: common source/channel algorithms and deterministic trial kernel, C++17.
- `app/`: command line, loopback HTTP server, WASM binding, MPI rank dispatcher, CUDA kernel.
- `web/`: HTML/CSS/vanilla JavaScript UI (no package manager); same assets on Pages and native/HPC servers.
- `hpc/`: module setup, build, smoke and server launch/Slurm scripts.
- `tests/`: core tests and WASM smoke tests.
- `.github/workflows/`: native build/test and WASM build/deploy.

The native CUDA and MPI paths accelerate Monte Carlo trials only. Educational calculations stay on the CPU; this is deliberate to keep one canonical implementation. This release does not implement arbitrary custom channel-code generators, full zero-error capacity search, exhaustive code design or Pareto optimization, multi-GPU scheduling, MPI+CUDA, WebAssembly multiworker parallelism, or a job dashboard. The delivered code has not yet been tested on the actual HPC or GitHub Pages. See `TEST_STATUS.md` for the specific verification boundary.
