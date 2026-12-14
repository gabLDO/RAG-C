 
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
> Phases 01–03 have been completed. Retrieval optimization
> on the educational corpus is the next stage.

## Research Objectives

- Investigate the impact of chunking strategies on retrieval.
- Evaluate retrieval quality through quantitative benchmarks.
- Compare different RAG architectures under controlled conditions.
- Explore the trade-offs between accuracy, latency and cost.
- Develop reproducible experimental workflows.
- Investigate native C integration within a Python-based RAG system.
- Build a reliable institutional knowledge retrieval system.

## Architecture

The exploratory architecture follows a modular Naive RAG
pipeline, separating document ingestion, indexing, retrieval
and response generation.

```mermaid
flowchart TD
    subgraph Indexing
        A[PDF Documents] --> B[Document Parsing]
        B --> C[Text Chunking]
        C --> D[Embedding Generation]
        D --> E[Vector Index]
    end

    subgraph Retrieval
        F[User Query] --> G[Query Embedding]
        G --> H[Cosine Similarity]
        E --> H
        H --> I[Top-K Retrieval]
    end

    subgraph Generation
        I --> J[Context Assembly]
        J --> K[Language Model]
        K --> L[Grounded Response]
    end
```

### Technology Stack

| Component | Technology | Status |
| :--- | :--- | :--- |
| Core language | Python | Implemented |
| Document parsing | Docling Parse | Implemented |
| Tokenization | Tiktoken | Implemented |
| Embeddings | OpenAI text-embedding-3-small | Implemented |
| Vector storage | JSON | Implemented |
| Semantic retrieval | NumPy / Cosine Similarity | Implemented |
| Response generation | GPT-4.1 mini | Implemented |
| Experiment tracking | MLflow | Implemented |
| Native integration | C | Implemented (experimental) |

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

## Educational Corpus

The next research phase introduces a multi-document
corpus based on institutional documentation from UFG.

This transition introduces new challenges involving
document diversity, metadata management, cross-document
retrieval and institutional knowledge organization.

The educational corpus will require its own evaluation
dataset and experimental baseline.

Results from the Enel exploratory phase will not be
treated as directly comparable to UFG benchmarks.

Details and results are documented in
[Phase 02](readmept2.md) and [Phase 03](readmept3.md).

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
| [Phase 02 — Educational Corpus](readmept2.md) | UFG corpus, structure-aware chunking and retrieval evaluation |
| [Phase 03 — Native C Integration](readmept3.md) | C vector retrieval, Python integration and benchmark |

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

- [x] V7 — Native C integration

### Phase 04 — Retrieval Optimization

- [ ] V2 — Cross-encoder reranking
- [ ] V4 — Hybrid retrieval
- [ ] V5 — Embedding model evaluation

### Phase 05 — Generation and Engineering

- [ ] V6 — Language model evaluation
- [ ] Automated testing
- [ ] End-to-end evaluation
- [ ] Final technical report

---

<div align="center">
  <img src="assets/branding/logo.svg" width="35" alt="Ed-RAG"/>
  <p><strong>Ed-RAG</strong></p>
  <sub>Research-driven engineering for educational knowledge systems.</sub>
</div>
