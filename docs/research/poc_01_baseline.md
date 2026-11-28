# Proof of Concept 01: Baseline

## 1. Abstract

This exploratory proof of concept (PoC) establishes a first retrieval benchmark over the Enel low-voltage technical-document workflow referenced by the notebook. The notebook extracts page text, splits each page into overlapping character windows, embeds each window, and ranks stored vectors by cosine similarity. The saved baseline artifact reports retrieval metrics for 27 answerable development questions at top-5. It does not record baseline chunk-count or run-configuration metadata, so its score can be reported but its index provenance cannot be independently established from the artifact.

## 2. Research motivation

The notebook progresses from a single semantic-search example to a repeatable benchmark over answerable development questions. The baseline provides an exploratory reference point before the subsequent token-based chunk-size study. These Enel experiments are retained as proofs of concept and precede the planned evaluation on a larger UFG institutional-document corpus; the UFG corpus is not evaluated here.

## 3. Research objectives

- Establish a page-aware ingestion and embedding workflow for the Enel document referenced by the notebook.
- Measure top-5 retrieval quality and retrieval-call latency on the answerable development subset.
- Preserve a reference result for comparison with the later fixed-token chunking PoC.

These are objectives inferred from the notebook workflow; the notebook does not report a preregistered protocol or a formal hypothesis.

## 4. System architecture

```mermaid
flowchart TD
	PDF[Enel low-voltage PDF in Colab Drive] --> Parse[Docling PDF parsing]
	Parse --> PageText[Extract word cells per page]
	PageText --> Chunks[1000-character chunks with 150-character overlap]
	Chunks --> Embed[ text-embedding-3-small embeddings ]
	Embed --> Index[JSON embedding index in Drive]
	Dev[Answerable development questions] --> QEmbed[Query embedding]
	QEmbed --> Rank[Cosine similarity over indexed chunks]
	Index --> Rank
	Rank --> TopK[Top-5 chunk results]
	TopK --> Score[Page-level retrieval metrics]
	TopK -. separate, not included in benchmark .-> Generate[Optional GPT-4.1-mini answer generation]
```

The generation call is present as a notebook demonstration. The benchmark code measures retrieval and does not score generated answers.

## 5. Experimental methodology

The notebook loads the PDF from a Google Drive path, extracts non-empty page text from Docling word cells, and processes each page independently. Each page is segmented into 1000-character windows with a 150-character overlap. The embedding model is `text-embedding-3-small`; the notebook validates 1536-dimensional vectors and stores text, file name, page number, and embedding in a JSON index.

For evaluation, the notebook filters the golden dataset to rows with `split == "dev"` and `respondivel == true`. The baseline JSON contains 27 questions. A query embedding is compared against all indexed chunk embeddings, and the five highest-scoring chunks are returned. The seven available artifacts (baseline and six V2 runs) contain the same 27 unique question IDs. The questions are answerable development questions, not a held-out test set.

## 6. Technical implementation

- PDF parsing: `docling-parse`, using `DoclingPdfParser` and materialized word-cell text.
- Chunking: fixed character windows, 1000 characters per window and 150 characters of overlap, applied within each page.
- Embeddings: OpenAI `text-embedding-3-small`, with 1536 dimensions checked in the notebook.
- Retrieval: cosine similarity calculated against each stored embedding, descending sort, and top-5 chunk selection.
- Evaluation: page IDs attached to retrieved chunks are compared with the expected page IDs in the golden dataset.
- Output: the notebook exports aggregate and question-level measurements to [`baseline_v1.json`](../../evaluation/results/research/baseline_v1.json).

The source notebook is [`poc_01_baseline.ipynb`](../../notebooks/research/poc_01_baseline.ipynb). The benchmark does not call the answer-generation model; therefore, these are retrieval results, not answer-quality results.

## 7. Controlled variables

Within the baseline run, the notebook holds top-k at 5 and uses the same embedding model for document and query vectors. The evaluation subset is defined by the answerable development filter. The PDF parser and page-text extraction are specified in the notebook.

For the cross-PoC comparison, the V2 notebook also specifies `docling-parse`, `text-embedding-3-small`, cosine similarity, top-k 5, and development data. However, the baseline JSON does not contain its chunk parameters, parser/model identifiers, chunk count, or dataset split. Those controls can be read from the notebook code but cannot be joined to the exported baseline run with an index identifier or checksum.

## 8. Evaluation metrics

The benchmark returns five chunks and evaluates relevance at the **page level**:

- **Hit Rate@5**: fraction of questions with at least one expected page among retrieved results.
- **Recall@5**: for each question, unique expected pages retrieved divided by unique expected pages; averaged over questions.
- **Precision@5**: relevant returned entries divided by returned entries; averaged over questions. In the implementation, returned entries are chunks, and repeated chunks from a relevant page are counted repeatedly.
- **MRR**: mean reciprocal rank of the first returned chunk whose page is expected.
- **Mean latency**: mean time around the `recuperar` call. This includes query embedding and in-process ranking, but not answer generation.

The implementation deduplicates page IDs for recall but not for precision or rank positions. Consequently, the reported precision and MRR are page-relevance judgments over a ranked chunk list, not metrics over a deduplicated ranked-page list. This distinction should be kept in mind when interpreting the scores.

## 9. Experimental results

The following values are taken from the aggregate fields in [`baseline_v1.json`](../../evaluation/results/research/baseline_v1.json). Percentages are converted from the stored fractions; latency is in seconds.

| Run | Chunk configuration recorded in notebook | Questions | Hit Rate@5 | Recall@5 | Precision@5 | MRR | Mean latency (s) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Baseline V1 | 1000 characters; 150-character overlap | 27 | 81.48% | 74.69% | 31.85% | 0.7173 | 0.309 |

The artifact itself records 27 questions and the aggregate metrics, but not the chunk configuration or total chunk count. The configuration shown in the table comes from the notebook code, not from the JSON run metadata.

## 10. Comparative analysis

As a descriptive cross-artifact comparison, the 256-token V2 run reports a higher Hit Rate@5 (92.59% versus 81.48%), Recall@5 (84.57% versus 74.69%), Precision@5 (33.33% versus 31.85%), and MRR (0.7481 versus 0.7173), with a lower recorded mean latency (0.296 versus 0.309 seconds). The detailed V2 results are documented in [PoC 02: Chunking](poc_02_chunking.md).

This difference is not evidence that chunking alone caused the change: the baseline export lacks configuration and index provenance, latency is not controlled for external-service or runtime conditions, and no repeated-run uncertainty or significance analysis is supplied. Treat this comparison as exploratory.

## 11. Limitations and threats to validity

- **Index provenance is unverified.** The notebook writes the index to a Google Drive path, but the index is not among the reviewed repository artifacts. The result JSON has no index fingerprint, corpus identifier/version, build timestamp, or code revision.
- **Baseline run metadata is incomplete.** `baseline_v1.json` does not persist chunk size, overlap, chunk count, parser, model, or split fields, even though several are visible in notebook code.
- **Metric implementation counts duplicate pages inconsistently.** Recall deduplicates page IDs, while precision and MRR use the ranked chunk list. Repeated chunks for one page can influence scores and occupy multiple ranks.
- **Small, selected evaluation set.** Results cover 27 answerable development questions and do not establish performance on unanswerable, held-out, or UFG questions.
- **Retrieval-only evaluation.** Generated answer correctness, citation quality, and faithfulness are not measured by these metrics.
- **Latency is environment-dependent.** Query embedding uses an external API; hardware, network, service conditions, warm-up, and repeated-trial statistics are not recorded.
- **No statistical significance evidence.** The artifact reports point averages only, with no confidence intervals, paired tests, or repeated runs.

## 12. Reproducibility

The source workflow is available in [`poc_01_baseline.ipynb`](../../notebooks/research/poc_01_baseline.ipynb), and the exported aggregate and per-question results are in [`baseline_v1.json`](../../evaluation/results/research/baseline_v1.json). The notebook references `baixa_tensao.pdf`, `golden_dataset.json`, and an embedding index under Google Drive; these inputs are not bundled with the reviewed artifacts. Credentials are obtained from Colab userdata and should not be embedded in the repository.

Notebook cells have stored outputs, but the notebook execution metadata does not identify a completed execution for those cells. The current notebook and JSON therefore do not provide a complete, independently replayable run record. Reproduction requires the exact source PDF, dataset version, index build procedure, service/model versions, and a fresh execution with recorded provenance.

## 13. Conclusion

The baseline demonstrates a concrete end-to-end retrieval benchmark: page-level PDF extraction, character-based overlapping chunks, dense embeddings, cosine ranking, and top-5 evaluation on 27 answerable development questions. Its saved scores are a useful exploratory reference, but incomplete run metadata and unverified index lineage prevent treating it as a fully reproducible benchmark or as a statistically supported performance claim.

## 14. Future work

- Preserve the Enel results as exploratory PoCs and record corpus/index fingerprints for subsequent runs.
- Re-run the baseline with complete configuration, dataset, and environment metadata.
- Evaluate the larger UFG institutional-document corpus as a distinct future phase, without conflating it with these Enel results.
- Define whether evaluation ranks chunks or deduplicated pages, then align precision, recall, and MRR implementations with that unit.
- Add held-out and unanswerable questions, answer-generation metrics, and repeated trials before making broader claims.

