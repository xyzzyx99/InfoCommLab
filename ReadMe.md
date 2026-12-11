# InfoComm Lab

**An Interactive Information Theory and Communication System Simulator**

**Live application:** [Open InfoComm Lab](REPLACE_WITH_GITHUB_PAGES_URL)

## Introduction

InfoComm Lab is a browser-based educational application that integrates source coding, channel coding, channel modeling, information-theoretic analysis, and statistical experiments. It allows users to follow a message through a complete communication system and compare numerical results with theoretical predictions.

The communication process consists of source encoding, channel encoding, transmission through a noisy channel, channel decoding, and source decoding. Source coding reduces the number of bits needed to represent a message, while channel coding introduces redundancy to protect it against transmission errors.

### Main functions

| Laboratory | Function |
|---|---|
| System Simulator | End-to-end transmission with compression, error correction, bit flips and erasures. |
| Source Coding | Huffman, Shannon, Shannon–Fano, Shannon–Fano–Elias, fixed-length and arithmetic coding. |
| Channel Analysis | Entropy, joint and marginal probabilities, mutual information, channel capacity and one-use confusability. |
| Experiments | Monte Carlo simulation and exact block error probabilities for different channel codes and noise levels. |
| Verification | Automated channel-code checks and a predefined communication example. |

### How to run

Open the live application in a modern web browser with JavaScript and WebAssembly enabled. The application uses HTML, CSS and JavaScript for the interface and a C++17 computational core compiled to WebAssembly using Emscripten. Computation runs in the browser; no installation or separate server is required for the published application.

Select a laboratory, enter the input parameters, and click its corresponding run button. Results include intermediate calculations, numerical summaries, and visualizations where applicable.

---

## Example Usage

### 1. System Simulator

| Button / Control | Function | Example |
|---|---|---|
| Source message | Specifies the message to transmit | `ABAC` |
| Source code | Selects the compression algorithm | Huffman |
| Channel code | Selects the error correction scheme | Hamming (7,4) |
| Channel | Selects the channel model | BSC or BEC |
| Noise slider / Input | Sets the noise probability | `0.1` for 10% |
| Manual error / erasure positions | Corrupts specified one-based bit positions | `3` or `1,3`; blank for random noise only |
| Decoder | Selects the decoding strategy | Standard or Channel-aware |
| Seed | Controls reproducible random noise | `42` |
| Run transmission | Executes the communication process | Observe message recovery |

**Example:** Use `ABAC`, Huffman, Hamming (7,4), BSC, noise `0` and manual position `3`. Run the transmission and observe single-bit error correction. Change positions to `1,3` and compare BSC with BEC.

### 2. Source Coding

| Button / Control | Function | Example |
|---|---|---|
| Printable ASCII message | Specifies the input message | `AAABBC` |
| Algorithm | Selects the source coding algorithm | Huffman or Shannon |
| Encode and verify | Displays codewords, entropy, compression and decoding results | Compare 9 Huffman bits with 10 Shannon bits |

### 3. Channel Analysis

| Button / Control | Function | Example |
|---|---|---|
| BSC / BEC / Asymmetric | Loads a predefined transition matrix | Switch between BSC and BEC |
| Transition matrix | Defines channel transition probabilities | `0.9,0.1;0.1,0.9` |
| Input distribution | Defines input probabilities | `0.5,0.5` |
| Analyze channel | Calculates entropy, mutual information and capacity | BSC capacity ≈ 0.531004 |

### 4. Experiments

| Button / Control | Function | Example |
|---|---|---|
| Channel code / Channel | Selects the experiment configuration | Hamming (7,4), BSC |
| Decoder | Selects the decoding strategy | Standard or Channel-aware |
| Noise probabilities | Specifies multiple noise levels | `0.01,0.05,0.1,0.2` |
| Trials per noise value | Sets transmissions per noise level | `10000` |
| Seed | Controls reproducible random noise | `42` |
| Run experiment | Compares measured and exact block error rates | Observe error rate curves |
| Export JSON / CSV | Saves experiment results | Further data analysis |
| Import saved JSON | Loads previous experiment results | View a saved experiment |
