#include <stdio.h>
#include <stdbool.h>

#include "mercado.h"
#include "fila.h"

bool mercado_init(mercado *m) {

    if (m == NULL) {
        printf("\nMercado nao existe!\n");
        return false;
    }

    int i, j;

    // inicializa deixando cada caixa fechado, com o nome do cliente atual vazio, a fila inicializada e o id do caixa correto

    for (i = 0; i < MAX_CAIXAS; i++) {

        m->caixas[i].atendendo = false;
        m->caixas[i].aberto = false;
        m->caixas[i].atual = (Cliente) {0};
        m->caixas[i].id = i + 1;
    
        fila_init(&m->caixas[i].fila);
    }

    // zera os clientes e inicializa o vetor de clientes

    for (i = 0; i < MAX_CAIXAS; i++) {
        for (j = 0; j < MAX_CLIENTES_FILA; j++) {
            m->caixas[i].fila.clientes[j] = (Cliente){0};
        }
    }

    printf("\nMercado inicializado com sucesso!\n");

    return true;
}

bool fechar_caixa(Caixa *c) {
    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    if (!c->aberto) {
        printf("\no caixa ja esta fechado!\n");
        return false;
    }

    if (c->atendendo) {
        printf("\nnao e possivel fechar o caixa durante um atendimento!\n");
        return false;
    }

    c->aberto = false;
    return true;
}

bool abrir_caixa(Caixa *c) {

    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    if (!c->aberto) {
        c->aberto = true;
        return true;
    }

    return false;
}

bool caixa_fechado(Caixa *c) {

    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    return !c->aberto;
}

bool caixa_tem_clientes(Caixa *c) {

    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    return c->fila.tamanho > 0;
}

bool atender_caixa(Caixa *c) {

    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    if (!c->aberto || c->atendendo) {
        printf("\nNao e possivel atender o caixa, ele esta fechado ou ja esta atendendo!\n");
        return false;
    }

    // atende o cliente, removendo-o da fila e salvando c->atual graças a atribuicao de fila_dequeue

    if (!fila_dequeue(&c->fila, &c->atual)) {
        printf("\nNao ha clientes na fila para atender!\n");
        return false;
    }

    c->atendendo = true;

    return true;
}

bool finalizar_atendimento(Caixa *c) {

    if (c == NULL) {
        printf("\nCaixa nao existe!\n");
        return false;
    }

    if (!c->atendendo) {
        printf("\nNao ha atendimento em andamento para finalizar!\n");
        return false;
    }

    c->atual = (Cliente){0};
    c->atendendo = false;

    return true;
}

bool redistribuicao_gulosa_caixas(mercado *c) {

    if (c == NULL) {
        printf("\nMercado nao existe!\n");
        return false;
    }

    int i;
    int vagas_disponiveis = 0;
    int clientes_mover = 0;

    // aqui é feito uma checagem pra saber quantos clientes precisam sair dos caixas fechados, e quantas vagas livres existem nos caixas que estao abertos.

    for (i = 0; i < MAX_CAIXAS; i++) {
        if (caixa_fechado(&c->caixas[i])) {
            clientes_mover += fila_tamanho(&c->caixas[i].fila);
        } else {
            vagas_disponiveis += (MAX_CLIENTES_FILA - fila_tamanho(&c->caixas[i].fila));
        }
    }

    if (clientes_mover == 0) {
        printf("\nNao ha clientes para redistribuir!\n");
        return true;
    }

    if (clientes_mover > vagas_disponiveis || clientes_mover > MAX_AUX) {
        printf("\nNao ha clientes para redistribuir ou nao ha vagas disponiveis nos caixas atuais!\n");
        return false;
    }

    Cliente aux[MAX_AUX];
    int qntd_aux = 0;

    // traz os clientes do caixa caso ele esteja fechado e se tiver clientes, claro. E coloca eles num vetor auxiliar aux através da dequeue, que descobre quem foi tirado da fila na ordem.

    for (i = 0; i < MAX_CAIXAS; i++) {
        if (caixa_tem_clientes(&c->caixas[i]) && caixa_fechado(&c->caixas[i])) {
            while (!fila_vazia(&c->caixas[i].fila)) {
                if (qntd_aux >= MAX_AUX) {
                    printf("\nNao ha mais espaco no vetor auxiliar!\n");
                    return false;
                }

                if (!(fila_dequeue(&c->caixas[i].fila, &aux[qntd_aux]))) {
                    printf("\nNao foi possivel remover o cliente da fila do caixa %d!\n", c->caixas[i].id);
                    return false;
                }

                qntd_aux++;
            }
        }
    }

    if (qntd_aux == 0) {
        return false;
    }

    int proximo = 0;

    while (proximo < qntd_aux) {

        Caixa *mais_vazio = NULL;

        // descobre o caixa mais vazio no momento

        for (i = 0; i < MAX_CAIXAS; i++) {
            Caixa *candidato = &c->caixas[i];

            if (!candidato->aberto || fila_isfull(&candidato->fila)) {
                continue;
            }

            if (mais_vazio == NULL || fila_tamanho(&candidato->fila) < fila_tamanho(&mais_vazio->fila)) {
                mais_vazio = candidato;
            }
        }

        if (mais_vazio == NULL) {
            return false;
        }

        // redistribui os clientes do vetor aux para o caixa mais vazio na iteracao atual do while

        if (!fila_enqueue(&mais_vazio->fila, &aux[proximo])) {
            printf("\nNao foi possivel redistribuir o cliente '%s' para o caixa %d!\n", aux[proximo].nome, mais_vazio->id);
            return false;
        }

        proximo++;
    }

    return true;
}