#include "pilha.h"
#include "lista.h"
#include <stdio.h>
#include <string.h>

bool adicionar_devolucao(estoque *e, produto *p) {
    if (e == NULL || p == NULL) { 
        printf("\nA lista ou o produto sao nulos!\n");
        return false;
    }

    int tamanho_nome = 0;

    while (tamanho_nome < strlen(p->nome) && tamanho_nome < MAX_NOME_CLIENTE) {
        tamanho_nome++;
    }

    if (tamanho_nome == 0 || tamanho_nome == MAX_NOME_CLIENTE) {
        printf("\nNome do produto invalido!\n");
        return false;
    }
    
    if (e->tamanho < 0 || e->tamanho > MAX_ARMAZEM || p->quantidade <= 0 || p->quantidade > MAX_QUANTIDADE_PRODUTO_ARMAZEM || p->id < 0 || p->nome[0] == '\0') {
        printf("\nNao foi possivel adicionar o produto '%s' ao estoque, houve algum erro!\n", p->nome);
        return false;
    }

    int i;

    for (i = 0; i < e->tamanho; i++) {
        if (e->armazem[i].id == p->id) {
            int quantidade_atual = e->armazem[i].quantidade;

            if (quantidade_atual < 0 || quantidade_atual > MAX_QUANTIDADE_PRODUTO_ARMAZEM || p->quantidade > MAX_QUANTIDADE_PRODUTO_ARMAZEM - quantidade_atual) {
                printf("\nNao foi possivel adicionar o produto '%s' ao estoque, quantidade invalida!\n", p->nome);
                return false;
            }

            e->armazem[i].quantidade += p->quantidade;
            return true;
        }
    }

    return est_insert(e, *p, e->tamanho);
}

int pilha_tamanho(devolucoes *a) { 
    if (a == NULL) {
        printf("\nA pilha nao existe!\n");
        return -1;
    }

    return a->top + 1; 
}

bool pilha_init(devolucoes *a) {
    if (a == NULL) {
        printf("\nA pilha nao existe!\n");
        return false;
    }

    a->top = -1;

    return true;
}

bool pilha_vazio(devolucoes *a) { 
    if (a == NULL) {
        printf("\nA pilha nao existe!\n");
        return false;
    }

    return a->top == -1; 
}

bool pilha_cheia(devolucoes *a) { 
    if (a == NULL) {
        printf("\nA pilha nao existe!\n");
        return false;
    }

    return a->top == MAX_DEVOLUCOES - 1; 
}

bool pilha_topo(devolucoes *a, produto *p) {
    if (a == NULL || p == NULL) {
        printf("\nA pilha ou o produto sao nulos!\n");
        return false;
    }

    if (a->top < -1 || a->top >= MAX_DEVOLUCOES) {
        printf("\nA pilha possui tamanho invalido!\n");
        return false;
    }

    if (pilha_vazio(a)) {
        printf("\nA pilha esta vazia!");
        return false;
    }

    *p = a->dados[a->top];

    return true;
}

bool pilha_push(devolucoes *a, produto *p) {
    if (a == NULL || p == NULL) {
        printf("\nA pilha ou o produto sao nulos!\n");
        return false;
    }

    if (pilha_cheia(a)) {
        printf("\nA pilha ja esta cheia");
        return false;
    }

    int tamanho_nome = 0;

    while (tamanho_nome < strlen(p->nome) && tamanho_nome < MAX_NOME_CLIENTE) {
        tamanho_nome++;
    }

    if (tamanho_nome == 0 || tamanho_nome == MAX_NOME_CLIENTE) {
        printf("\nNome do produto invalido!\n");
        return false;
    }

    if (p->quantidade > MAX_QUANTIDADE_PRODUTO_ARMAZEM ||p->quantidade <= 0 || p->id < 0 || p->nome[0] == '\0' || a->top < -1 || a->top >= MAX_DEVOLUCOES) {
        printf("\nnao foi possivel adicionar o produto '%s' a pilha, houve algum erro!\n", p->nome);
        return false;
    }

    a->dados[++a->top] = *p;

    printf("\nvoce adicionou: %s!\n", p->nome);

    return true;
}

bool pilha_pop(devolucoes *a, produto *p) {
    if (a == NULL || p == NULL) {
        printf("\nA pilha ou o produto sao nulos!\n");
        return false;
    }

    if (a->top < -1 || a->top >= MAX_DEVOLUCOES) {
        printf("\nA pilha possui tamanho invalido!\n");
        return false;
    }

    if (pilha_vazio(a)) {
        printf("\nA pilha esta vazia\n");
        return false;
    }

    *p = a->dados[a->top];

    printf("\nvoce removeu: %s!\n", p->nome);

    a->top--;

    return true;
}

bool atualizar_estoque(devolucoes *a, estoque *l) {
    if (a == NULL || l == NULL) {
        printf("\nA pilha ou a lista sao nulos!\n");
        return false;
    }

    if (l->tamanho < 0 || l->tamanho > MAX_ARMAZEM || a->top < -1 || a->top >= MAX_DEVOLUCOES) {
        printf("\nO estoque ou a pilha possuem tamanho invalido!\n");
        return false;
    }

    if (a->top == -1) {

        // é uma operação bem sucedida pois não há devoluções a serem transferidas para o estoque, então tem nada pra fazer.

        printf("\nNao ha devolucoes a serem transferidas para o estoque!\n");
        return true;
    }

    estoque estoque_atualizado = *l;

    int i;

    for (i = a->top; i >= 0; i--) {
        if (!adicionar_devolucao(&estoque_atualizado, &a->dados[i])) {
            printf("\nNao foi possivel transferir todas as devolucoes para o estoque!\n");
            return false;
        }
    }

    *l = estoque_atualizado;
    a->top = -1;

    return true;
}

void imprimir_pilha(devolucoes *a) {
    if (a == NULL) {
        printf("\nA pilha nao existe!\n");
        return;
    }

    if (a->top < -1 || a->top >= MAX_DEVOLUCOES) {
        printf("\nIndice do topo da pilha invalido!\n");
        return;
    }

    int i;

    for (i = 0; i <= a->top; i++) {
        printf(" [%s: %d] ->", a->dados[i].nome, a->dados[i].quantidade);
    }

    if (a->top + 1 == 0) {
        printf("- Pilha vazia!\n");
    } else {
        printf(" COMECO\n");
    }
}