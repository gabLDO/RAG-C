<div align="center">

  <img src="assets/branding/logo.svg" width="110" alt="Ed-RAG Logo"/>

  <h1>Ed-RAG</h1>

  <p>
    Retrieval-Augmented Generation for Educational Knowledge Systems
  </p>

  <img src="https://img.shields.io/badge/Python-3776AB?style=flat-square&logo=python&logoColor=white"/>
  <img src="https://img.shields.io/badge/C-A8B9CC?style=flat-square&logo=c&logoColor=white"/>
  <img src="https://img.shields.io/badge/OpenAI-412991?style=flat-square&logo=openai&logoColor=white"/>
  <img src="https://img.shields.io/badge/Docling-6366F1?style=flat-square"/>
  <img src="https://img.shields.io/badge/MLflow-0194E2?style=flat-square&logo=mlflow&logoColor=white"/>

  <p>
    <sub>Research · Engineering · Education</sub>
  </p>

  <p>
    <a href="#overview">Overview</a> ·
    <a href="#architecture">Architecture</a> ·
    <a href="#experimental-results">Benchmarks</a> ·
    <a href="#documentation">Documentation</a> ·
    <a href="#roadmap">Roadmap</a>
  </p>

</div>

---

<div align="center">

  <a href="https://youtu.be/tY3cqPOHDOw" target="_blank">
    <img src="https://img.youtube.com/vi/tY3cqPOHDOw/maxresdefault.jpg" width="720" alt="Assista à demonstração do Ed-RAG no YouTube"/>
  </a>

  <p><sub>▶ Clique na imagem para assistir à demonstração no YouTube</sub></p>

</div>

---

## Overview

Ed-RAG is a research-oriented Retrieval-Augmented Generation
(RAG) project focused on educational and institutional
knowledge systems.

The project investigates how document processing, chunking
strategies, semantic retrieval and architectural decisions
influence the quality, efficiency and reliability of
knowledge-grounded language models.

Initially developed under the name **Energy-RAG**, the
project conducted exploratory experiments using technical
documentation from the energy sector. These experiments
established a methodological foundation for its transition
to educational knowledge retrieval.

The current research direction focuses on institutional
documents from the Federal University of Goiás (UFG).

> **Project status:** Active research and development.
> Retrieval experiments E01–E04 on the UFG corpus are complete
> (hybrid search, reranking, LLM-as-a-Judge and Dynamic Top-K).
> E05–E10 (generation, query rewriting, abstention and answer
> verification) are implemented but have not yet been run end
> to end. All UFG results below come from the `dev` split.

## Research Objectives

- Investigate the impact of chunking strategies on retrieval.
- Evaluate retrieval quality through quantitative benchmarks.
- Compare different RAG architectures under controlled conditions.
- Explore the trade-offs between accuracy, latency and cost.
- Develop reproducible experimental workflows.
- Investigate native C integration within a Python-based RAG system.
- Build a reliable institutional knowledge retrieval system.

## Architecture

The current architecture extends the original Naive RAG
baseline into a hybrid, self-checking pipeline organized
in three stages: indexing, retrieval and generation.

<p align="center">
  <img src="assets/architecture/ed-rag-architecture.png"
       width="900" alt="Ed-RAG Architecture"/>
</p>

### Pipeline Overview

1. **Indexing** — 18 UFG documents are parsed with Docling and
   split with structure-aware chunking (section + article,
   ≤ 800 tokens, each chunk prefixed with its heading path),
   producing 962 chunks. Each chunk is indexed twice: as dense
   embeddings and in a BM25 lexical index.
2. **Hybrid retrieval** — the student's question is run
   against both indices and the rankings are fused with
   Reciprocal Rank Fusion (RRF), keeping 20 candidates.
3. **Reranking and selection** — a cross-encoder
   (`BAAI/bge-reranker-v2-m3`) reranks the candidates. Dynamic
   Top-K keeps only chunks with a reranker score ≥ 0.807
   (1 to 5 chunks per question).
4. **Fallback and abstention** — if the score is too low, the
   query can be rewritten (when enabled) and searched again.
   If the new score is still insufficient, the system abstains
   instead of answering without evidence (inspired by CRAG).
5. **Generation and verification** — the LLM generates an
   answer from the selected context, a factual verification
   step checks it against the sources, a conditional revision
   fixes unsupported claims, and the final answer is returned
   with `[n]` citations to its sources.

A native **C logger** (`src/logs.c`), loaded through `ctypes`,
records every pipeline call to `edrag.log`: OpenAI requests
(model, tokens, latency, errors), pipeline functions and
notebook cells. Abstentions are logged as warnings. This
integration has been tested locally.

> Steps 4 and 5 are implemented (E06, E08, E09) but have not
> yet been evaluated.

```mermaid
flowchart LR
    subgraph Indexing
        A[UFG Documents] --> B[Docling]
        B --> C[Structure-aware Chunking]
        C --> D[Embeddings]
        C --> E[BM25]
        D --> F[Indices]
        E --> F
    end

    subgraph Retrieval
        Q[Student Question] --> H[Hybrid Search - RRF]
        F --> H
        H --> R[Cross-Encoder]
        R --> S1{Score sufficient?}
        S1 -- Yes --> K[Dynamic Top-K]
        S1 -- No --> W[Query Rewriting - optional]
        W --> N[New Search]
        N --> S2{Score sufficient?}
        S2 -- Yes --> K
        S2 -- No --> X[Abstention]
    end

    subgraph Generation
        K --> G[LLM Generator]
        G --> V[Factual Verification]
        V --> RV[Conditional Revision]
        RV --> O[Answer with Sources]
    end

    K -.-> L[(C Logger via ctypes)]
    G -.-> L
    V -.-> L
    RV -.-> L
```

### Technology Stack

| Component | Technology | Status |
| :--- | :--- | :--- |
| Core language | Python | Implemented |
| Document parsing | Docling (no OCR, no table structure) | Implemented |
| Chunking | Structure-aware (section + article, ≤ 800 tokens) | Evaluated |
| Dense retrieval | OpenAI text-embedding-3-small | Evaluated |
| Lexical retrieval | BM25 (`rank_bm25`) | Evaluated |
| Rank fusion | Reciprocal Rank Fusion (RRF) | Evaluated |
| Reranking | `BAAI/bge-reranker-v2-m3` (20 candidates) | Evaluated |
| Context selection | Dynamic Top-K (score ≥ 0.807) | Evaluated |
| Retrieval judge | LLM-as-a-Judge (`gpt-4.1-mini`) | Evaluated |
| Response generation | `gpt-4.1-mini` with `[n]` citations | Implemented |
| Query fallback | Query rewriting + abstention | Implemented |
| Answer checking | Factual verification + conditional revision | Implemented |
| Experiment tracking | MLflow | Implemented |
| Logging | C logger via `ctypes` | Tested locally |
| Vector search | Native C (`ctypes`) vs NumPy | Benchmarked |

## Exploratory Research

Before transitioning to the educational domain, two
proofs of concept were developed using technical
documentation from Enel.

| Experiment | Research Focus | Status |
| :--- | :--- | :--- |
| PoC 01 | Character-based chunking baseline | Completed |
| PoC 02 | Fixed-size token chunking | Completed |

These experiments are preserved as historical research
artifacts and provide methodological guidance for
subsequent Ed-RAG experiments.

### Experimental Configuration

| Parameter | Configuration |
| :--- | :--- |
| Corpus | Enel technical documentation |
| Golden dataset | 50 questions |
| Development split | 30 questions |
| Test split | 20 questions |
| Evaluated development questions | 27 answerable questions |
| Embedding dimensions | 1536 |
| Retrieval method | Cosine similarity |
| Top-K | 5 |
| Nominal token overlap | 15% |
| Relevance granularity | Document page |

## Experimental Results

### PoC 02 — Token-based Chunking

Six token-based chunking configurations were evaluated
to investigate the relationship between chunk size and
retrieval performance.

<div align="center">

| Chunk Size | Hit Rate@5 | Recall@5 | Precision@5 | MRR@5 | Latency |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 64 | 88.9% | 84.0% | **40.7%** | 0.727 | 561 ms |
| 128 | 88.9% | 84.0% | 39.3% | **0.756** | 451 ms |
| 192 | 88.9% | 82.7% | 37.0% | 0.719 | 349 ms |
| 256 | **92.6%** | **84.6%** | 33.3% | 0.748 | 296 ms |
| 512 | 88.9% | 82.7% | 30.4% | 0.679 | 280 ms |
| 1024 | 88.9% | 84.0% | 21.5% | 0.654 | **241 ms** |

</div>

### Key Findings

- Smaller chunks achieved higher page-level precision.
- The 128-token configuration achieved the highest MRR@5.
- The 256-token configuration achieved the highest
  Hit Rate@5 and Recall@5.
- Larger chunks were associated with lower observed
  retrieval latency.
- The 128-token and 256-token configurations were
  selected as candidates for subsequent investigations.

### Visual Analysis

<p align="center">
  <img src="assets/charts/research/chunk_sensitivity.svg"
       width="850" alt="Chunk Size Sensitivity"/>
</p>

<p align="center">
  <img src="assets/charts/research/retrieval_latency.svg"
       width="850" alt="Retrieval Latency"/>
</p>

### Experimental Limitations

These results represent exploratory development-set
experiments rather than final system performance.

Relevance was evaluated at the page level, which does
not necessarily establish the relevance of individual
retrieved chunks.

Retrieval latency includes query embedding time and
may be influenced by external API variability.

The results do not establish statistical significance
or generalization to the educational corpus.

Embedding index provenance must be verified before
drawing definitive comparative conclusions.

## Educational Corpus — UFG (Phase 02)

| Item | Value |
| :--- | :--- |
| Documents | 18 (CEPEC resolutions, 2026/2027 calendars, CS course plan, calls, guides) |
| Manually verified documents | 8 of 18 |
| Indexed chunks | 962 |
| Golden dataset | 20 questions, all in the `dev` split (draft) |
| Answerable questions | 17 (11 simple, 4 multi-article, 2 multi-document) |
| Unanswerable questions | 3 |

Results from the Enel exploratory phase are not treated as
directly comparable to UFG benchmarks.

### Chunking Strategies

Structure-aware chunking outperformed fixed-size token
chunking on every retrieval metric.

<p align="center">
  <img src="assets/charts/research/phase02_retrieval_comparison_dev.png"
       width="850" alt="Chunking strategies on the UFG corpus"/>
</p>

### E01–E02 — Hybrid Search and Reranking

| Strategy | Hit@1 | Recall@5 | MRR@5 | Recall@20 |
| :--- | ---: | ---: | ---: | ---: |
| Vector | 58.8% | 91.2% | 0.727 | 94.1% |
| BM25 | 58.8% | 76.5% | 0.681 | 91.2% |
| Hybrid (RRF 50/50) | 70.6% | 85.3% | 0.794 | 97.1% |
| Weighted hybrid (30% vector / 70% BM25) | 76.5% | 91.2% | 0.824 | 94.1% |
| **Hybrid + reranker** | **94.1%** | **94.1%** | **0.971** | **97.1%** |
| Weighted hybrid + reranker | 94.1% | 91.2% | 0.971 | 94.1% |

- The reranker was the largest gain in the pipeline: Hit@1
  rose from 70.6% to 94.1% and MRR@5 from 0.794 to 0.971, at
  a cost of about 1.7 s per question.
- RRF weighting helps without the reranker but not with it,
  so the final pipeline uses unweighted RRF.

### E03 — LLM-as-a-Judge

A `gpt-4.1-mini` judge scored each top-5 chunk from 0 to 3
(relevant when ≥ 2; nDCG@5 uses the scores as gain).

| Strategy | nDCG@5 | Semantic Precision@5 | Agreement with labels |
| :--- | ---: | ---: | ---: |
| **Hybrid + reranker** | **0.935** | **58.8%** | 68.2% |
| Weighted hybrid + reranker | 0.908 | 54.1% | 72.9% |
| Vector | 0.727 | 49.4% | 80.0% |
| Hybrid (RRF) | 0.687 | 41.2% | 83.5% |
| BM25 | 0.508 | 29.4% | 91.8% |

The judge ranks the strategies in the same order as the
deterministic evaluation. Lower agreement for reranked
strategies suggests the golden dataset's evidence
annotations are incomplete for some questions.

### E04 — Dynamic Top-K

| | Fixed Top-5 | Dynamic (score ≥ 0.807) |
| :--- | ---: | ---: |
| Chunks per question | 5.00 | 2.18 |
| Context tokens | 1,768 | 855 (−51.7%) |
| Semantic precision | 58.8% | 94.7% |
| Semantic / direct hit | 100% / 100% | 100% / 100% |
| Evidence recall | 94.1% | 91.2% |

Dynamic Top-K halves the context and nearly eliminates
irrelevant chunks, losing one piece of evidence in a single
question (within the −3 p.p. recall tolerance).

### Implemented, Not Yet Evaluated

| Experiment | Technique | Reference |
| :--- | :--- | :--- |
| E05 | Generation with `[n]` citations | — |
| E06 | Query rewriting | Rewrite-Retrieve-Read (Ma et al., 2023) |
| E07 | Contextual retrieval | Anthropic (2024) |
| E08 | Adaptive fallback: reranker threshold, rewriting and abstention | CRAG (Yan et al., 2024) |
| E09 | Answer verification (faithfulness, citation quality) with revision | ALCE (Gao et al., 2023) |
| E10 | End-to-end evaluation on a test split, independent judge, 95% bootstrap CI | — |

### Phase 02 Limitations

- With 17 answerable questions, each question is worth about
  5.9 p.p.; many differences between strategies come down to
  a single question.
- There is no test split yet: all thresholds and weights were
  tuned on `dev`, so these numbers are optimistic.
- The golden dataset is still a draft, and 10 of the 18
  documents have not been manually verified.
- The E03 judge is the same model as the generator and has
  not been validated against human labels.

Full details: [Phase 02 report](readmept2%20.md).

## Native C Integration (Phase 03)

The vector search step was reimplemented in C, called from
Python through `ctypes` and benchmarked against NumPy on the
UFG index (962 × 1536, `float32`, K = 5, 50 queries).

| Implementation | Correct | Time per query | Relative to NumPy |
| :--- | ---: | ---: | ---: |
| C — cosine similarity | 50/50 | 1.95 ms | ~26× slower |
| C — dot product | 50/50 | 0.78 ms | ~10× slower |
| NumPy (BLAS) | reference | 0.074–0.086 ms | 1× |

The C implementation reproduces NumPy's rankings exactly but
is slower: NumPy delegates to an optimized BLAS, while the C
version is a scalar loop compiled with `-O2`. Since the
embeddings are L2-normalized, the dot product is the
appropriate scoring function. At the current index size,
native vector search brings no performance benefit, and C is
used in production for logging instead.

Full details: [Phase 03 report](tests/readmept3%20%281%29.md).

## Experiment Tracking

MLflow is used to organize and compare experimental runs.

Tracked information includes:

- Experiment configurations.
- Chunk size and overlap.
- Embedding model and retrieval parameters.
- Retrieval evaluation metrics.
- Query-level results.
- Average retrieval latency.
- Experimental JSON artifacts.

## Repository Structure

```text
Ed-RAG/
├── assets/
│   ├── branding/
│   ├── charts/
│   ├── architecture/
│   └── screenshots/
├── data/
│   └── manifests/
├── docs/
│   ├── research/
│   └── experiments/
├── evaluation/
│   ├── datasets/
│   └── results/
├── notebooks/
│   └── research/
├── scripts/
├── src/
│   ├── python/
│   └── native/
├── tests/
├── CHANGELOG.md
├── requirements.txt
└── README.md
```

## Documentation

| Document | Description |
| :--- | :--- |
| [PoC 01 — Baseline](docs/research/poc_01_baseline.md) | Initial retrieval architecture and baseline methodology |
| [PoC 02 — Chunking](docs/research/poc_02_chunking.md) | Token-based chunking experiments and analysis |
| [Architecture](docs/architecture.md) | System architecture and component design |
| [Methodology](docs/methodology.md) | Experimental methodology and evaluation protocol |
| [Roadmap](docs/roadmap.md) | Planned research and development stages |
| [Phase 02 — Educational Corpus](readmept2%20.md) | UFG corpus, structure-aware chunking and retrieval evaluation |
| [Phase 03 — Native C Integration](tests/readmept3%20%281%29.md) | C vector retrieval, Python integration and benchmark |

## Roadmap

### Phase 01 — Exploratory Research

- [x] Document parsing and ingestion
- [x] Character-based chunking
- [x] Semantic retrieval baseline
- [x] Golden dataset creation
- [x] Token-based chunking experiments
- [x] MLflow experiment tracking

### Phase 02 — Educational Knowledge Retrieval

- [x] UFG corpus validation and preprocessing
- [x] Multi-document ingestion
- [x] Document-level metadata management
- [x] Educational evaluation dataset
- [x] V1 — Multi-document RAG baseline
- [x] V3 — Structure-aware chunking

### Phase 03 — Native C Integration

- [x] V7 — Native C vector search (validated and benchmarked)
- [x] C logger integrated through `ctypes`

### Phase 04 — Retrieval Optimization

- [x] V2 — Cross-encoder reranking (E02)
- [x] V4 — Hybrid retrieval with RRF (E01)
- [x] LLM-as-a-Judge retrieval evaluation (E03)
- [x] Dynamic Top-K (E04)
- [ ] V5 — Embedding model evaluation
- [ ] Contextual retrieval (E07)

### Phase 05 — Generation and Engineering

- [ ] Generation with citations (E05)
- [ ] Query rewriting (E06)
- [ ] Adaptive fallback and abstention (E08)
- [ ] Answer verification and revision (E09)
- [ ] V6 — Language model evaluation
- [ ] Test split and end-to-end evaluation (E10)
- [ ] Automated testing
- [ ] Final technical report

---

<div align="center">
  <img src="assets/branding/logo.svg" width="35" alt="Ed-RAG"/>
  <p><strong>Ed-RAG</strong></p>
  <sub>Research-driven engineering for educational knowledge systems.</sub>
</div>
