#ifndef FILA_H
#define FILA_H

#include <stdbool.h>
#include "types.h"

bool fila_init(Fila *f);

bool fila_isfull(Fila *f);

bool fila_vazia(Fila *f);

bool fila_enqueue(Fila *f, Cliente *c);

bool fila_dequeue(Fila *f, Cliente *c);

bool fila_top(Fila *f, Cliente *c);

int fila_tamanho(Fila *f);

void imprimir_fila (Fila *f);

#endif