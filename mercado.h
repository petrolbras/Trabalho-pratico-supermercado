#ifndef CAIXA_H
#define CAIXA_H

#include "fila.h"
#include "types.h"

bool mercado_init(mercado *m);

bool fechar_caixa(Caixa *c);

bool abrir_caixa(Caixa *c);

bool atender_caixa(Caixa *c);

bool caixa_fechado(Caixa *c);

bool caixa_tem_clientes(Caixa *c);

bool redistribuicao_gulosa_caixas(mercado *m);

bool finalizar_atendimento(Caixa *c);

#endif