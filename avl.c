#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* capacidade inicial da lista de exclusão */
#define INITIAL_CAP 50
/* macro para pegar o maior de dois valores */
#define MAX(a,b) ((a)>(b)?(a):(b))

/* estrutura pra guardar uma palavra e sua contagem */
typedef struct {
    char* word;
    int count;
} Item;

/* estrutura de nó da árvore avl */
typedef struct AvlNode {
    Item item;
    int height;
    struct AvlNode *left, *right;
} AvlNode;

/* estrutura da lista de exclusão pras stopwords */
typedef struct {
    char** words;
    int size, capacity;
} ExclusionList;

/* funções utilitárias de string */

/* converte uma palavra pra minúsculas e tira caracteres não alfabéticos */
void normalize_word(char* str) {
    int i = 0, j = 0;
    for (; str[i]; i++) {
        if (isalpha((unsigned char)str[i])) {
            str[j++] = tolower((unsigned char)str[i]);
        }
    }
    str[j] = '\0';
}

/* lista de exclusão (busca binária) */

/* inicializa uma nova lista de exclusão */
ExclusionList* create_exclusion_list() {
    ExclusionList* l = malloc(sizeof(ExclusionList));
    l->capacity = INITIAL_CAP;
    l->size = 0;
    l->words = malloc(l->capacity * sizeof(char*));
    return l;
}

/* função de comparação pro qsort */
int compare_strings(const void* a, const void* b) {
    return strcmp(*(const char**)a, *(const char**)b);
}

/* adiciona uma palavra à lista de exclusão e normaliza ela */
void add_exclusion(ExclusionList* l, const char* word) {
    if (l->size >= l->capacity) {
        l->capacity *= 2;
        l->words = realloc(l->words, l->capacity * sizeof(char*));
    }
    l->words[l->size] = strdup(word);
    normalize_word(l->words[l->size++]);
}

/* ordena a lista de exclusão pra permitir busca binária */
void sort_exclusion_list(ExclusionList* l) {
    qsort(l->words, l->size, sizeof(char*), compare_strings);
}

/* verifica se uma palavra está na lista de exclusão usando busca binária */
int is_excluded(ExclusionList* l, const char* word) {
    int left = 0, right = l->size - 1;
    while (left <= right) {
        int mid = (left + right) / 2;
        int res = strcmp(word, l->words[mid]);
        if (res == 0) return 1;
        if (res > 0) left = mid + 1;
        else right = mid - 1;
    }
    return 0;
}

/* libera toda a memória ligada à lista de exclusão */
void free_exclusion_list(ExclusionList* l) {
    for (int i = 0; i < l->size; i++) {
        free(l->words[i]);
    }
    free(l->words);
    free(l);
}

/* funções da árvore avl */

/* retorna a altura de um nó */
int get_height(AvlNode* n) {
    return n ? n->height : 0;
}

/* calcula o fator de balanceamento de um nó */
int get_balance_factor(AvlNode* n) {
    return n ? get_height(n->left) - get_height(n->right) : 0;
}

/* cria um novo nó avl */
AvlNode* create_avl_node(const char* word) {
    AvlNode* n = malloc(sizeof(AvlNode));
    n->item.word = strdup(word);
    n->item.count = 1;
    n->height = 1;
    n->left = n->right = NULL;
    return n;
}

/* faz uma rotação à direita */
AvlNode* rotate_right(AvlNode* y) {
    AvlNode* x = y->left;
    y->left = x->right;
    x->right = y;
    y->height = 1 + MAX(get_height(y->left), get_height(y->right));
    x->height = 1 + MAX(get_height(x->left), get_height(x->right));
    return x;
}

/* faz uma rotação à esquerda */
AvlNode* rotate_left(AvlNode* x) {
    AvlNode* y = x->right;
    x->right = y->left;
    y->left = x;
    x->height = 1 + MAX(get_height(x->left), get_height(x->right));
    y->height = 1 + MAX(get_height(y->left), get_height(y->right));
    return y;
}

/* insere uma palavra na árvore avl ou aumenta sua contagem se ela já existir */
AvlNode* insert_avl(AvlNode* node, const char* word) {
    if (!node) return create_avl_node(word);

    int cmp = strcmp(word, node->item.word);
    if (cmp < 0) {
        node->left = insert_avl(node->left, word);
    } else if (cmp > 0) {
        node->right = insert_avl(node->right, word);
    } else {
        node->item.count++;
        return node;
    }

    node->height = 1 + MAX(get_height(node->left), get_height(node->right));
    int bf = get_balance_factor(node);

    /* caso esquerda-esquerda */
    if (bf > 1 && strcmp(word, node->left->item.word) < 0) {
        return rotate_right(node);
    }
    /* caso direita-direita */
    if (bf < -1 && strcmp(word, node->right->item.word) > 0) {
        return rotate_left(node);
    }
    /* caso esquerda-direita */
    if (bf > 1 && strcmp(word, node->left->item.word) > 0) {
        node->left = rotate_left(node->left);
        return rotate_right(node);
    }
    /* caso direita-esquerda */
    if (bf < -1 && strcmp(word, node->right->item.word) < 0) {
        node->right = rotate_right(node->right);
        return rotate_left(node);
    }
    return node;
}

/* procura uma palavra na árvore avl */
AvlNode* search_avl(AvlNode* root, const char* word) {
    if (!root) return NULL;
    int cmp = strcmp(word, root->item.word);
    if (cmp == 0) return root;
    return search_avl(cmp < 0 ? root->left : root->right, word);
}

/* libera toda a memória ligada à árvore avl */
void free_avl(AvlNode* root) {
    if (!root) return;
    free_avl(root->left);
    free_avl(root->right);
    free(root->item.word);
    free(root);
}

/* funções de processamento de arquivo */

/* lê um arquivo palavra por palavra, normaliza elas e armazena na árvore avl se não estiverem excluídas */
int process_file(const char* filename, ExclusionList* exc_list, AvlNode** avl_root) {
    FILE* file = fopen(filename, "r");
    char buffer[256];

    if (!file) {
        printf("erro ao abrir o arquivo: %s\n", filename);
        return 1;
    }

    while (fscanf(file, "%255s", buffer) == 1) {
        normalize_word(buffer);
        if (*buffer && !is_excluded(exc_list, buffer)) {
            *avl_root = insert_avl(*avl_root, buffer);
        }
    }
    fclose(file);
    return 0;
}

/* lógica principal do app (versão avl) */
int main() {
    ExclusionList* exc_list = create_exclusion_list();
    AvlNode* avl_root = NULL;
    int file_count, choice;
    char filename[100], search_term[256];

    /* define stopwords comuns do português pra excluir da contagem */
    const char* stopwords[] = {"o","a","os","as","de","do","da","em","um","uma","que","e","é"};
    for (int i = 0; i < (int)(sizeof(stopwords)/sizeof(stopwords[0])); i++) {
        add_exclusion(exc_list, stopwords[i]);
    }
    sort_exclusion_list(exc_list);

    printf("=== sistema de busca de ocorrências (versão AVL) ===\n");
    printf("quantos arquivos txt você quer ler? ");
    if (scanf("%d", &file_count) != 1) return 1;

    for (int i = 0; i < file_count; i++) {
        printf("nome do arquivo %d > ", i + 1);
        scanf("%s", filename);
        if (process_file(filename, exc_list, &avl_root)) {
           exit(EXIT_FAILURE);
        }
    }

    /* menu interativo de busca */
    do {
        printf("\n--- menu de busca (AVL) ---\n1 - buscar na árvore avl\n2 - sair\n> ");
        if (scanf("%d", &choice) != 1) break;
        if (choice != 1) continue;

        printf("digite a palavra pra buscar: ");
        scanf("%s", search_term);
        normalize_word(search_term);

        if (is_excluded(exc_list, search_term)) {
            printf("a palavra '%s' foi ignorada (ela tá na lista de exclusão).\n", search_term);
        } else {
            AvlNode* res = search_avl(avl_root, search_term);
            printf("[avl] ocorrências de '%s': %d\n", search_term, res ? res->item.count : 0);
        }
    } while (choice != 2);

    /* limpeza de memória */
    free_exclusion_list(exc_list);
    free_avl(avl_root);
    return 0;
}
