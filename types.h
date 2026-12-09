#ifndef TYPES_H
#define TYPES_H

// variáveis fila

#define MAX_PRODUTOS_CLIENTES 10
#define MAX_CLIENTES_FILA 5

// variáveis estoque

#define MAX_NOME_CLIENTE 30
#define MAX_ARMAZEM 30
#define MAX_QUANTIDADE_PRODUTO_ARMAZEM 99

// variáveis devoluções

#define MAX_DEVOLUCOES 30

// variáveis mercado

#define MAX_CAIXAS 15
#define MAX_AUX (MAX_CLIENTES_FILA * MAX_CAIXAS)

typedef struct {
    int quantidade;
    int id;
    char nome[MAX_NOME_CLIENTE];
} produto;

typedef struct {
    char nome[MAX_NOME_CLIENTE];
    produto produtos[MAX_PRODUTOS_CLIENTES];
    int quantidade_produtos;
} Cliente;

typedef struct {
    produto armazem[MAX_ARMAZEM];
    int tamanho;
} estoque;

typedef struct {
    produto dados[MAX_DEVOLUCOES];
    int top;
} devolucoes;

typedef struct {
    Cliente clientes[MAX_CLIENTES_FILA];
    int inicio;
    int fim;
    int tamanho;
} Fila;

typedef struct {
    bool aberto;
    bool atendendo;
    Cliente atual;
    Fila fila;
    int id;
} Caixa;

typedef struct {
    Caixa caixas[MAX_CAIXAS];
} mercado;

#endif