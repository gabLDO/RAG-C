# Ed-RAG — Fase 2: RAG sobre documentos institucionais da UFG

Assistente de perguntas e respostas sobre normas e documentos oficiais da UFG (regulamento de graduação, calendários, PPC, editais), construído com **Retrieval-Augmented Generation** e avaliado experimento por experimento.

> **Status:** resultados disponíveis para os experimentos **E01 a E04** (recuperação). E05 a E10 estão implementados no notebook, mas ainda não foram executados de ponta a ponta. Todos os números abaixo são do **split `dev`**. O sistema de logs em C (`src/logs.c`) registra cada execução do pipeline.

---

## Estrutura do repositório

| Caminho | Conteúdo |
|---|---|
| `notebooks/notebookRAGmoadal.py` | Notebook completo (exportado do Colab): corpus, índice e experimentos E01–E10 |
| `src/logs.c` | Sistema de logs em C: gravação do log e programa de consulta |
| `assets/` | Gráficos usados neste README |

---

## Corpus e dataset

| Item | Valor |
|---|---|
| Documentos no corpus | 18 (resoluções do CEPEC, calendários 2026/2027, PPC de Ciência da Computação, editais, guias) |
| Documentos com conteúdo conferido manualmente | 8 de 18 (os demais foram identificados por busca e ainda precisam ser conferidos) |
| Chunks indexados | 962 |
| Perguntas no golden dataset | 20, todas no split `dev` |
| Perguntas respondíveis | 17 (11 simples, 4 multi-artigo, 2 multi-documento) |
| Perguntas sem resposta no corpus | 3 |

O golden dataset ainda é um **rascunho**: todas as entradas estão marcadas como "conferir no documento". Cada evidência aponta para um documento e um artigo e/ou um trecho literal.

---

## Pipeline

```
PDFs ──► Docling ──► chunking estrutural (seção + artigo, ≤ 800 tokens) ──► 962 chunks
                                                                              │
                                    ┌─────────────────────────────────────────┤
                                    ▼                                         ▼
                     embeddings text-embedding-3-small                    BM25
                                    └──────────────► fusão RRF ◄───────────────┘
                                                         │  20 candidatos
                                                         ▼
                                          reranker BAAI/bge-reranker-v2-m3
                                                         │
                                                         ▼
                                     dynamic top-k (limiar absoluto 0,807)
                                                         │  1 a 5 chunks
                                                         ▼
                                       gerador gpt-4.1-mini com citações [n]
```

**Chunking estrutural:** cada chunk respeita a hierarquia do documento (seção > artigo) e leva no início a trilha de cabeçalhos, para não perder o contexto de onde o trecho veio.

---
