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

**Chunking estrutural:** cada chunk respeita a hierarquia do documento (seção > artigo) e leva no início a trilha de cabeçalhos, para não perder o contexto de onde o trecho veio.

---

## Resultados (split dev)

### E01–E02 — Busca e reranking

![Recall e MRR por K](assets/recuperacao_por_k.png)

| Estratégia | Hit@1 | Recall@5 | MRR@5 | Recall@20 |
|---|---:|---:|---:|---:|
| Vetorial | 58,8% | 91,2% | 0,727 | 94,1% |
| BM25 | 58,8% | 76,5% | 0,681 | 91,2% |
| Híbrido (RRF 50/50) | 70,6% | 85,3% | 0,794 | 97,1% |
| Híbrido ponderado (30% vetorial / 70% BM25) | 76,5% | 91,2% | 0,824 | 94,1% |
| **Híbrido + reranker** | **94,1%** | **94,1%** | **0,971** | **97,1%** |
| Híbrido ponderado + reranker | 94,1% | 91,2% | 0,971 | 94,1% |

- **O reranker foi o maior ganho do pipeline:** o Hit@1 sobe de 70,6% para 94,1%, e o MRR@5 de 0,794 para 0,971. O custo é uma latência média de cerca de 1,7 s por pergunta para buscar e reranquear 20 candidatos.
- **A ponderação do RRF ajuda sem o reranker, mas não com ele.** Os pesos 30/70 foram os melhores no grid search (de 10% a 90%). Com o reranker depois, a versão ponderada empata no Hit@1 e perde um pouco de recall, então o pipeline final usa o RRF sem pesos.

### E03 — Avaliação com LLM-as-a-Judge

Um juiz (`gpt-4.1-mini`) deu nota de 0 a 3 para a relevância de cada chunk do top-5. As métricas consideram relevante uma nota ≥ 2, e nDCG@5 usa as notas como ganho.

| Estratégia | nDCG@5 | Precisão semântica@5 | Concordância com rótulo determinístico |
|---|---:|---:|---:|
| **Híbrido + reranker** | **0,935** | **58,8%** | 68,2% |
| Híbrido ponderado + reranker | 0,908 | 54,1% | 72,9% |
| Vetorial | 0,727 | 49,4% | 80,0% |
| Híbrido ponderado | 0,687 | 41,2% | 83,5% |
| Híbrido (RRF) | 0,687 | 41,2% | 83,5% |
| BM25 | 0,508 | 29,4% | 91,8% |

A ordem das estratégias segundo o juiz é a mesma da avaliação determinística. A concordância é menor justamente nas estratégias com reranker: o juiz considera relevantes chunks que o golden dataset não marcou. Isso sugere que as evidências anotadas estão incompletas para algumas perguntas, e é algo a revisar no dataset.

### E04 — Dynamic top-k

![Dynamic top-k](assets/e04_dynamic_topk.png)

| | Top-5 fixo | Dynamic (score do reranker ≥ 0,807) |
|---|---:|---:|
| Chunks por pergunta | 5,00 | 2,18 |
| Tokens de contexto | 1.768 | 855 (−51,7%) |
| Precisão semântica | 58,8% | 94,7% |
| Hit semântico / direto | 100% / 100% | 100% / 100% |
| Recall das evidências | 94,1% | 91,2% |

O dynamic top-k corta o contexto pela metade e quase elimina chunks irrelevantes. O custo é uma evidência a menos em uma pergunta, dentro da tolerância definida de −3 p.p. de recall.

---

## Experimentos implementados, ainda sem resultados

| Experimento | Técnica | Base |
|---|---|---|
| E05 | Geração com citações `[n]` | — |
| E06 | Query rewriting (pergunta reescrita para a busca) | Rewrite-Retrieve-Read (Ma et al., 2023) |
| E07 | Contextual retrieval (contexto gerado por LLM antes de cada chunk) | Anthropic (2024) |
| E08 | Fallback adaptativo: limiar no score do reranker, reescrita e abstenção | CRAG (Yan et al., 2024) |
| E09 | Verificação de respostas (faithfulness e qualidade das citações) com revisão | ALCE (Gao et al., 2023) |
| E10 | Avaliação end-to-end no split de teste, com juiz independente e IC 95% por bootstrap | — |

---

## Sistema de logs em C

Tudo o que acontece no pipeline é gravado em `edrag.log` por uma biblioteca em C (`src/logs.c`), chamada pelo Python via `ctypes`. Cada linha tem o formato `data_hora ⇥ nível ⇥ evento ⇥ mensagem`, com os níveis `DEBUG`, `INFO`, `AVISO` e `ERRO`.

**O que é registrado, sem mudar as células existentes:**

| Evento | Conteúdo |
|---|---|
| `openai_chat`, `openai_embedding` | Toda chamada à API: modelo, tokens de entrada, em cache e de saída, tempo e erro |
| Funções do pipeline (`busca_hibrida`, `aplicar_reranking`, `reescrever`, `recuperar_contexto`, `gerar_resposta`, `gerar_resposta_adaptativa`, `verificar_resposta`, `gerar_resposta_verificada` e outras) | Tempo, pergunta e resumo do resultado; uma abstenção do E08 é registrada como `AVISO` |
| `celula` | Cada célula executada no notebook: título, tempo e erro, se houver |

**Uso de memória dinâmica em C:**
- cada linha é lida com um buffer que dobra de tamanho com `realloc` quando enche, então não há limite de tamanho;
- as entradas ficam num vetor dinâmico (`ListaLogs`);
- o resumo por evento e a soma de tokens por modelo usam vetores que crescem da mesma forma;
- tudo é liberado ao final. O código compila sem avisos (`-Wall -Wextra -pedantic`) e foi verificado com Valgrind e AddressSanitizer, sem vazamentos.

**Programa de consulta:**

    ./consulta_logs edrag.log              # todas as linhas
    ./consulta_logs edrag.log -n ERRO      # só um nível
    ./consulta_logs edrag.log -b geracao   # busca no evento ou na mensagem
    ./consulta_logs edrag.log -r           # resumo por nível e por evento
    ./consulta_logs edrag.log -t           # chamadas e tokens da OpenAI por modelo

**Compilação:**

    gcc -Wall -Wextra -O2 -shared -fPIC -o liblogs.so logs.c   # biblioteca usada pelo Python
    gcc -Wall -Wextra -O2 -o consulta_logs logs.c              # programa de consulta

No notebook, isso é feito por três células: **#L1** (depois da #1) grava o `logs.c`, **#L2** compila e liga o log ao pipeline, e **#L3** (no final) mostra o resumo, os erros e os tokens e copia o log para o Drive.

---

## Limitações

- **O dataset é pequeno e está perto do teto.** Com 17 perguntas respondíveis, cada pergunta vale cerca de 5,9 p.p. Por isso, várias diferenças entre estratégias correspondem a uma única pergunta, e o reranker já chega a 94–97% nas métricas de recuperação. É preciso incluir perguntas mais difíceis: paráfrases com vocabulário diferente do documento, perguntas que dependem de mais de um trecho e mais perguntas sem resposta.
- **Não existe split de teste.** Todas as 20 perguntas são `dev`, e todas as escolhas (pesos do RRF, limiar do dynamic top-k) foram feitas nelas. Os números acima são otimistas e não medem generalização. O E10 exige um split `test` separado.
- **O golden dataset e parte do corpus ainda não foram conferidos.** As 20 perguntas estão como rascunho, e 10 dos 18 documentos ainda não foram conferidos.
- **O juiz do E03 é o mesmo modelo do gerador** (`gpt-4.1-mini`) e não foi validado contra anotação humana.

---

## Como reproduzir

1. Abra o notebook (`notebooks/`) no Google Colab, com runtime de GPU (o reranker usa GPU).
2. Cadastre a chave `OPENAI_API_KEY` nos Secrets do Colab.
3. Disponibilize `corpus_ufg_v1.json` e `ufg_golden_dataset.json`: a célula #2 pede o upload se eles não estiverem no ambiente.
4. Execute as células em ordem, incluindo #L1 e #L2 logo após a #1, para ativar os logs. Os resultados são salvos como `resultados_*.csv`, e a célula de backup copia tudo para `MyDrive/EdRAG/fase2`.
5. Rode a #L3 no final para ver o resumo do log e salvá-lo em `MyDrive/EdRAG/fase2/logs`.

| Componente | Escolha |
|---|---|
| Extração de PDF | Docling (sem OCR e sem estrutura de tabela) |
| Embeddings | `text-embedding-3-small` |
| Busca lexical | BM25 (`rank_bm25`) |
| Reranker | `BAAI/bge-reranker-v2-m3`, 20 candidatos |
| Gerador e juiz (E03) | `gpt-4.1-mini` |
| Logs | C (`src/logs.c`) via `ctypes` |
