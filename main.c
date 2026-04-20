/*
  Huffman Coding (Codificação de Huffman) - implementação completa em C

  Requisitos atendidos:
  - Usa struct para nós da árvore
  - Fila de prioridade (min-heap) implementada manualmente
  - Lê string de entrada, calcula frequências, constrói árvore
  - Gera códigos binários, exibe frequências e códigos
  - Compacta a string e (opcional) descompacta para validar

  Exemplo sugerido de entrada:
    Eerie eyes seen near lake.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "codigo.h"

typedef struct HuffNode {
    unsigned char ch;          /* caractere (válido apenas em folhas) */
    unsigned long freq;        /* frequência */
    struct HuffNode *left;     /* filho esquerdo */
    struct HuffNode *right;    /* filho direito */
} HuffNode;

typedef struct {
    HuffNode **data;
    size_t size;
    size_t capacity;
} MinHeap;

static void *xmalloc(size_t n) {
    void *p = malloc(n);
    if (!p) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        exit(1);
    }
    return p;
}

static void *xrealloc(void *ptr, size_t n) {
    void *p = realloc(ptr, n);
    if (!p) {
        fprintf(stderr, "Erro: memoria insuficiente.\n");
        exit(1);
    }
    return p;
}

static HuffNode *node_new(unsigned char ch, unsigned long freq, HuffNode *left, HuffNode *right) {
    HuffNode *n = (HuffNode *)xmalloc(sizeof(*n));
    n->ch = ch;
    n->freq = freq;
    n->left = left;
    n->right = right;
    return n;
}

static int node_is_leaf(const HuffNode *n) {
    return n && !n->left && !n->right;
}

static void heap_init(MinHeap *h, size_t capacity) {
    h->size = 0;
    h->capacity = capacity ? capacity : 16;
    h->data = (HuffNode **)xmalloc(h->capacity * sizeof(h->data[0]));
}

static void heap_free(MinHeap *h) {
    free(h->data);
    h->data = NULL;
    h->size = 0;
    h->capacity = 0;
}

static void heap_swap(HuffNode **a, HuffNode **b) {
    HuffNode *t = *a;
    *a = *b;
    *b = t;
}

static int heap_less(const HuffNode *a, const HuffNode *b) {
    if (a->freq != b->freq) return a->freq < b->freq;
    /* Desempate estável: folhas antes de internos; e por caractere */
    if (node_is_leaf(a) != node_is_leaf(b)) return node_is_leaf(a) > node_is_leaf(b);
    return a->ch < b->ch;
}

static void heap_sift_up(MinHeap *h, size_t idx) {
    while (idx > 0) {
        size_t parent = (idx - 1) / 2;
        if (!heap_less(h->data[idx], h->data[parent])) break;
        heap_swap(&h->data[idx], &h->data[parent]);
        idx = parent;
    }
}

static void heap_sift_down(MinHeap *h, size_t idx) {
    for (;;) {
        size_t left = 2 * idx + 1;
        size_t right = 2 * idx + 2;
        size_t smallest = idx;

        if (left < h->size && heap_less(h->data[left], h->data[smallest])) smallest = left;
        if (right < h->size && heap_less(h->data[right], h->data[smallest])) smallest = right;
        if (smallest == idx) break;

        heap_swap(&h->data[idx], &h->data[smallest]);
        idx = smallest;
    }
}

static void heap_push(MinHeap *h, HuffNode *n) {
    if (h->size == h->capacity) {
        h->capacity *= 2;
        h->data = (HuffNode **)xrealloc(h->data, h->capacity * sizeof(h->data[0]));
    }
    h->data[h->size] = n;
    heap_sift_up(h, h->size);
    h->size++;
}

static HuffNode *heap_pop(MinHeap *h) {
    if (h->size == 0) return NULL;
    HuffNode *min = h->data[0];
    h->size--;
    if (h->size > 0) {
        h->data[0] = h->data[h->size];
        heap_sift_down(h, 0);
    }
    return min;
}

static void tree_free(HuffNode *root) {
    if (!root) return;
    tree_free(root->left);
    tree_free(root->right);
    free(root);
}

static const char *char_label(unsigned char c, char buf[16]) {
    if (c == ' ') return "' '";
    if (c == '\t') return "'\\t'";
    if (c == '\n') return "'\\n'";
    if (c == '\r') return "'\\r'";
    if (isprint((int)c)) {
        snprintf(buf, 16, "'%c'", c);
        return buf;
    }
    snprintf(buf, 16, "'\\x%02X'", (unsigned)c);
    return buf;
}

static HuffNode *build_huffman_tree(const unsigned long freq[256]) {
    MinHeap h;
    heap_init(&h, 64);

    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            heap_push(&h, node_new((unsigned char)i, freq[i], NULL, NULL));
        }
    }

    if (h.size == 0) {
        heap_free(&h);
        return NULL;
    }

    /* Caso especial: só 1 símbolo -> cria um pai para garantir código de 1 bit */
    if (h.size == 1) {
        HuffNode *only = heap_pop(&h);
        HuffNode *parent = node_new(0, only->freq, only, NULL);
        heap_free(&h);
        return parent;
    }

    while (h.size > 1) {
        HuffNode *a = heap_pop(&h);
        HuffNode *b = heap_pop(&h);
        HuffNode *parent = node_new(0, a->freq + b->freq, a, b);
        heap_push(&h, parent);
    }

    HuffNode *root = heap_pop(&h);
    heap_free(&h);
    return root;
}

static void assign_codes_dfs(
    const HuffNode *node,
    char *path,
    size_t depth,
    char *codes[256]
) {
    if (!node) return;

    if (node_is_leaf(node)) {
        if (depth == 0) {
            /* árvore degenerada (1 símbolo) */
            path[0] = '0';
            path[1] = '\0';
        } else {
            path[depth] = '\0';
        }

        size_t len = strlen(path);
        codes[node->ch] = (char *)xmalloc(len + 1);
        memcpy(codes[node->ch], path, len + 1);
        return;
    }

    if (node->left) {
        path[depth] = '0';
        assign_codes_dfs(node->left, path, depth + 1, codes);
    }
    if (node->right) {
        path[depth] = '1';
        assign_codes_dfs(node->right, path, depth + 1, codes);
    }
}

static void free_codes(char *codes[256]) {
    for (int i = 0; i < 256; i++) {
        free(codes[i]);
        codes[i] = NULL;
    }
}

/*
 * Compacta o texto usando os códigos Huffman (strings '0'/'1') e grava os bits
 * na struct Codigo (vetor de bytes + tamanho em bits), via adiciona_bit.
 */
static int compress_to_codigo(const unsigned char *input, char *codes[256], Codigo *out)
{
    if (!novo_codigo(out))
        return 0;

    for (size_t i = 0; input[i] != '\0'; i++) {
        const char *code = codes[input[i]];
        if (!code)
            continue;
        for (size_t j = 0; code[j] != '\0'; j++) {
            U8 bit = (code[j] == '1') ? (U8)1 : (U8)0;
            if (!adiciona_bit(out, bit)) {
                free_codigo(out);
                return 0;
            }
        }
    }
    return 1;
}

/*
 * Reverso da compactação: percorre os bits armazenados no Codigo (via pega_bit)
 * e desce na árvore de Huffman até cada folha, reconstruindo o texto original.
 */
static char *decompress_from_codigo(const Codigo *c, const HuffNode *root) {
    if (!root || !c || c->byte == NULL) {
        char *out = (char *)xmalloc(1);
        out[0] = '\0';
        return out;
    }
    if (c->tamanho == 0) {
        char *out = (char *)xmalloc(1);
        out[0] = '\0';
        return out;
    }

    size_t cap = (size_t)c->tamanho + 1;
    char *out = (char *)xmalloc(cap);
    size_t out_len = 0;

    const HuffNode *cur = root;
    for (U64 i = 0; i < c->tamanho; i++) {
        U8 bit;
        if (!pega_bit(*c, i, &bit))
            break;

        if (bit == 0)
            cur = cur->left ? cur->left : cur;
        else
            cur = cur->right ? cur->right : cur;

        if (node_is_leaf(cur)) {
            if (out_len + 1 >= cap) {
                cap *= 2;
                out = (char *)xrealloc(out, cap);
            }
            out[out_len++] = (char)cur->ch;
            cur = root;
        }
    }

    out[out_len] = '\0';
    return out;
}

static void print_frequency_table(const unsigned long freq[256]) {
    printf("=== Tabela de frequencias ===\n");
    printf("%-10s | %-10s\n", "Caractere", "Frequencia");
    printf("-----------+-----------\n");
    for (int i = 0; i < 256; i++) {
        if (freq[i] == 0) continue;
        char tmp[16];
        printf("%-10s | %-10lu\n", char_label((unsigned char)i, tmp), freq[i]);
    }
    printf("\n");
}

static void print_codes(char *codes[256], const unsigned long freq[256]) {
    printf("=== Codigos de Huffman ===\n");
    printf("%-10s | %-10s | %s\n", "Caractere", "Freq", "Codigo");
    printf("-----------+------------+-----------------\n");
    for (int i = 0; i < 256; i++) {
        if (freq[i] == 0) continue;
        char tmp[16];
        printf("%-10s | %-10lu | %s\n", char_label((unsigned char)i, tmp), freq[i], codes[i] ? codes[i] : "");
    }
    printf("\n");
}

int main(void) {
    char input_buf[4096];
    const char *example = "Eerie eyes seen near lake.";

    printf("Digite uma string (ENTER para usar o exemplo):\n> ");
    if (!fgets(input_buf, (int)sizeof(input_buf), stdin)) {
        fprintf(stderr, "Erro ao ler entrada.\n");
        return 1;
    }

    /* remove newline */
    size_t n = strlen(input_buf);
    while (n > 0 && (input_buf[n - 1] == '\n' || input_buf[n - 1] == '\r')) {
        input_buf[n - 1] = '\0';
        n--;
    }

    if (input_buf[0] == '\0') {
        strncpy(input_buf, example, sizeof(input_buf) - 1);
        input_buf[sizeof(input_buf) - 1] = '\0';
    }

    unsigned long freq[256] = {0};
    for (size_t i = 0; input_buf[i] != '\0'; i++) {
        freq[(unsigned char)input_buf[i]]++;
    }

    printf("\nTexto de entrada:\n%s\n\n", input_buf);

    print_frequency_table(freq);

    HuffNode *root = build_huffman_tree(freq);
    if (!root) {
        fprintf(stderr, "Nada para codificar (entrada vazia).\n");
        return 1;
    }

    char *codes[256] = {0};
    char path[512];
    assign_codes_dfs(root, path, 0, codes);

    print_codes(codes, freq);

    Codigo compacto;
    if (!compress_to_codigo((const unsigned char *)input_buf, codes, &compacto)) {
        fprintf(stderr, "Erro ao compactar (Codigo).\n");
        free_codes(codes);
        tree_free(root);
        return 1;
    }

    char *bits = toString(compacto);
    if (!bits) {
        fprintf(stderr, "Erro ao converter Codigo para string de bits.\n");
        free_codigo(&compacto);
        free_codes(codes);
        tree_free(root);
        return 1;
    }

    printf("=== Texto compactado (bits) ===\n%s\n\n", bits);
    printf("(tamanho em bits: %llu)\n\n", (unsigned long long)compacto.tamanho);

    /* Decodificação direta do binário (struct Codigo + pega_bit) */
    char *decoded = decompress_from_codigo(&compacto, root);
    printf("=== Texto recuperado a partir do codigo binario (Codigo) ===\n%s\n\n", decoded);

    if (strcmp(decoded, input_buf) == 0) {
        printf("Validacao: OK (descompactado == original)\n\n");
    } else {
        printf("Validacao: FALHOU (descompactado != original)\n\n");
    }


    free(decoded);
    free(bits);
    free_codigo(&compacto);
    free_codes(codes);
    tree_free(root);
    return 0;
}

