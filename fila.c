#include <stdio.h>
#include "fila.h"
#include <string.h>

bool fila_init(Fila * f){
    if (f == NULL) { 
        printf("\nFila nao existe!\n");
        return false;
    }

    f->tamanho = f->inicio = f->fim = 0;
    return true;
}

bool fila_isfull(Fila *f) {
    if (f == NULL) {
        printf("\nFila nao existe!\n");
        return false;
    }

    return f->tamanho == MAX_CLIENTES_FILA;
}

bool fila_vazia(Fila  *f){
    if (f == NULL) {
        printf("\nFila nao existe, esta nula!\n");
        return false;
    }

    return f->tamanho == 0;
}

bool fila_enqueue(Fila * f, Cliente * c){

    if (f == NULL || c == NULL) {
        printf("\nFila ou cliente sao nulos!\n");
        return false;
    }

    if (fila_isfull(f)) {
        printf("\nFila esta cheia!\n");
        return false;
    }

    int tamanho_nome = 0;

    while (tamanho_nome < MAX_NOME_CLIENTE && tamanho_nome < strlen(c->nome)) {
        tamanho_nome++;
    }

    if (tamanho_nome == 0 || tamanho_nome == MAX_NOME_CLIENTE) {
        printf("\nNome do cliente invalido!\n");
        return false;
    }

    f->clientes[f->fim] = *c;

    f->fim = (f->fim + 1) % MAX_CLIENTES_FILA;
    
    f->tamanho++;
    
    return true;
}

bool fila_dequeue(Fila * f, Cliente * c){
    
    if (f == NULL || c == NULL) {
        printf("\nFila ou cliente sao nulos!\n");
        return false;
    }
    
    if (fila_vazia(f)) {
        printf("\nFila esta vazia!\n");
        return false;
    }

    *c = f->clientes[f->inicio];

    f->inicio = (f->inicio + 1) % MAX_CLIENTES_FILA;

    f->tamanho--;

    return true;
}

bool fila_top(Fila * f, Cliente * c){
    
    if (c == NULL || f == NULL) {
        printf("\nFila ou cliente sao nulos!\n");
        return false;
    }
    
    if (fila_vazia(f)) {
        printf("\nFila esta vazia!\n");
        return false;
    }

    *c = f->clientes[f->inicio];

    return true;
}

int fila_tamanho(Fila * f){

    if (f == NULL) {
        printf("\nFila nao existe!\n");
        return -1;
    }

    return f->tamanho;
}

void imprimir_fila (Fila *f){

    if (f == NULL) {
        printf("\nFila nao existe!\n");
        return;
    }

    int i = f->inicio, j;

    if (fila_vazia(f)) {
        printf("\nFila vazia\n");
        return;
    }

    for(j = 0; j < f->tamanho; j++){
        if (j == f->tamanho - 1)
            printf("[%s]", f->clientes[i].nome);
        else {
            printf("[%s] -> ", f->clientes[i].nome);
        }

        i = (i + 1) % MAX_CLIENTES_FILA;
    }

    printf("\n");

}
