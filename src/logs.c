#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Tipos */

#ifdef _WIN32
#define LOG_API __declspec(dllexport)
#else
#define LOG_API
#endif

typedef struct {
    char *linha;      /* campos apontam para cá */
    char *data_hora;
    char *nivel;
    char *evento;
    char *mensagem;
} EntradaLog;

/* Vetor dinâmico */
typedef struct {
    EntradaLog *itens;
    size_t quantidade;
    size_t capacidade;
} ListaLogs;

/* Escrita */
LOG_API int  log_iniciar(const char *caminho);
LOG_API int  log_registrar(const char *nivel, const char *evento, const char *mensagem);
LOG_API void log_encerrar(void);

/* Leitura */
ListaLogs *log_carregar(const char *caminho);
int  log_corresponde(const EntradaLog *e, const char *nivel, const char *termo);
void log_liberar(ListaLogs *lista);

/* Log */

static FILE *arquivo_log = NULL;

static const char *NIVEIS[] = {"DEBUG", "INFO", "AVISO", "ERRO"};
#define QTD_NIVEIS (sizeof NIVEIS / sizeof NIVEIS[0])

static int nivel_valido(const char *nivel) {
    if (nivel == NULL) return 0;
    for (size_t i = 0; i < QTD_NIVEIS; i++)
        if (strcmp(nivel, NIVEIS[i]) == 0) return 1;
    return 0;
}

/* Troca \t e \n por espaço */
static char *copiar_limpo(const char *texto) {
    if (texto == NULL) texto = "";
    size_t n = strlen(texto);
    char *copia = malloc(n + 1);
    if (copia == NULL) return NULL;
    for (size_t i = 0; i < n; i++) {
        char c = texto[i];
        copia[i] = (c == '\t' || c == '\n' || c == '\r') ? ' ' : c;
    }
    copia[n] = '\0';
    return copia;
}

int log_iniciar(const char *caminho) {
    if (arquivo_log != NULL) fclose(arquivo_log);
    arquivo_log = fopen(caminho, "a");
    return arquivo_log != NULL ? 0 : -1;
}

int log_registrar(const char *nivel, const char *evento, const char *mensagem) {
    if (arquivo_log == NULL || !nivel_valido(nivel)) return -1;

    char data_hora[20];
    time_t agora = time(NULL);
    struct tm *t = localtime(&agora);
    if (t == NULL || strftime(data_hora, sizeof data_hora, "%Y-%m-%d %H:%M:%S", t) == 0)
        return -1;

    char *ev = copiar_limpo(evento);
    char *msg = copiar_limpo(mensagem);
    if (ev == NULL || msg == NULL) {
        free(ev);
        free(msg);
        return -1;
    }

    int ok = fprintf(arquivo_log, "%s\t%s\t%s\t%s\n", data_hora, nivel, ev, msg) >= 0;
    fflush(arquivo_log);

    free(ev);
    free(msg);
    return ok ? 0 : -1;
}

void log_encerrar(void) {
    if (arquivo_log != NULL) {
        fclose(arquivo_log);
        arquivo_log = NULL;
    }
}

/* Lê linha de qualquer tamanho (realloc) */
static char *ler_linha(FILE *f) {
    size_t capacidade = 128, tamanho = 0;
    char *buffer = malloc(capacidade);
    if (buffer == NULL) return NULL;

    int c;
    while ((c = fgetc(f)) != EOF && c != '\n') {
        if (tamanho + 1 >= capacidade) {
            capacidade *= 2;
            char *novo = realloc(buffer, capacidade);
            if (novo == NULL) {
                free(buffer);
                return NULL;
            }
            buffer = novo;
        }
        buffer[tamanho++] = (char)c;
    }

    if (c == EOF && tamanho == 0) {
        free(buffer);
        return NULL;
    }
    if (tamanho > 0 && buffer[tamanho - 1] == '\r') tamanho--;
    buffer[tamanho] = '\0';
    return buffer;
}

/* Separa os 4 campos */
static int separar_campos(EntradaLog *e) {
    char *campos[4];
    char *p = e->linha;
    campos[0] = p;
    for (int i = 1; i < 4; i++) {
        p = strchr(p, '\t');
        if (p == NULL) return -1;
        *p = '\0';
        p++;
        campos[i] = p;
    }
    e->data_hora = campos[0];
    e->nivel = campos[1];
    e->evento = campos[2];
    e->mensagem = campos[3];
    return 0;
}

static int adicionar(ListaLogs *lista, EntradaLog e) {
    if (lista->quantidade == lista->capacidade) {
        size_t nova = lista->capacidade == 0 ? 16 : lista->capacidade * 2;
        EntradaLog *novo = realloc(lista->itens, nova * sizeof *novo);
        if (novo == NULL) return -1;
        lista->itens = novo;
        lista->capacidade = nova;
    }
    lista->itens[lista->quantidade++] = e;
    return 0;
}

ListaLogs *log_carregar(const char *caminho) {
    FILE *f = fopen(caminho, "r");
    if (f == NULL) return NULL;

    ListaLogs *lista = calloc(1, sizeof *lista);
    if (lista == NULL) {
        fclose(f);
        return NULL;
    }

    char *linha;
    while ((linha = ler_linha(f)) != NULL) {
        EntradaLog e = {0};
        e.linha = linha;
        if (separar_campos(&e) != 0) {
            free(linha);
            continue;
        }
        if (adicionar(lista, e) != 0) {
            free(linha);
            break;
        }
    }

    fclose(f);
    return lista;
}

/* NULL = sem filtro */
int log_corresponde(const EntradaLog *e, const char *nivel, const char *termo) {
    if (nivel != NULL && strcmp(e->nivel, nivel) != 0) return 0;
    if (termo != NULL && strstr(e->evento, termo) == NULL && strstr(e->mensagem, termo) == NULL)
        return 0;
    return 1;
}

void log_liberar(ListaLogs *lista) {
    if (lista == NULL) return;
    for (size_t i = 0; i < lista->quantidade; i++)
        free(lista->itens[i].linha);
    free(lista->itens);
    free(lista);
}

/* Consulta */

typedef struct {
    const char *evento;
    size_t quantidade;
} ContagemEvento;

static void imprimir_resumo(const ListaLogs *lista, const char *nivel, const char *termo) {
    const char *niveis[] = {"DEBUG", "INFO", "AVISO", "ERRO"};
    size_t por_nivel[4] = {0};
    size_t total = 0;

    ContagemEvento *eventos = NULL;
    size_t qtd_eventos = 0, cap_eventos = 0;

    for (size_t i = 0; i < lista->quantidade; i++) {
        const EntradaLog *e = &lista->itens[i];
        if (!log_corresponde(e, nivel, termo)) continue;
        total++;

        for (int k = 0; k < 4; k++)
            if (strcmp(e->nivel, niveis[k]) == 0) por_nivel[k]++;

        size_t j = 0;
        while (j < qtd_eventos && strcmp(eventos[j].evento, e->evento) != 0) j++;
        if (j == qtd_eventos) {
            if (qtd_eventos == cap_eventos) {
                size_t nova = cap_eventos == 0 ? 8 : cap_eventos * 2;
                ContagemEvento *novo = realloc(eventos, nova * sizeof *novo);
                if (novo == NULL) {
                    fprintf(stderr, "Sem memória para o resumo.\n");
                    free(eventos);
                    return;
                }
                eventos = novo;
                cap_eventos = nova;
            }
            eventos[qtd_eventos].evento = e->evento;
            eventos[qtd_eventos].quantidade = 0;
            qtd_eventos++;
        }
        eventos[j].quantidade++;
    }

    printf("Total de registros: %zu\n\nPor nível:\n", total);
    for (int k = 0; k < 4; k++)
        printf("  %-6s %zu\n", niveis[k], por_nivel[k]);
    printf("\nPor evento:\n");
    for (size_t j = 0; j < qtd_eventos; j++)
        printf("  %-28s %zu\n", eventos[j].evento, eventos[j].quantidade);

    free(eventos);
}

typedef struct {
    char modelo[64];
    size_t chamadas;
    long entrada, cache, saida;
} UsoModelo;

/* Número depois de "chave=" */
static long valor_campo(const char *mensagem, const char *chave) {
    const char *p = strstr(mensagem, chave);
    if (p == NULL) return 0;
    return strtol(p + strlen(chave), NULL, 10);
}

/* Texto depois de "modelo=" */
static void ler_modelo(const char *mensagem, char *destino, size_t tamanho) {
    const char *p = strstr(mensagem, "modelo=");
    size_t n = 0;
    if (p != NULL) {
        p += strlen("modelo=");
        while (p[n] != '\0' && p[n] != ' ' && n + 1 < tamanho) {
            destino[n] = p[n];
            n++;
        }
    }
    destino[n] = '\0';
}

static void imprimir_tokens(const ListaLogs *lista) {
    UsoModelo *usos = NULL;
    size_t qtd = 0, cap = 0;

    for (size_t i = 0; i < lista->quantidade; i++) {
        const EntradaLog *e = &lista->itens[i];
        if (strncmp(e->evento, "openai_", 7) != 0 || strcmp(e->nivel, "ERRO") == 0) continue;

        char modelo[64];
        ler_modelo(e->mensagem, modelo, sizeof modelo);

        size_t j = 0;
        while (j < qtd && strcmp(usos[j].modelo, modelo) != 0) j++;
        if (j == qtd) {
            if (qtd == cap) {
                size_t nova = cap == 0 ? 4 : cap * 2;
                UsoModelo *novo = realloc(usos, nova * sizeof *novo);
                if (novo == NULL) {
                    fprintf(stderr, "Sem memória para somar os tokens.\n");
                    free(usos);
                    return;
                }
                usos = novo;
                cap = nova;
            }
            memset(&usos[qtd], 0, sizeof usos[qtd]);
            strcpy(usos[qtd].modelo, modelo);
            qtd++;
        }
        usos[j].chamadas++;
        usos[j].entrada += valor_campo(e->mensagem, "tokens_entrada=");
        usos[j].cache += valor_campo(e->mensagem, "tokens_cache=");
        usos[j].saida += valor_campo(e->mensagem, "tokens_saida=");
    }

    printf("%-28s %9s %12s %12s %12s\n", "Modelo", "Chamadas", "Entrada", "Em cache", "Saída");
    for (size_t j = 0; j < qtd; j++)
        printf("%-28s %9zu %12ld %12ld %12ld\n", usos[j].modelo, usos[j].chamadas,
               usos[j].entrada, usos[j].cache, usos[j].saida);
    if (qtd == 0) printf("Nenhuma chamada à OpenAI registrada.\n");

    free(usos);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <arquivo.log> [-n NIVEL] [-b TERMO] [-r] [-t]\n", argv[0]);
        return 1;
    }

    const char *nivel = NULL, *termo = NULL;
    int resumo = 0, tokens = 0;
    for (int i = 2; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) nivel = argv[++i];
        else if (strcmp(argv[i], "-b") == 0 && i + 1 < argc) termo = argv[++i];
        else if (strcmp(argv[i], "-r") == 0) resumo = 1;
        else if (strcmp(argv[i], "-t") == 0) tokens = 1;
        else {
            fprintf(stderr, "Opção inválida: %s\n", argv[i]);
            return 1;
        }
    }

    ListaLogs *lista = log_carregar(argv[1]);
    if (lista == NULL) {
        fprintf(stderr, "Não foi possível abrir %s\n", argv[1]);
        return 1;
    }

    if (tokens) {
        imprimir_tokens(lista);
    } else if (resumo) {
        imprimir_resumo(lista, nivel, termo);
    } else {
        for (size_t i = 0; i < lista->quantidade; i++) {
            const EntradaLog *e = &lista->itens[i];
            if (log_corresponde(e, nivel, termo))
                printf("[%s] %-5s %-15s %s\n", e->data_hora, e->nivel, e->evento, e->mensagem);
        }
    }

    log_liberar(lista);
    return 0;
}
