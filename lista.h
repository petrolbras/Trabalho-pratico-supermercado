#ifndef LISTA_H
#define LISTA_H

#include <stdbool.h>
#include "types.h"

bool est_init(estoque *l);

bool est_cheio(estoque *l);

bool est_remover(estoque *l, int posicao, produto *val);

bool est_insert(estoque *l, produto val, int posicao);

bool est_buscar(estoque *l, int id);

bool est_atualizar_quantidade(estoque *l, int id, int quantidade);

void imprimir_lista(estoque *l);

#endif