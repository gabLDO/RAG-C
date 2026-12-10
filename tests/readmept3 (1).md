<div align="center">

  <img src="assets/branding/logo.svg" width="110" alt="Ed-RAG Logo"/>

  <h1>Ed-RAG — Phase 03</h1>

  <p>
    Native C Integration for Vector Retrieval
  </p>

  <p>
    <sub>Continuation of <a href="readmept2.md">Phase 02</a> (Educational Corpus and Document-Structure Chunking)</sub>
  </p>

</div>

---

> **Status:** A native C implementation of the vector search
> step has been written, integrated with Python through
> `ctypes`, validated against NumPy and benchmarked on the
> UFG index. The C implementation returns identical results
> but is slower than NumPy at the current index size.

## Overview

This phase investigates native C integration within the
Python-based RAG pipeline, one of the research objectives
listed in the main README.

The component chosen for the experiment is **vector
retrieval**: comparing the query embedding with every chunk
embedding and returning the top-k most similar chunks. It is
the step executed on every query and the one with the
simplest, most isolated interface, which makes it a natural
candidate for a native implementation.

The research question is not whether C *can* perform the
search, but whether a native implementation brings a
measurable benefit over the existing NumPy implementation.

## Implementation

The search is implemented in `busca.c` and compiled as a
shared library (`libbusca.so`).

| Function | Description |
| :--- | :--- |
| `produto_interno(a, b, dim)` | Dot product between two vectors |
| `norma(a, dim)` | Euclidean norm, `sqrtf(a · a)` |
| `similaridade_cosseno(a, b, dim)` | `(a · b) / (‖a‖ · ‖b‖)`, clamped to [-1, 1] |
| `angulo(a, b, dim)` | Angle between two vectors, `acosf(cos θ)` |
| `buscar(vetores, n, dim, query, k, indices, scores)` | Scores every vector against the query and returns the top-k |

`buscar` keeps the top-k results in an array ordered by
score, inserting each new candidate in place (insertion into
a sorted array of size k), which avoids sorting all `n`
scores. Complexity is O(n · dim) for scoring plus O(n · k)
in the worst case for selection.

The function validates its inputs (null pointers,
non-positive sizes) and caps `k` at `n`. It returns the
number of results written, or `-1` on invalid input.

Clamping the cosine to [-1, 1] before `acosf` prevents
floating-point rounding (e.g. `1.0000001`) from producing
`NaN`.

### Build

```bash
gcc -O2 -Wall -Wextra -shared -fPIC -o libbusca.so busca.c -lm
```

`-lm` links the math library required by `sqrtf` and `acosf`.

### Python Integration

`testar_busca.py` loads the library with `ctypes`, declares
the argument types of `buscar` and passes NumPy arrays as
`float32` and `int32` pointers, without copying the index.

## Experimental Setup

| Parameter | Configuration |
| :--- | :--- |
| Index | `indice_documento.npy` (Phase 02, document-structure chunking) |
| Index size | 962 vectors × 1536 dimensions, `float32` |
| Embeddings | OpenAI text-embedding-3-small, L2-normalized |
| Queries | 50 index vectors with Gaussian noise (σ = 0.01), re-normalized |
| K | 5 |
| Repetitions | 20 passes over the 50 queries per implementation |
| Reference | `np.argsort(-(V @ q))[:K]` (NumPy / BLAS) |
| Compiler flags | `-O2`, no architecture-specific flags |

A run is considered correct when the C implementation
returns the same top-k indices as NumPy, in the same order,
with scores within an absolute tolerance of 1e-4.

Reported times are the mean wall-clock time per query,
measured from Python, and therefore include the `ctypes`
call overhead.

## Results

| Implementation | Correct | Time per query | Relative to NumPy |
| :--- | ---: | ---: | ---: |
| C — cosine similarity | 50/50 | 1.95 ms | ~26× slower |
| C — dot product | 50/50 | 0.78 ms | ~10× slower |
| NumPy (BLAS) | reference | 0.074–0.086 ms | 1× |

## Discussion

**Correctness.** Both C variants reproduce the NumPy ranking
and scores on all 50 queries.

**Cosine vs. dot product.** Because the embeddings are
L2-normalized, `‖a‖ · ‖b‖ = 1` and cosine similarity is
mathematically identical to the dot product. Computing the
norms adds two extra dot products per chunk without changing
the ranking, which explains the ~2.5× slowdown of the cosine
variant. The dot product is therefore the appropriate
scoring function for this index; the cosine and angle
functions are kept as utilities for non-normalized vectors.

**C vs. NumPy.** NumPy delegates `V @ q` to an optimized BLAS
library, which uses SIMD instructions and cache-aware memory
access. A straightforward scalar loop compiled with `-O2`
does not reach that level of optimization, so the native
implementation is about an order of magnitude slower.

**Conclusion.** At the current index size, a native C
implementation of vector retrieval is correct but provides
no performance benefit over NumPy. Retrieval latency is also
unlikely to be a bottleneck: at under 0.1 ms per query it is
expected to be small compared with the embedding API call and
answer generation, which were not timed in this experiment.

## Limitations

Measurements were taken on a single machine and a single
run; no confidence intervals were computed and the hardware
configuration was not recorded in detail.

Queries are perturbed index vectors, not real user questions.
This is sufficient for correctness and latency, which do not
depend on query meaning, but it does not measure retrieval
quality.

Timing includes Python and `ctypes` overhead, which may
represent a significant share of the C measurement at this
scale.

The C code was compiled without `-O3`, `-march=native`,
explicit SIMD or multithreading. NumPy's BLAS backend may use
several threads.

Only exhaustive (brute-force) search was evaluated. Larger
indexes might justify approximate nearest-neighbor methods
instead of a native exhaustive search.

## Phase 03 Roadmap

- [x] Native C implementation of vector retrieval
- [x] Python integration through `ctypes`
- [x] Correctness validation against NumPy
- [x] Latency benchmark on the UFG index

---

<div align="center">
  <img src="assets/branding/logo.svg" width="35" alt="Ed-RAG"/>
  <p><strong>Ed-RAG</strong></p>
  <sub>Research-driven engineering for educational knowledge systems.</sub>
</div>
