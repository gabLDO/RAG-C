# Proof of Concept 02: Chunking

## 1. Abstract

This exploratory Enel PoC compares six fixed-size token chunk configurations using the same recorded 27 answerable development question IDs. The artifacts report top-5 page-relevance metrics for chunk sizes from 64 to 1024 tokens, with approximately 15% overlap. The 256-token run has the highest reported Hit Rate@5 and Recall@5; the 128-token run has the highest MRR; and the 1024-token run has the lowest recorded latency and precision. These are descriptive point estimates, not evidence of statistical significance or a causal chunk-size effect. The experiments precede the planned UFG corpus work.

## 2. Research motivation

The notebook replaces the baseline's character-based segmentation with fixed-size token windows and exposes chunk size as an experimental parameter. The saved results vary chunk size while keeping the recorded overlap ratio, embedding model, retrieval method, top-k, and development split constant. This offers an exploratory view of how chunk granularity relates to retrieval quality, index size, and measured retrieval latency.

The preserved source corpus is the Enel low-voltage PDF referenced in the notebooks. The larger UFG institutional-document corpus is a future research phase and is not represented by these result files.

## 3. Research objectives

- Compare page-level retrieval metrics across six fixed-token chunk sizes.
- Describe observed trade-offs among precision, recall, MRR, Hit Rate@5, index chunk count, and measured latency.
- Keep the Enel experiments as exploratory PoCs and identify provenance gaps to address before evaluation on UFG documents.

The notebooks do not specify a formal statistical hypothesis or a statistical testing plan.

## 4. System architecture

```mermaid
flowchart TD
	PDF[Enel low-voltage PDF in Colab Drive] --> Parse[Docling PDF parsing]
	Parse --> PageText[Extract word cells per page]
	PageText --> Tokenize[tiktoken cl100k_base]
	Tokenize --> Chunk[Fixed token windows; size varies; 15 percent overlap]
	Chunk --> Embed[text-embedding-3-small, 1536 dimensions]
	Embed --> Index[JSON embedding index in Drive]
	Dev[27 answerable development questions] --> QEmbed[Query embedding]
	QEmbed --> Rank[Cosine similarity over indexed chunks]
	Index --> Rank
	Rank --> TopK[Top-5 chunks]
	TopK --> PageEval[Page-level Hit Rate, Recall, Precision, MRR]
	TopK -. separate, not scored .-> Generate[Optional GPT-4.1-mini generation]
```

The optional response-generation stage appears in the notebook but is outside the saved retrieval benchmark. The result artifacts identify the architecture as `naive_rag` and retrieval as cosine similarity.

## 5. Experimental methodology

The notebook uses Docling to extract word-cell text from each page, tokenizes page text with `tiktoken.encoding_for_model("text-embedding-3-small")`, and creates fixed token windows within each page. The overlap is calculated as `round(chunk_size * 15 / 100)` and the stride is `chunk_size - overlap`. The evaluated sizes are 64, 128, 192, 256, 512, and 1024 tokens.

Each resulting chunk is embedded with `text-embedding-3-small` and represented by a 1536-dimensional vector. For each question, the benchmark embeds the query, ranks all stored chunks by cosine similarity, returns the top five, records elapsed time around retrieval, and compares returned page numbers with the question's expected pages. The notebook selects rows where the split is `dev` and `respondivel` is true. Every artifact contains 27 questions and the same 27 unique question IDs; these are answerable development questions, not test-set questions.

The V2 notebook's default `CHUNK_SIZE` is 1024; the other five JSON artifacts are parameterized variants represented by the same notebook code. The six artifact chunk-size/overlap pairs agree with the notebook's rounded 15% formula.

## 6. Technical implementation

- Parsing and page extraction: `docling-parse`, with the same page-wise word-cell extraction code as the baseline notebook.
- Tokenization: `cl100k_base`, selected through the tokenizer associated with `text-embedding-3-small`.
- Chunking: fixed token windows, page-local, with the overlap and stride recorded per artifact.
- Embeddings: `text-embedding-3-small`, 1536 dimensions.
- Retrieval: cosine similarity against the stored chunk vectors; top-k is 5.
- Evaluation: page-level judgments calculated from the returned chunk page numbers.
- Result persistence: one JSON artifact per configuration under [`evaluation/results/research/`](../../evaluation/results/research/).

The source notebook is [`poc_02_chunking.ipynb`](../../notebooks/research/poc_02_chunking.ipynb). It persists newly generated vectors to the same Drive index path used for the baseline, so a separate index lineage is not encoded in these artifacts. The benchmark calls the query embedding and retrieval routine, not answer generation.

## 7. Controlled variables

Recorded as common across the six V2 artifacts: `naive_rag` architecture, `docling-parse`, `text-embedding-3-small`, 1536 embedding dimensions, cosine similarity, top-k 5, `dev` split, and 27 questions. The notebook code uses the same page extraction procedure for each run. The manipulated parameter is chunk size; overlap count and stride are derived from the fixed 15% overlap ratio.

The data source, golden dataset content/version, exact embedding-index fingerprint, execution timestamp, code revision, dependency environment, and API/service configuration are not recorded in the artifacts. The baseline JSON lacks the configuration metadata needed for a fully controlled comparison against V2. Thus, consistency of the V2 metadata is verified, but identity and provenance of each underlying index are not.

## 8. Evaluation metrics

The unit of relevance is the **page**, while retrieval returns a ranked list of five **chunks**:

- **Hit Rate@5**: fraction of questions with at least one expected page in the top five.
- **Recall@5**: per-question fraction of unique expected pages found in the returned list, averaged across questions.
- **Precision@5**: fraction of the five returned entries whose page is expected, averaged across questions. The implementation counts repeated chunks from the same expected page as separate relevant entries.
- **MRR**: mean reciprocal of the rank of the first returned chunk whose page is expected. Rank is chunk position, including repeated pages.
- **Mean latency**: mean duration around query embedding plus in-process cosine scoring and sorting; response generation is not included.

The recall implementation uses a set of retrieved page numbers, whereas precision and reciprocal rank operate on the original ranked chunk list. Therefore, the metric definitions are not all based on a deduplicated page ranking. In particular, repeated chunks from one relevant page can improve the implemented precision while occupying positions that would otherwise be available to other pages.

## 9. Experimental results

The table below transcribes the aggregate values in the linked JSON artifacts. Percentages are the stored fractions multiplied by 100 and rounded to two decimal places. Latencies are converted from the stored seconds and rounded to three decimal places. `Chunks` is the artifact's `total_chunks` field.

| Chunk size (tokens) | Overlap (tokens) | Stride (tokens) | Chunks | Questions | Hit Rate@5 | Recall@5 | Precision@5 | MRR | Mean latency (s) | Artifact |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| 64 | 10 | 54 | 1491 | 27 | 88.89% | 83.95% | 40.74% | 0.7265 | 0.561 | [JSON](../../evaluation/results/research/v2_token_64_overlap_10.json) |
| 128 | 19 | 109 | 788 | 27 | 88.89% | 83.95% | 39.26% | 0.7562 | 0.451 | [JSON](../../evaluation/results/research/v2_token_128_overlap_19.json) |
| 192 | 29 | 163 | 516 | 27 | 88.89% | 82.72% | 37.04% | 0.7191 | 0.349 | [JSON](../../evaluation/results/research/v2_token_192_overlap_29.json) |
| 256 | 38 | 218 | 410 | 27 | 92.59% | 84.57% | 33.33% | 0.7481 | 0.296 | [JSON](../../evaluation/results/research/v2_token_256_overlap_38.json) |
| 512 | 77 | 435 | 245 | 27 | 88.89% | 82.72% | 30.37% | 0.6790 | 0.280 | [JSON](../../evaluation/results/research/v2_token_512_overlap_77.json) |
| 1024 | 154 | 870 | 167 | 27 | 88.89% | 83.95% | 21.48% | 0.6543 | 0.241 | [JSON](../../evaluation/results/research/v2_token_1024_overlap_154.json) |

For context, the baseline artifact reports 81.48% Hit Rate@5, 74.69% Recall@5, 31.85% Precision@5, MRR 0.7173, and 0.309 seconds mean latency for the same question IDs. Its JSON does not include chunk size or total chunk count; the baseline notebook specifies 1000 characters with 150 characters of overlap. See [PoC 01: Baseline](poc_01_baseline.md) and [`baseline_v1.json`](../../evaluation/results/research/baseline_v1.json).

## 10. Comparative analysis

Among the token configurations, 64 tokens has the highest reported precision (40.74%) and 128 tokens has the highest MRR (0.7562). The 256-token configuration has the highest Hit Rate@5 (92.59%) and Recall@5 (84.57%), while retaining 33.33% precision and an observed mean latency of 0.296 seconds. At 1024 tokens, chunk count is lowest (167) and recorded latency is lowest (0.241 seconds), but precision (21.48%) and MRR (0.6543) are also lowest among the V2 runs.

These measurements illustrate a descriptive trade-off: smaller chunks create more indexed units and can yield higher precision in these results, while larger chunks reduce the number of indexed vectors and coincide with lower recorded latency but weaker precision and rank quality at the largest size. Recall is comparatively stable across sizes, with a peak at 256 tokens. The trend is not strictly monotonic: for example, 128 tokens has higher MRR and precision than 192 tokens, and 256 tokens has higher latency than 512 tokens. Because query embedding calls an external service and no repeated controlled timing trials are recorded, latency differences cannot be attributed to chunk count alone. No statistical significance is claimed.

## 11. Limitations and threats to validity

- **Unverifiable index provenance.** All V2 runs use the same Drive index path in notebook code. The artifacts store configuration and chunk count, but no index checksum, corpus version, build timestamp, or run-to-index identifier. The source PDF and index are not included with the reviewed JSON files.
- **Notebook execution provenance is incomplete.** The notebook contains saved cell outputs, but its execution metadata does not identify completed cell executions. It is not possible to independently verify that every JSON artifact was generated by the current notebook state.
- **Metric unit mismatch.** Relevance is page-level, but rankings are chunk-level; recall deduplicates pages while precision and MRR do not. Duplicate page results appear in the artifacts.
- **Baseline metadata asymmetry.** The baseline artifact omits parameters and chunk count, weakening baseline-to-V2 interpretation.
- **Small answerable development set.** Each result covers 27 questions. No test split, unanswerable questions, or UFG questions are evaluated here.
- **Latency confounding.** Timing includes query embedding service latency and local work; there are no recorded repeated trials, warm-up controls, hardware details, or API timing breakdowns.
- **No answer-quality assessment.** The benchmark does not measure generated answer correctness, citation grounding, faithfulness, or user-facing latency.
- **No statistical uncertainty.** The JSON files contain point estimates only; no confidence intervals, paired statistical tests, or significance evidence is supplied.

## 12. Reproducibility

The notebook is [`poc_02_chunking.ipynb`](../../notebooks/research/poc_02_chunking.ipynb), and the six run artifacts are linked in the results table. The notebook expects a PDF, golden dataset, and embedding index in Google Drive. Those inputs and their versions are not recorded alongside the result files. Credentials are retrieved from Colab userdata and must be supplied outside the repository.

The recorded size/overlap pairs are internally consistent with `round(chunk_size * 0.15)`, and their stride values equal `chunk_size - overlap`. All seven artifacts share the same 27 question IDs. This verifies consistency of recorded configuration and evaluation-set identity, not that the exact source index or environment can be reconstructed. A reproducible rerun should version the PDF and question set, record index hashes and code/dependency versions, and export run timestamps and timing conditions.

## 13. Conclusion

The saved Enel V2 results show that chunk size changes the observed page-level retrieval metrics and the recorded index size. The 256-token run provides the strongest observed hit rate and recall, the 128-token run the strongest MRR, and the 64-token run the strongest implemented precision; the 1024-token run has the fewest chunks and lowest recorded latency but the weakest precision and MRR. These conclusions are descriptive of this 27-question answerable development set and the current artifacts only. They are exploratory, not statistically significant findings or evidence of expected behavior on the UFG corpus.

## 14. Future work

- Review and fix the page-versus-chunk metric semantics; consider deduplicating ranked results by page before page-level precision and MRR.
- Make the baseline and all chunking runs use a versioned, checksummed index with complete parameters and corpus identity in each artifact.
- Repeat measurements under controlled timing conditions and report uncertainty before drawing performance conclusions.
- Include held-out and unanswerable questions and assess answer quality separately from retrieval.
- Preserve these Enel PoCs as the exploratory phase, then run a separately versioned evaluation on the larger UFG institutional-document corpus.