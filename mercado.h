#ifndef CAIXA_H
#define CAIXA_H

#include "fila.h"
#include <stdbool.h>

#define MAX_CAIXAS 10
#define MAX_AUX (MAX_CLIENTES_FILA * MAX_CAIXAS)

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

bool mercado_init(mercado *m);

bool fechar_caixa(Caixa *c);

bool abrir_caixa(Caixa *c);

bool atender_caixa(Caixa *c);

bool caixa_fechado(Caixa *c);

bool caixa_tem_clientes(Caixa *c);

bool redistribuicao_gulosa_caixas(mercado *m);

bool finalizar_atendimento(Caixa *c);

#endif