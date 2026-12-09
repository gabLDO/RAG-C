<div align="center">

  <img src="assets/branding/logo.svg" width="110" alt="Ed-RAG Logo"/>

  <h1>Ed-RAG — Phase 02</h1>

  <p>
    Educational Corpus (UFG) and Document-Structure Chunking
  </p>

  <p>
    <sub>Continuation of the <a href="README.md">main README</a> (Phase 01 — Exploratory Research)</sub>
  </p>

</div>

---

> **Status:** The UFG corpus has been curated, ingested and
> indexed with a document-structure chunking strategy. The
> educational evaluation dataset is under construction; no
> quantitative retrieval results are reported yet.

## Overview

The second research phase introduces a multi-document
corpus based on institutional documentation from UFG.

This transition introduces new challenges involving
document diversity, metadata management, cross-document
retrieval and institutional knowledge organization.

The educational corpus requires its own evaluation
dataset and experimental baseline. Results from the Enel
exploratory phase are not treated as directly comparable
to UFG benchmarks.

## Corpus Curation

The initial download list was audited before ingestion.
It contained 307 entries with only 289 unique IDs, and the
175 entries outside the open-data portal pointed to only
**9 distinct PDF URLs**, with titles that did not match the
linked documents. The remaining 132 entries were monthly
lists of registered diplomas and data dictionaries.

The curated manifest (`data/manifests/corpus_ufg_v1.json`)
keeps the 8 text-bearing documents among the original 9
PDFs (the PROEC organizational chart was removed because it
contains no running text), removes diploma lists (tabular
personal data with no question-answering value) and data
dictionaries, and adds institutional documents located on
official UFG websites. Each entry records its validity
status (`vigencia`) and whether its content was checked or
only identified through search (`verificacao`).

| Document | Category | Year |
| :--- | :--- | :--- |
| Resolução CEPEC/UFG nº 1791/2022 — Regulamento Geral dos Cursos de Graduação (RGCG) | Resolution | 2022 |
| Resolução CEPEC/UFG nº 1699/2021 — Atividades Curriculares de Extensão (ACEx) | Resolution | 2021 |
| Resolução CEPEC/UFG nº 1693/2021 — Programa de Monitoria | Resolution | 2021 |
| Resolução CEPEC/UFG nº 1692/2021 — Projetos de Ensino | Resolution | 2021 |
| Resolução CEPEC/UFG nº 1538/2017 — Estágios curriculares | Resolution | 2017 |
| Resolução CEPEC/UFG nº 1966/2025 — Calendário Acadêmico 2026 | Resolution | 2025 |
| Resolução CEPEC/UFG nº 2022/2026 — Alteração do calendário 2026/2 | Resolution | 2026 |
| Resolução CEPEC/UFG nº 2019/2026 — Calendário Acadêmico 2027 | Resolution | 2026 |
| Resolução CEPEC/UFG nº 1683/2021 — PPC Ciência da Computação (INF) | Pedagogical project | 2021 |
| Grade Curricular — Bacharelado em Ciência da Computação (PPC 2024) | Pedagogical project | 2024 |
| Estatuto e Regimento Geral da UFG | Institutional | — |
| Guia de Integridade Acadêmica | Guide | 2024 |
| Fluxo de Orientação em Saúde para Estudantes | Guide | — |
| Edital PROGRAD nº 258/2026 — Monitoria 2026/2 | Call | 2026 |
| Edital PROGRAD nº 363/2026 — PET-Saúde (monitores) | Call | 2026 |
| Edital PROGRAD nº 364/2026 — PET-Saúde (tutores) | Call | 2026 |
| Calendário de Ações da PROEC 2026 | Planning | 2026 |
| Ofício Circular nº 67/2021/PRPG — Créditos e ECTS | Institutional | 2021 |

All 18 documents were successfully converted by Docling,
with OCR and table-structure models disabled.

## Chunking Strategy — Document Structure

The exploratory phase used fixed-size token windows. The
educational phase tests whether chunk boundaries defined by
the **document's own structure** improve retrieval on
normative documents, where the natural unit of meaning is
the article (caput, paragraphs and items).

Chunk boundaries are defined by three rules applied to the
elements extracted by Docling's `HierarchicalChunker`:

1. **Structural boundary.** A new chunk starts at every new
   section (change in the heading path) or at every new
   article (`Art. N`, including articles extracted as list
   items, e.g. `- Art. 7º`). Paragraphs (§), items and
   sub-items remain in the chunk of the article they belong
   to.
2. **Upper bound (`MAX_TOKENS = 800`).** A block larger than
   the upper bound is split **between paragraphs**, never
   inside one. A single element larger than the bound
   (e.g. a table) is split by line. Every resulting piece
   keeps the section heading path.
3. **Lower bound (`MIN_TOKENS = 30`).** A block smaller than
   the lower bound is appended to the previous chunk of the
   same document. Articles are never merged: each article
   remains its own unit regardless of length.

Every chunk is prefixed with its heading path (e.g.
`Seção IV Do Trancamento de Matrícula`), so that sub-chunks
are not detached from their context.

Rules 2 and 3 were introduced after inspecting the first
run, in which sections without articles (pedagogical project
sections, guides, tables) produced chunks of up to 3,595
tokens, and cover-page fields produced chunks of 4–14
tokens. The bounds `800` and `30` are design choices, not
tuned values, and are treated as experimental parameters.

## Chunk Statistics

<div align="center">

| Metric | First run (structure only) | Final (with bounds) |
| :--- | ---: | ---: |
| Chunks | 933 | 962 |
| Tokens per chunk — minimum | 4 | 20 |
| Tokens per chunk — median | 115 | 133 |
| Tokens per chunk — 90th percentile | — | 555 |
| Tokens per chunk — maximum | 3,595 | 800 |
| Chunks starting with an article | 401 | 402 (41.8%) |

</div>

Token counts use `cl100k_base` and include the heading path.
The maximum equals the upper bound, confirming that no chunk
exceeds it. Chunks below the 30-token lower bound remain only
where rule 3 does not allow merging (articles, or blocks that
would be appended to an article). Statistics and charts are
logged in MLflow (experiment `edrag-fase2-chunking`, run
`documento_secao_artigo`).

<p align="center">
  <img src="assets/charts/research/phase02_chunk_size_distribution.png"
       width="850" alt="Chunk Size Distribution"/>
</p>

<p align="center">
  <img src="assets/charts/research/phase02_chunks_per_document.png"
       width="850" alt="Chunks per Document"/>
</p>

## Indexing

| Parameter | Configuration |
| :--- | :--- |
| Embedding model | OpenAI text-embedding-3-small |
| Embedding dimensions | 1536 |
| Tokenizer used for measurement | `cl100k_base` (tiktoken) |
| Normalization | L2-normalized vectors (cosine similarity = dot product) |
| Index format | `indice_documento.npy` + `indice_documento_meta.json` |

Each index is stored with a provenance file recording the
embedding model, dimensions, encoding, chunking strategy,
SHA-256 hash of the chunk file and the ordered list of chunk
IDs. This addresses the index provenance limitation
identified in the exploratory phase.

## Preliminary Sanity Check

As a qualitative check (not an evaluation), the query
*"Quantas vezes posso trancar a matrícula?"* returned five
chunks, all from *Seção IV — Do Trancamento de Matrícula*
of the RGCG:

| Rank | Score | Content |
| ---: | ---: | :--- |
| 1 | 0.735 | Art. 73 — limit of 4 semester leaves |
| 2 | 0.733 | Art. 72 — leave permitted within the academic calendar |
| 3 | 0.704 | Art. 81 — leave *ex officio* is not counted toward the limit |
| 4 | 0.690 | Art. 80 — compulsory leave |
| 5 | 0.688 | Art. 78 — enrollment in summer/winter courses during leave |

The top-ranked chunk contains the answer together with its
paragraph (§ 1º), and the complete answer requires a second
article (Art. 81), retrieved at rank 3. The ranking was
unchanged when the corpus grew from 2 to 18 documents. The
near-tie between ranks 1 and 2 (0.735 vs 0.733) indicates
that ordering among related articles may be fragile, which
motivates the reranking stage planned for Phase 03.

## Evaluation Design

Because chunk IDs change whenever the chunking strategy
changes, relevance in the educational evaluation dataset is
defined **at the source level** (document + article, or
document + page for documents without articles), not at the
chunk level. A retrieved chunk counts as relevant if it
belongs to the annotated document and contains the annotated
article. This allows the same dataset to evaluate any
chunking strategy.

Each question records its type: single-article,
multi-article, multi-document or unanswerable.

## Preliminary Retrieval Results (dev split)

The three strategies were evaluated with the same embedding
model, the same questions and K = 5, on the 17 answerable
questions of the draft dev split (3 unanswerable questions
were excluded from the retrieval metrics).

| Strategy | Chunks | Hit@5 | Recall@5 | Precision@5 | MRR@5 |
| :--- | ---: | ---: | ---: | ---: | ---: |
| Document structure (section + article) | 962 | **94.1%** | **91.2%** | **29.4%** | **0.727** |
| Fixed tokens, 128 (15% overlap) | 1996 | 64.7% | 52.0% | 21.2% | 0.510 |
| Fixed tokens, 256 (15% overlap) | 997 | 70.6% | 66.7% | 17.6% | 0.588 |

<p align="center">
  <img src="assets/charts/research/phase02_retrieval_comparison_dev.png" width="700" alt="Retrieval metrics by chunking strategy (dev split)"/>
</p>

The document-structure strategy led on every metric. The
comparison with `tokens_256` is the most informative, since
both indexes have a similar number of chunks (962 vs 997),
so the difference is not explained by index size.

These numbers are **preliminary** and should be read with
the limitations below: with 17 questions, each question is
worth about 6 percentage points, and no confidence interval
was computed. Precision@5 is low by construction, because
most questions have one or two relevant sources and K = 5.

## Limitations

The evaluation dataset is a draft: 20 questions, dev split
only, written by the authors after reading the documents and
not yet independently reviewed. There is no held-out test
split yet, so the results above may overestimate performance.

**Possible measurement bias.** A chunk is marked relevant if
it contains the annotated passage *or* the header of the
annotated article (`Art. N`). Structure-based chunks always
start with the article header, while fixed-token windows may
contain the body of an article without its header. Part of
the gap between strategies may therefore come from the
relevance criterion rather than from retrieval quality. A
passage-only criterion should be reported as a check.

Unanswerable questions are not yet scored (no abstention or
answer-generation metric).

Article detection relies on a regular expression (`Art. N`);
documents without articles fall back to section-level
boundaries.

`MAX_TOKENS` and `MIN_TOKENS` were not tuned.

Ten documents in the manifest were identified through search
and their content has not yet been manually verified; the
version of the Estatuto e Regimento Geral contained in the
PDF must be confirmed.

OCR was disabled; a scanned PDF added in the future would
produce no text.

## Phase 02 Roadmap

- [x] UFG corpus validation and preprocessing
- [x] Multi-document ingestion
- [x] Document-level metadata management
- [ ] Educational evaluation dataset (draft: 20 questions, dev split; test split and review pending)
- [x] V1 — Multi-document RAG baseline (retrieval evaluated on the dev split)
- [x] Comparison with the token-based baseline (128 and 256 tokens) on the UFG corpus (preliminary)
- [ ] Passage-only relevance check and test-split evaluation

---

<div align="center">
  <img src="assets/branding/logo.svg" width="35" alt="Ed-RAG"/>
  <p><strong>Ed-RAG</strong></p>
  <sub>Research-driven engineering for educational knowledge systems.</sub>
</div>
