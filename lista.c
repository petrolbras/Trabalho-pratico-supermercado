#include "lista.h"
#include <stdio.h>
#include <string.h>

bool est_init(estoque *l) {
    if (l == NULL) {
        printf("\nLista nao existe!\n");
        return false;
    }

    l->tamanho = 0;

    return true;
}

bool est_cheio(estoque *l) { 
    if (l == NULL) {
        printf("\nLista nao existe!\n");
        return false;
    }
    
    return l->tamanho >= MAX_ARMAZEM; 
}

bool est_remover(estoque *l, int posicao, produto *val) {

    if (l == NULL || val == NULL) {
        printf("\nLista ou produto sao nulos!\n");
        return false;
    }

    if (l->tamanho == 0 || posicao < 0 || posicao >= l->tamanho) {
        printf("\nNao foi possivel remover o seu produto, lista vazia ou posicao invalida (Menor que 0 ou maior ou igual ao tamanho da lista)!\n");
        return false;
    }

    (*val) = l->armazem[posicao];

    int i;

    for (i = posicao; i < l->tamanho - 1; i++) {
        l->armazem[i] = l->armazem[i + 1];
    }

    printf("\no produto: '%s' foi removido\n", val->nome);

    l->tamanho--;

    return true;
}

bool est_insert(estoque *l, produto val, int posicao) {

    if (l == NULL || l->tamanho < 0 || l->tamanho > MAX_ARMAZEM || l->tamanho == MAX_ARMAZEM ) {
        printf("\nFila nula ou tamanho inválido!\n");
        return false;
    }

    if (posicao < 0 || posicao > l->tamanho || val.id < 0 || val.quantidade <= 0 || val.quantidade > MAX_QUANTIDADE_PRODUTO_ARMAZEM || val.nome[0] == '\0') {
        printf("\nProduto ou posicao invalida!\n");

        return false;
    }

    // verifica se o nome do produto tem \0 no final

    int tamanho_nome = 0;

    while (tamanho_nome < MAX_NOME_CLIENTE &&
        val.nome[tamanho_nome] != '\0') {
        tamanho_nome++;
    }

    if (tamanho_nome == 0 || tamanho_nome == MAX_NOME_CLIENTE) {
        printf("\nNome do produto invalido!\n");
        return false;
    }

    int i;

    for (i = 0; i < l->tamanho; i++) {
        if (l->armazem[i].id == val.id) {
            printf("\nNao foi possivel inserir o produto '%s', id ja existe na lista!\n", val.nome);
            return false;
        }
    }

    for (i = l->tamanho - 1; i >= posicao; i--) {
        l->armazem[i + 1] = l->armazem[i];
    }

    l->armazem[posicao] = val;

    l->tamanho++;

    return true;
}

bool est_buscar(estoque *l, int id) {
    if (id < 0) {
        printf("\nId invalido!\n");
        return false;
    }

    if (l == NULL) {
        printf("\nLista nao existe!\n");
        return false;
    }

    int i;
    
    for (i = 0; i < l->tamanho; i++) {
        if (l->armazem[i].id == id) {
            printf("\nO produto '%s' foi encontrado na posicao: %d\n",
                   l->armazem[i].nome, i);
            return true;
        }
    }

    return false;
}

bool est_atualizar_quantidade(estoque *l, int id, int quantidade) {

    if (l == NULL) {
        printf("\nLista nao existe!\n");
        return false;
    }

    if (id < 0 || quantidade > MAX_QUANTIDADE_PRODUTO_ARMAZEM || quantidade <= 0) {
        printf("\nNao foi possivel atualizar a quantidade do produto, id invalido ou quantidade invalida (Maior que %d ou menor que 0)!\n", MAX_QUANTIDADE_PRODUTO_ARMAZEM);
        return false;
    }

    int i;

    for (i = 0; i < l->tamanho; i++) {
        if (l->armazem[i].id == id) {

            l->armazem[i].quantidade = quantidade;

            printf("\nQuantidade atualizada do produto: '%s' para %d\n",
                   l->armazem[i].nome, quantidade);

            return true;
        }
    }

    return false;
}

void imprimir_lista(estoque *l) {

    if (l == NULL) {
        printf("\nLista nao existe!\n");
        return;
    }

    int i;

    for (i = 0; i < l->tamanho; i++) {
        printf(" [%s: %d] ->", l->armazem[i].nome, l->armazem[i].quantidade);
    }

    if (l->tamanho == 0) {
        printf("- Estoque vazio!\n");
    } else {
        printf(" FIM\n");
    }
}
