#include "raylib.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#include "fila.h"
#include "mercado.h"
#include "lista.h"
#include "pilha.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    TELA_MENU = 0,
    TELA_CAIXAS,
    TELA_CLIENTES,
    TELA_ESTOQUE,
    TELA_DEVOLUCAO
} Tela;

typedef struct {
    mercado mercado_atual;
    estoque estoque_atual;
    devolucoes devolucoes_atual;
    Cliente cliente_rascunho;
    int caixas_adicionados;
    int scroll_caixas;
    int scroll_filas[MAX_CAIXAS];
    int scroll_devolucoes;
    int scroll_estoque;
    int scroll_produtos_cliente;
    int produto_cliente_selecionado;
    char quantidade_produto_cliente[16];
    bool editando_quantidade_cliente;
    bool modal_atendimento;
    bool modal_selecao_devolucao;
    int caixa_em_atendimento;
    char quantidades_devolvidas[MAX_PRODUTOS_CLIENTES][16];
    int campo_quantidade_devolucao_em_edicao;
    int scroll_modal_devolucoes;
    char mensagem_modal[128];
} Aplicacao;

static int indice_produto_estoque(const estoque *e, int id) {
    int i;
    for (i = 0; i < e->tamanho; i++) {
        if (e->armazem[i].id == id) return i;
    }
    return -1;
}

static int quantidade_reservada(const Aplicacao *app, int id) {
    int total = 0;
    int i;
    for (i = 0; i < app->caixas_adicionados; i++) {
        const Caixa *caixa = &app->mercado_atual.caixas[i];
        int j;
        for (j = 0; j < caixa->fila.tamanho; j++) {
            int posicao = (caixa->fila.inicio + j) % MAX_CLIENTES_FILA;
            const Cliente *cliente = &caixa->fila.clientes[posicao];
            int k;
            for (k = 0; k < cliente->quantidade_produtos &&
                        k < MAX_PRODUTOS_CLIENTES; k++) {
                if (cliente->produtos[k].id == id) {
                    total += cliente->produtos[k].quantidade;
                }
            }
        }
    }
    return total;
}

static bool estoque_cobre_cliente(const estoque *e, const Cliente *cliente) {
    if (cliente->quantidade_produtos < 0 ||
        cliente->quantidade_produtos > MAX_PRODUTOS_CLIENTES) {
        return false;
    }

    int i;
    for (i = 0; i < cliente->quantidade_produtos; i++) {
        int indice = indice_produto_estoque(e, cliente->produtos[i].id);
        if (indice < 0 ||
            e->armazem[indice].quantidade < cliente->produtos[i].quantidade) {
            return false;
        }
    }
    return true;
}

static bool estoque_apos_compra(const estoque *atual,
                                const Cliente *cliente,
                                estoque *resultado) {
    if (!estoque_cobre_cliente(atual, cliente)) return false;

    *resultado = *atual;
    int i;
    for (i = 0; i < cliente->quantidade_produtos; i++) {
        int indice = indice_produto_estoque(resultado, cliente->produtos[i].id);
        int restante = resultado->armazem[indice].quantidade -
                       cliente->produtos[i].quantidade;
        if (restante == 0) {
            produto removido;
            if (!est_remover(resultado, indice, &removido)) return false;
        } else if (!est_atualizar_quantidade(resultado,
                                             cliente->produtos[i].id,
                                             restante)) {
            return false;
        }
    }
    return true;
}

static void atender_caixa_ui(Aplicacao *app, int indice_caixa) {
    Caixa *caixa = &app->mercado_atual.caixas[indice_caixa];
    Cliente proximo;
    if (!fila_top(&caixa->fila, &proximo)) return;

    estoque atualizado;
    if (!estoque_apos_compra(&app->estoque_atual, &proximo, &atualizado)) {
        snprintf(app->mensagem_modal, sizeof(app->mensagem_modal),
                 "Estoque insuficiente para atender %s.", proximo.nome);
        return;
    }

    if (!atender_caixa(caixa)) return;

    app->estoque_atual = atualizado;
    app->caixa_em_atendimento = indice_caixa;
    app->modal_atendimento = true;
    app->modal_selecao_devolucao = false;
    app->mensagem_modal[0] = '\0';
    app->campo_quantidade_devolucao_em_edicao = -1;
    app->scroll_modal_devolucoes = 0;
    int i;
    for (i = 0; i < MAX_PRODUTOS_CLIENTES; i++) {
        strcpy(app->quantidades_devolvidas[i], "0");
    }
}

static void finalizar_atendimento_ui(Aplicacao *app) {
    if (app->caixa_em_atendimento < 0 ||
        app->caixa_em_atendimento >= app->caixas_adicionados) {
        snprintf(app->mensagem_modal, sizeof(app->mensagem_modal),
                 "Caixa de atendimento invalido.");
        return;
    }

    if (!finalizar_atendimento(
            &app->mercado_atual.caixas[app->caixa_em_atendimento])) {
        snprintf(app->mensagem_modal, sizeof(app->mensagem_modal),
                 "Nao foi possivel finalizar o atendimento.");
        return;
    }

    app->modal_atendimento = false;
    app->modal_selecao_devolucao = false;
    app->mensagem_modal[0] = '\0';
}

static void desenhar_modal_atendimento(Aplicacao *app) {
    DrawRectangle(0, 0, 1140, 700, (Color){0, 0, 0, 135});

    if (app->caixa_em_atendimento < 0 ||
        app->caixa_em_atendimento >= app->caixas_adicionados) {
        DrawRectangle(300, 250, 540, 180, RAYWHITE);
        DrawText("Atendimento invalido.", 330, 280, 20, RED);
        if (GuiButton((Rectangle){460, 350, 220, 48}, "Fechar")) {
            app->modal_atendimento = false;
        }
        return;
    }

    Caixa *caixa = &app->mercado_atual.caixas[app->caixa_em_atendimento];
    Rectangle modal = app->modal_selecao_devolucao
                          ? (Rectangle){245, 65, 650, 570}
                          : (Rectangle){300, 235, 540, 230};
    DrawRectangleRec(modal, RAYWHITE);
    DrawRectangleLinesEx(modal, 2, BLACK);

    if (!app->modal_selecao_devolucao) {
        DrawText(TextFormat("Atendimento de %s", caixa->atual.nome),
                 330, 270, 22, DARKGRAY);
        DrawText("O cliente deseja devolver algum produto?",
                 330, 315, 18, DARKGRAY);
        if (GuiButton((Rectangle){350, 375, 170, 52}, "Sim")) {
            app->modal_selecao_devolucao = true;
            int i;
            for (i = 0; i < MAX_PRODUTOS_CLIENTES; i++) {
                strcpy(app->quantidades_devolvidas[i], "0");
            }
            app->campo_quantidade_devolucao_em_edicao = -1;
            app->scroll_modal_devolucoes = 0;
            app->mensagem_modal[0] = '\0';
        }
        if (GuiButton((Rectangle){620, 375, 170, 52}, "Nao")) {
            finalizar_atendimento_ui(app);
        }
    } else {
        DrawText(TextFormat("Devolucoes de %s", caixa->atual.nome),
                 275, 90, 22, DARKGRAY);
        DrawText("Selecione os produtos que serao devolvidos:",
                 275, 125, 16, DARKGRAY);

        Rectangle lista = {275, 160, 590, 365};
        const int altura_linha = 36;
        int linhas_visiveis = (int)(lista.height / altura_linha);
        int total_produtos = caixa->atual.quantidade_produtos;
        if (total_produtos > MAX_PRODUTOS_CLIENTES) {
            total_produtos = MAX_PRODUTOS_CLIENTES;
        }
        int max_scroll = total_produtos > linhas_visiveis
                             ? total_produtos - linhas_visiveis
                             : 0;
        if (CheckCollisionPointRec(GetMousePosition(), lista)) {
            app->scroll_modal_devolucoes -= (int)GetMouseWheelMove();
        }
        if (app->scroll_modal_devolucoes < 0) {
            app->scroll_modal_devolucoes = 0;
        }
        if (app->scroll_modal_devolucoes > max_scroll) {
            app->scroll_modal_devolucoes = max_scroll;
        }

        int i;
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            app->campo_quantidade_devolucao_em_edicao = -1;
            for (i = 0; i < linhas_visiveis; i++) {
                int indice = app->scroll_modal_devolucoes + i;
                if (indice >= total_produtos) break;
                int y = (int)lista.y + i * altura_linha;
                Rectangle campo_quantidade = {
                    lista.x + 490, (float)y + 4, 82, 28
                };
                if (CheckCollisionPointRec(GetMousePosition(),
                                           campo_quantidade)) {
                    app->campo_quantidade_devolucao_em_edicao = indice;
                    break;
                }
            }
        }

        BeginScissorMode((int)lista.x, (int)lista.y,
                         (int)lista.width, (int)lista.height);
        for (i = 0; i < linhas_visiveis; i++) {
            int indice = app->scroll_modal_devolucoes + i;
            if (indice >= total_produtos) break;
            int y = (int)lista.y + i * altura_linha;
            Rectangle campo_quantidade = {
                lista.x + 490, (float)y + 4, 82, 28
            };
            DrawText(caixa->atual.produtos[indice].nome,
                     (int)lista.x + 8, y + 10, 15, DARKGRAY);
            DrawText(TextFormat("Quantidade: %d",
                                caixa->atual.produtos[indice].quantidade),
                     (int)lista.x + 260, y + 10, 14, DARKGRAY);
            DrawText("Devolver:",
                     (int)lista.x + 410, y + 10, 14, DARKGRAY);
            GuiTextBox(campo_quantidade,
                       app->quantidades_devolvidas[indice],
                       sizeof(app->quantidades_devolvidas[indice]),
                       app->campo_quantidade_devolucao_em_edicao == indice);
        }
        EndScissorMode();

        if (caixa->atual.quantidade_produtos == 0) {
            DrawText("Este cliente nao possui produtos.",
                     292, 175, 16, DARKGRAY);
        }

        if (GuiButton((Rectangle){275, 545, 220, 48},
                      "Confirmar devolucoes")) {
            devolucoes devolucoes_temporarias = app->devolucoes_atual;
            bool tem_selecao = false;
            bool sucesso = true;
            app->mensagem_modal[0] = '\0';
            int i;
            for (i = 0; i < caixa->atual.quantidade_produtos &&
                        i < MAX_PRODUTOS_CLIENTES; i++) {
                char *fim;
                errno = 0;
                long quantidade = strtol(
                    app->quantidades_devolvidas[i], &fim, 10);
                if (errno == ERANGE ||
                    fim == app->quantidades_devolvidas[i] ||
                    *fim != '\0' ||
                    quantidade < 0 ||
                    quantidade > caixa->atual.produtos[i].quantidade) {
                    snprintf(app->mensagem_modal,
                             sizeof(app->mensagem_modal),
                             "Quantidade invalida para %s.",
                             caixa->atual.produtos[i].nome);
                    sucesso = false;
                    break;
                }
                if (quantidade == 0) continue;

                tem_selecao = true;
                produto devolvido = caixa->atual.produtos[i];
                devolvido.quantidade = (int)quantidade;
                if (!pilha_push(&devolucoes_temporarias, &devolvido)) {
                    snprintf(app->mensagem_modal,
                             sizeof(app->mensagem_modal),
                             "Limite da pilha de devolucoes atingido.");
                    sucesso = false;
                    break;
                }
            }

            if (!tem_selecao) {
                if (sucesso) {
                    snprintf(app->mensagem_modal,
                             sizeof(app->mensagem_modal),
                             "Informe ao menos uma quantidade para devolver.");
                }
            } else if (!sucesso) {
                if (app->mensagem_modal[0] == '\0') {
                    snprintf(app->mensagem_modal,
                             sizeof(app->mensagem_modal),
                             "Nao foi possivel registrar as devolucoes.");
                }
            } else {
                finalizar_atendimento_ui(app);
                if (!app->modal_atendimento) {
                    app->devolucoes_atual = devolucoes_temporarias;
                }
            }
        }
        if (GuiButton((Rectangle){515, 545, 145, 48}, "Cancelar")) {
            finalizar_atendimento_ui(app);
        }
        if (GuiButton((Rectangle){680, 545, 180, 48}, "Voltar")) {
            app->modal_selecao_devolucao = false;
            app->mensagem_modal[0] = '\0';
        }
        if (app->mensagem_modal[0] != '\0') {
            DrawText(app->mensagem_modal, 275, 605, 14, RED);
        }
    }
}

static void desenhar_titulo(const char *titulo) {
    GuiSetStyle(DEFAULT, TEXT_SIZE, 28);
    DrawText(titulo, 38, 38, 28, (Color){32, 205, 220, 255});
}

static void desenhar_borda(Rectangle retangulo, int espessura, Color cor) {
    DrawRectangleLinesEx(retangulo, espessura, cor);
}

static bool botao_voltar(void) {
    GuiSetStyle(DEFAULT, TEXT_SIZE, 16);
    return GuiButton((Rectangle){960, 34, 145, 44}, "Voltar");
}

static Tela tela_menu(void) {
    desenhar_titulo("Sistema do Supermercado Megabrain");

    GuiSetStyle(DEFAULT, TEXT_SIZE, 22);

    if (GuiButton((Rectangle){30, 148, 454, 74}, "Estoque")) {
        return TELA_ESTOQUE;
    }
    if (GuiButton((Rectangle){30, 242, 454, 74}, "Caixas")) {
        return TELA_CAIXAS;
    }
    if (GuiButton((Rectangle){30, 336, 454, 74}, "Devoluções")) {
        return TELA_DEVOLUCAO;
    }

    return TELA_MENU;
}

static void desenhar_texto_caixa(Rectangle retangulo,
                                 const char *esquerda,
                                 char *direita,
                                 int tamanho,
                                 bool *em_edicao,
                                 bool ativo) {
    DrawRectangleLinesEx(retangulo, 1, (Color){150, 150, 150, 255});

    Rectangle campo_esquerda = {
        retangulo.x,
        retangulo.y,
        retangulo.width * 0.5f,
        retangulo.height
    };
    Rectangle campo_direita = {
        retangulo.x + retangulo.width * 0.5f,
        retangulo.y,
        retangulo.width * 0.5f,
        retangulo.height
    };

    DrawLine((int)(retangulo.x + retangulo.width * 0.5f), (int)retangulo.y,
             (int)(retangulo.x + retangulo.width * 0.5f),
             (int)(retangulo.y + retangulo.height), (Color){150, 150, 150, 255});

    GuiSetStyle(DEFAULT, TEXT_SIZE, 16);
    int largura_texto = MeasureText(esquerda, 16);
    DrawText(esquerda,
             (int)(campo_esquerda.x + (campo_esquerda.width - largura_texto) / 2),
             (int)(campo_esquerda.y + 14),
             16,
             DARKGRAY);

    if (ativo) {
        GuiTextBox(campo_direita, direita, tamanho, *em_edicao);
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON) &&
            CheckCollisionPointRec(GetMousePosition(), campo_direita)) {
            *em_edicao = true;
        }
    } else {
        DrawRectangleRec(campo_direita, RAYWHITE);
        DrawText(direita,
                 (int)(campo_direita.x + 12),
                 (int)(campo_direita.y + 14),
                 16,
                 DARKGRAY);
    }
}

static Tela tela_caixas(Aplicacao *app, Tela tela_anterior) {
    desenhar_titulo("Caixas");

    if (botao_voltar()) {
        return tela_anterior;
    }

    if (GuiButton((Rectangle){54, 104, 300, 58}, "Adicionar Caixa")) {
        if (app->caixas_adicionados < MAX_CAIXAS) {
            abrir_caixa(&app->mercado_atual.caixas[app->caixas_adicionados]);
            app->caixas_adicionados++;
        }
    }

    if (GuiButton((Rectangle){376, 104, 300, 58}, "Adicionar Clientes")) {
        return TELA_CLIENTES;
    }

    if (GuiButton((Rectangle){698, 104, 369, 58}, "Redistribuir Clientes")) {
        redistribuicao_gulosa_caixas(&app->mercado_atual);
    }

    char contagem_caixas[48];
    snprintf(contagem_caixas, sizeof(contagem_caixas),
             "Caixas: %d/%d", app->caixas_adicionados, MAX_CAIXAS);
    DrawText(contagem_caixas, 54, 168, 15, DARKGRAY);

    Rectangle area_lista = {40, 190, 1060, 465};
    int total_linhas = (app->caixas_adicionados + 1) / 2;
    int linhas_visiveis = 3;
    int max_scroll_caixas = total_linhas > linhas_visiveis
                                ? total_linhas - linhas_visiveis
                                : 0;

    bool mouse_sobre_fila = false;
    int caixa_index;
    for (caixa_index = 0; caixa_index < app->caixas_adicionados; caixa_index++) {
        int linha = caixa_index / 2;
        int coluna = caixa_index % 2;
        int x = 54 + coluna * 526;
        int y = 194 + linha * 144 - app->scroll_caixas * 144;
        Rectangle area_nomes = {x + 6, y + 27, 168, 57};
        if (CheckCollisionPointRec(GetMousePosition(), area_nomes)) {
            mouse_sobre_fila = true;
            break;
        }
    }

    if (!mouse_sobre_fila &&
        CheckCollisionPointRec(GetMousePosition(), area_lista)) {
        app->scroll_caixas -= (int)GetMouseWheelMove();
    }
    if (app->scroll_caixas < 0) app->scroll_caixas = 0;
    if (app->scroll_caixas > max_scroll_caixas) {
        app->scroll_caixas = max_scroll_caixas;
    }

    BeginScissorMode((int)area_lista.x, (int)area_lista.y,
                     (int)area_lista.width, (int)area_lista.height);

    int i;
    for (i = 0; i < app->caixas_adicionados; i++) {
        int linha = i / 2;
        int coluna = i % 2;
        int x = 54 + coluna * 526;
        int y = 194 + linha * 144 - app->scroll_caixas * 144;
        Caixa *caixa = &app->mercado_atual.caixas[i];

        Rectangle caixa_fila = {x, y, 180, 88};
        Rectangle caixa_numero = {x + 180, y, 120, 88};
        Rectangle caixa_status = {x + 300, y, 195, 88};

        DrawRectangleLinesEx(caixa_fila, 2, BLACK);
        DrawRectangleLinesEx(caixa_numero, 2, BLACK);
        DrawRectangleLinesEx(caixa_status, 2, BLACK);

        char titulo_fila[64];
        snprintf(titulo_fila, sizeof(titulo_fila),
                 "Fila (%d/%d):",
                 fila_tamanho(&caixa->fila), MAX_CLIENTES_FILA);

        DrawText(titulo_fila,
                 (int)(caixa_fila.x + 8),
                 (int)(caixa_fila.y + 7),
                 15,
                 DARKGRAY);

        Rectangle area_nomes = {
            caixa_fila.x + 6,
            caixa_fila.y + 27,
            caixa_fila.width - 12,
            caixa_fila.height - 31
        };
        int nomes_visiveis = 3;
        int max_scroll_fila = caixa->fila.tamanho > nomes_visiveis
                                  ? caixa->fila.tamanho - nomes_visiveis
                                  : 0;

        if (CheckCollisionPointRec(GetMousePosition(), area_nomes)) {
            app->scroll_filas[i] -= (int)GetMouseWheelMove();
        }
        if (app->scroll_filas[i] < 0) app->scroll_filas[i] = 0;
        if (app->scroll_filas[i] > max_scroll_fila) {
            app->scroll_filas[i] = max_scroll_fila;
        }

        int n;
        for (n = 0; n < nomes_visiveis; n++) {
            int indice_fila = app->scroll_filas[i] + n;
            if (indice_fila >= caixa->fila.tamanho) break;

            int posicao = (caixa->fila.inicio + indice_fila) %
                          MAX_CLIENTES_FILA;
            DrawText(caixa->fila.clientes[posicao].nome,
                     (int)(area_nomes.x + 2),
                     (int)(area_nomes.y + n * 18),
                     14,
                     DARKGRAY);
        }

        char nome_caixa[32];
        snprintf(nome_caixa, sizeof(nome_caixa), "Caixa %d", caixa->id);
        int largura = MeasureText(nome_caixa, 17);
        DrawText(nome_caixa,
                 (int)(caixa_numero.x + (caixa_numero.width - largura) / 2),
                 (int)(caixa_numero.y + 29),
                 17,
                 DARKGRAY);

        Rectangle abrir = {x, y + 88, 112, 36};
        Rectangle fechar = {x + 112, y + 88, 112, 36};
        Rectangle atender = {x + 224, y + 88, 112, 36};
        Rectangle status = {x + 336, y + 88, 159, 36};

        DrawRectangleLinesEx(abrir, 2, BLACK);
        DrawRectangleLinesEx(fechar, 2, BLACK);
        DrawRectangleLinesEx(atender, 2, BLACK);
        DrawRectangleLinesEx(status, 2, BLACK);

        if (GuiButton(abrir, "abrir")) {
            abrir_caixa(caixa);
        }
        if (GuiButton(fechar, "fechar")) {
            fechar_caixa(caixa);
        }
        if (GuiButton(atender, "atender")) {
            atender_caixa_ui(app, i);
        }

        const char *status_texto = caixa->atendendo
                                       ? "Atendendo"
                                       : (caixa->aberto ? "Aberto" : "Fechado");
        DrawText(status_texto,
                 (int)(status.x + 12),
                 (int)(status.y + 10),
                 13,
                 caixa->atendendo
                     ? ORANGE
                     : (caixa->aberto ? (Color){0, 180, 0, 255} : RED));
    }
    EndScissorMode();

    if (app->mensagem_modal[0] != '\0') {
        DrawText(app->mensagem_modal, 54, 664, 14, RED);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        return tela_anterior;
    }

    return TELA_CAIXAS;
}

static Tela tela_clientes(Aplicacao *app,
                          Tela tela_anterior,
                          char *nome,
                          int *caixa_destino,
                          bool *editando_nome,
                          char *mensagem) {
    desenhar_titulo("Clientes");

    if (botao_voltar()) {
        return tela_anterior;
    }

    Rectangle painel = {190, 118, 760, 520};
    desenhar_borda(painel, 3, BLACK);

    desenhar_texto_caixa((Rectangle){228, 145, 684, 48},
                         "Nome do cliente",
                         nome,
                         MAX_NOME_CLIENTE,
                         editando_nome,
                         true);

    Rectangle linha_caixa = {228, 193, 684, 48};
    DrawRectangleLinesEx(linha_caixa, 1, (Color){150, 150, 150, 255});
    DrawLine(570, 193, 570, 241, (Color){150, 150, 150, 255});

    DrawText("Caixa Destino",
             315,
             209,
             16,
             DARKGRAY);

    char opcoes[MAX_CAIXAS * 12];
    int caixas_abertos[MAX_CAIXAS];
    opcoes[0] = '\0';
    int quantidade_caixas_abertos = 0;
    int i;
    for (i = 0; i < app->caixas_adicionados; i++) {
        if (!app->mercado_atual.caixas[i].aberto) continue;

        char item[16];
        snprintf(item, sizeof(item),
                 quantidade_caixas_abertos == 0 ? "Caixa %d" : ";Caixa %d",
                 i + 1);
        strncat(opcoes, item, sizeof(opcoes) - strlen(opcoes) - 1);
        caixas_abertos[quantidade_caixas_abertos++] = i;
    }

    Rectangle combo = {570, 193, 342, 48};
    GuiSetStyle(DEFAULT, TEXT_SIZE, 16);
    int caixa_selecionado = 0;
    for (i = 0; i < quantidade_caixas_abertos; i++) {
        if (caixas_abertos[i] == *caixa_destino) {
            caixa_selecionado = i;
            break;
        }
    }
    if (quantidade_caixas_abertos > 0) {
        GuiComboBox(combo, opcoes, &caixa_selecionado);
        *caixa_destino = caixas_abertos[caixa_selecionado];
    } else {
        DrawText("Nenhum caixa aberto", 640, 209, 16, DARKGRAY);
    }

    DrawText("Produtos disponiveis no estoque",
             228, 260, 16, DARKGRAY);

    char opcoes_produto[MAX_ARMAZEM * (MAX_NOME_CLIENTE + 18)];
    opcoes_produto[0] = '\0';
    int produtos_disponiveis[MAX_ARMAZEM];
    int total_produtos_disponiveis = 0;
    for (i = 0; i < app->estoque_atual.tamanho; i++) {
        int disponivel = app->estoque_atual.armazem[i].quantidade -
                         quantidade_reservada(app,
                             app->estoque_atual.armazem[i].id);
        if (disponivel <= 0) continue;

        char item[MAX_NOME_CLIENTE + 20];
        snprintf(item, sizeof(item), "%s (%d);",
                 app->estoque_atual.armazem[i].nome, disponivel);
        strncat(opcoes_produto, item,
                sizeof(opcoes_produto) - strlen(opcoes_produto) - 1);
        produtos_disponiveis[total_produtos_disponiveis++] = i;
    }
    if (opcoes_produto[0] != '\0') {
        opcoes_produto[strlen(opcoes_produto) - 1] = '\0';
    }

    Rectangle combo_produto = {228, 282, 440, 44};
    Rectangle campo_quantidade = {676, 282, 90, 44};
    Rectangle botao_adicionar_produto = {774, 282, 138, 44};
    if (total_produtos_disponiveis > 0) {
        if (app->produto_cliente_selecionado >= total_produtos_disponiveis) {
            app->produto_cliente_selecionado = 0;
        }
        GuiComboBox(combo_produto, opcoes_produto,
                    &app->produto_cliente_selecionado);
    } else {
        DrawRectangleLinesEx(combo_produto, 1, (Color){150, 150, 150, 255});
        DrawText("Nenhum produto disponivel",
                 (int)combo_produto.x + 12,
                 (int)combo_produto.y + 13,
                 15,
                 DARKGRAY);
    }

    GuiTextBox(campo_quantidade,
               app->quantidade_produto_cliente,
               sizeof(app->quantidade_produto_cliente),
               app->editando_quantidade_cliente);
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        app->editando_quantidade_cliente =
            CheckCollisionPointRec(GetMousePosition(), campo_quantidade);
    }

    if (GuiButton(botao_adicionar_produto, "Adicionar item")) {
        if (total_produtos_disponiveis == 0) {
            strcpy(mensagem, "Nao ha produtos disponiveis.");
        } else {
            int indice = produtos_disponiveis[
                app->produto_cliente_selecionado];
            produto selecionado = app->estoque_atual.armazem[indice];
            int quantidade = atoi(app->quantidade_produto_cliente);
            int disponivel = selecionado.quantidade -
                             quantidade_reservada(app, selecionado.id);
            int item_existente = -1;
            int k;

            for (k = 0; k < app->cliente_rascunho.quantidade_produtos; k++) {
                if (app->cliente_rascunho.produtos[k].id == selecionado.id) {
                    item_existente = k;
                    break;
                }
            }

            int quantidade_atual = item_existente >= 0
                                       ? app->cliente_rascunho.produtos[
                                             item_existente].quantidade
                                       : 0;
            if (quantidade <= 0 ||
                quantidade_atual + quantidade > disponivel) {
                strcpy(mensagem, "Quantidade maior que o estoque disponivel.");
            } else if (item_existente >= 0) {
                app->cliente_rascunho.produtos[item_existente].quantidade +=
                    quantidade;
                strcpy(mensagem, "Quantidade do item atualizada.");
            } else if (app->cliente_rascunho.quantidade_produtos >=
                       MAX_PRODUTOS_CLIENTES) {
                strcpy(mensagem, "Limite de produtos por cliente atingido.");
            } else {
                selecionado.quantidade = quantidade;
                app->cliente_rascunho.produtos[
                    app->cliente_rascunho.quantidade_produtos++] = selecionado;
                strcpy(mensagem, "Item adicionado ao cliente.");
            }
            app->quantidade_produto_cliente[0] = '\0';
            app->editando_quantidade_cliente = false;
        }
    }

    DrawText("Itens escolhidos",
             228, 338, 16, DARKGRAY);

    Rectangle lista_produtos = {228, 360, 684, 150};
    int linhas_produtos = app->cliente_rascunho.quantidade_produtos;
    const int linhas_visiveis_produtos = 5;
    int max_scroll_produtos = linhas_produtos > linhas_visiveis_produtos
                                  ? linhas_produtos - linhas_visiveis_produtos
                                  : 0;
    if (CheckCollisionPointRec(GetMousePosition(), lista_produtos)) {
        app->scroll_produtos_cliente -= (int)GetMouseWheelMove();
    }
    if (app->scroll_produtos_cliente < 0) {
        app->scroll_produtos_cliente = 0;
    }
    if (app->scroll_produtos_cliente > max_scroll_produtos) {
        app->scroll_produtos_cliente = max_scroll_produtos;
    }
    BeginScissorMode((int)lista_produtos.x, (int)lista_produtos.y,
                     (int)lista_produtos.width, (int)lista_produtos.height);
    int linha;
    for (linha = 0; linha < linhas_visiveis_produtos; linha++) {
        int item_index = app->scroll_produtos_cliente + linha;
        if (item_index >= app->cliente_rascunho.quantidade_produtos) break;

        produto *p = &app->cliente_rascunho.produtos[item_index];
        int y = (int)lista_produtos.y + linha * 29;
        DrawRectangleLines((int)lista_produtos.x, y,
                           (int)lista_produtos.width, 28,
                           (Color){150, 150, 150, 255});
        DrawText(p->nome, (int)lista_produtos.x + 12, y + 7, 14, DARKGRAY);
        DrawText(TextFormat("Quantidade: %d", p->quantidade),
                 (int)lista_produtos.x + 330, y + 7, 14, DARKGRAY);
        Rectangle remover = {
            lista_produtos.x + lista_produtos.width - 80,
            (float)y + 3,
            72,
            22
        };
        if (GuiButton(remover, "Remover")) {
            int j;
            for (j = item_index;
                 j < app->cliente_rascunho.quantidade_produtos - 1;
                 j++) {
                app->cliente_rascunho.produtos[j] =
                    app->cliente_rascunho.produtos[j + 1];
            }
            app->cliente_rascunho.quantidade_produtos--;
            app->scroll_produtos_cliente = 0;
            break;
        }
    }
    EndScissorMode();

    if (GuiButton((Rectangle){460, 560, 200, 52}, "Inserir Cliente")) {
        if (nome[0] == '\0') {
            strcpy(mensagem, "Informe o nome do cliente.");
        } else if (quantidade_caixas_abertos == 0) {
            strcpy(mensagem, "Abra um caixa para inserir clientes.");
        } else if (*caixa_destino < 0 ||
                   *caixa_destino >= app->caixas_adicionados ||
                   !app->mercado_atual.caixas[*caixa_destino].aberto) {
            strcpy(mensagem, "O caixa destino esta fechado.");
        } else {
            Cliente cliente = app->cliente_rascunho;
            strncpy(cliente.nome, nome, MAX_NOME_CLIENTE - 1);
            cliente.nome[MAX_NOME_CLIENTE - 1] = '\0';
            if (fila_enqueue(&app->mercado_atual.caixas[*caixa_destino].fila,
                             &cliente)) {
                strcpy(mensagem, "Cliente inserido.");
                nome[0] = '\0';
                *editando_nome = false;
                app->cliente_rascunho = (Cliente){0};
                app->scroll_produtos_cliente = 0;
            } else {
                strcpy(mensagem, "Nao foi possivel inserir o cliente.");
            }
        }
    }

    if (mensagem[0] != '\0') {
        DrawText(mensagem, 228, 615, 15, RED);
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        if (!CheckCollisionPointRec(GetMousePosition(),
                                    (Rectangle){228, 145, 684, 48})) {
            *editando_nome = false;
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        return tela_anterior;
    }
    return TELA_CLIENTES;
}

static Tela tela_estoque(Aplicacao *app,
                         Tela tela_anterior,
                         char *nome,
                         char *id,
                         char *quantidade,
                         char *posicao,
                         int *campo_edicao,
                         bool *modo_atualizacao,
                         char *mensagem) {
    desenhar_titulo("Estoque");

    if (botao_voltar()) {
        return tela_anterior;
    }

    Rectangle form = {36, 78, 477, 330};
    Rectangle campo_nome_rect = {57, 102, 435, 59};
    Rectangle campo_id_rect = {57, 161, 435, 59};
    Rectangle campo_quantidade_rect = {57, 220, 435, 59};
    Rectangle campo_posicao_rect = {57, 279, 435, 59};
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, campo_nome_rect) &&
            !*modo_atualizacao) {
            *campo_edicao = 0;
        } else if (CheckCollisionPointRec(mouse, campo_id_rect) &&
                   !*modo_atualizacao) {
            *campo_edicao = 1;
        } else if (CheckCollisionPointRec(mouse, campo_quantidade_rect)) {
            *campo_edicao = 2;
        } else if (CheckCollisionPointRec(mouse, campo_posicao_rect) &&
                   !*modo_atualizacao) {
            *campo_edicao = 3;
        } else if (CheckCollisionPointRec(mouse, form)) {
            *campo_edicao = -1;
        } else {
            *campo_edicao = -1;
        }
    }

    bool campo_nome = *campo_edicao == 0;
    bool campo_id = *campo_edicao == 1;
    bool campo_quantidade = *campo_edicao == 2;
    bool campo_posicao = *campo_edicao == 3;

    desenhar_borda(form, 3, BLACK);

    desenhar_texto_caixa((Rectangle){57, 102, 435, 59},
                         "Nome do Produto",
                         nome,
                         MAX_NOME_CLIENTE,
                         &campo_nome,
                         !*modo_atualizacao);
    desenhar_texto_caixa((Rectangle){57, 161, 435, 59},
                         "ID",
                         id,
                         16,
                         &campo_id,
                         !*modo_atualizacao);
    desenhar_texto_caixa((Rectangle){57, 220, 435, 59},
                         "Quantidade",
                         quantidade,
                         16,
                         &campo_quantidade,
                         true);
    desenhar_texto_caixa((Rectangle){57, 279, 435, 59},
                         "Posicao",
                         posicao,
                         16,
                         &campo_posicao,
                         !*modo_atualizacao);

    if (GuiButton((Rectangle){187, 350, 170, 54},
                  *modo_atualizacao ? "Atualizar" : "Inserir")) {
        produto novo = {0};
        novo.id = atoi(id);
        novo.quantidade = atoi(quantidade);
        strncpy(novo.nome, nome, MAX_NOME_CLIENTE - 1);
        novo.nome[MAX_NOME_CLIENTE - 1] = '\0';

        if (*modo_atualizacao) {
            if (est_atualizar_quantidade(&app->estoque_atual,
                                         novo.id,
                                         novo.quantidade)) {
                strcpy(mensagem, "Quantidade atualizada.");
                *modo_atualizacao = false;
                *campo_edicao = -1;
                nome[0] = '\0';
                id[0] = '\0';
                quantidade[0] = '\0';
                posicao[0] = '\0';
            } else {
                strcpy(mensagem, "Nao foi possivel atualizar.");
            }
        } else {
            int pos = posicao[0] == '\0' ? app->estoque_atual.tamanho : atoi(posicao);
            if (est_insert(&app->estoque_atual, novo, pos)) {
                strcpy(mensagem, "Produto inserido.");
                *campo_edicao = -1;
                nome[0] = '\0';
                id[0] = '\0';
                quantidade[0] = '\0';
                posicao[0] = '\0';
            } else {
                strcpy(mensagem, "Nao foi possivel inserir.");
            }
        }
    }

    Rectangle tabela = {590, 100, 510, 330};
    desenhar_borda(tabela, 1, (Color){120, 120, 120, 255});

    int coluna[5] = {95, 90, 170, 75, 80};
    int x = (int)tabela.x;
    int y = (int)tabela.y;
    const char *cabecalho[5] = {"Posicao", "ID", "NOME", "DISP.", "Acao"};
    int largura[5];
    largura[0] = coluna[0];
    largura[1] = coluna[1];
    largura[2] = coluna[2];
    largura[3] = coluna[3];
    largura[4] = coluna[4];

    DrawRectangleLinesEx(tabela, 1, (Color){120, 120, 120, 255});

    int cx = x;
    int c;
    for (c = 0; c < 5; c++) {
        DrawRectangleLines(cx, y, largura[c], 58,
                           (Color){120, 120, 120, 255});
        int tw = MeasureText(cabecalho[c], 15);
        DrawText(cabecalho[c],
                 cx + (largura[c] - tw) / 2,
                 y + 21,
                 15,
                 DARKGRAY);
        cx += largura[c];
    }

    Rectangle area_itens = {x, y + 58, tabela.width, tabela.height - 58};
    const int linhas_visiveis = 5;
    int max_scroll_estoque = app->estoque_atual.tamanho > linhas_visiveis
                                 ? app->estoque_atual.tamanho - linhas_visiveis
                                 : 0;
    if (CheckCollisionPointRec(GetMousePosition(), area_itens)) {
        app->scroll_estoque -= (int)GetMouseWheelMove();
    }
    if (app->scroll_estoque < 0) app->scroll_estoque = 0;
    if (app->scroll_estoque > max_scroll_estoque) {
        app->scroll_estoque = max_scroll_estoque;
    }

    BeginScissorMode((int)area_itens.x, (int)area_itens.y,
                     (int)area_itens.width, (int)area_itens.height);

    for (c = 0; c < linhas_visiveis; c++) {
        int indice = app->scroll_estoque + c;
        if (indice >= app->estoque_atual.tamanho) break;
        int ry = y + 58 + c * 54;
        cx = x;
        char valor[40];

        for (int k = 0; k < 5; k++) {
            DrawRectangleLines(cx, ry, largura[k], 54,
                               (Color){120, 120, 120, 255});
            cx += largura[k];
        }

        snprintf(valor, sizeof(valor), "%d", indice);
        DrawText(valor, x + 38, ry + 18, 15, DARKGRAY);
        snprintf(valor, sizeof(valor), "%d",
                 app->estoque_atual.armazem[indice].id);
        DrawText(valor, x + coluna[0] + 18, ry + 18, 15, DARKGRAY);
        DrawText(app->estoque_atual.armazem[indice].nome,
                 x + coluna[0] + coluna[1] + 10,
                 ry + 18,
                 15,
                 DARKGRAY);
        int quantidade_disponivel =
            app->estoque_atual.armazem[indice].quantidade -
            quantidade_reservada(app, app->estoque_atual.armazem[indice].id);
        if (quantidade_disponivel < 0) quantidade_disponivel = 0;
        snprintf(valor, sizeof(valor), "%d", quantidade_disponivel);
        DrawText(valor,
                 x + coluna[0] + coluna[1] + coluna[2] + 22,
                 ry + 18,
                 15,
                 DARKGRAY);

        Rectangle atualizar = {
            x + coluna[0] + coluna[1] + coluna[2] + coluna[3] + 8,
            ry + 8,
            coluna[4] - 16,
            18
        };
        Rectangle remover = {
            atualizar.x,
            ry + 28,
            coluna[4] - 16,
            18
        };

        if (GuiButton(atualizar, "Atualizar")) {
            produto p = app->estoque_atual.armazem[indice];
            strncpy(nome, p.nome, MAX_NOME_CLIENTE - 1);
            nome[MAX_NOME_CLIENTE - 1] = '\0';
            snprintf(id, 16, "%d", p.id);
            snprintf(quantidade, 16, "%d", p.quantidade);
            snprintf(posicao, 16, "%d", indice);
            *campo_edicao = 2;
            *modo_atualizacao = true;
        }

        if (GuiButton(remover, "Deletar")) {
            produto removido;
            if (est_remover(&app->estoque_atual, indice, &removido)) {
                strcpy(mensagem, "Produto deletado.");
                *modo_atualizacao = false;
                *campo_edicao = -1;
                nome[0] = '\0';
                id[0] = '\0';
                quantidade[0] = '\0';
                posicao[0] = '\0';
                int max_scroll = app->estoque_atual.tamanho > linhas_visiveis
                                     ? app->estoque_atual.tamanho - linhas_visiveis
                                     : 0;
                if (app->scroll_estoque > max_scroll) {
                    app->scroll_estoque = max_scroll;
                }
            } else {
                strcpy(mensagem, "Nao foi possivel deletar.");
            }
        }
    }
    EndScissorMode();

    if (mensagem[0] != '\0') {
        DrawText(mensagem, 590, 460, 16, RED);
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        return tela_anterior;
    }
    return TELA_ESTOQUE;
}

static Tela tela_devolucao(Aplicacao *app,
                           Tela tela_anterior,
                           char *nome,
                           char *id,
                           char *quantidade,
                           bool *editando_nome,
                           bool *editando_id,
                           bool *editando_quantidade,
                           char *mensagem) {
    desenhar_titulo("Devolução");

    if (botao_voltar()) {
        return tela_anterior;
    }

    desenhar_borda((Rectangle){36, 78, 470, 360}, 3, BLACK);

    desenhar_texto_caixa((Rectangle){58, 102, 426, 59},
                         "Nome do Produto",
                         nome,
                         MAX_NOME_CLIENTE,
                         editando_nome,
                         true);
    desenhar_texto_caixa((Rectangle){58, 161, 426, 59},
                         "ID",
                         id,
                         16,
                         editando_id,
                         true);
    desenhar_texto_caixa((Rectangle){58, 220, 426, 59},
                         "Quantidade",
                         quantidade,
                         16,
                         editando_quantidade,
                         true);

    if (GuiButton((Rectangle){164, 300, 206, 50}, "Inserir")) {
        produto devolvido = {0};
        devolvido.id = atoi(id);
        devolvido.quantidade = atoi(quantidade);
        strncpy(devolvido.nome, nome, MAX_NOME_CLIENTE - 1);
        devolvido.nome[MAX_NOME_CLIENTE - 1] = '\0';

        if (pilha_push(&app->devolucoes_atual, &devolvido)) {
            strcpy(mensagem, "Devolucao inserida.");
            nome[0] = '\0';
            id[0] = '\0';
            quantidade[0] = '\0';
        } else {
            strcpy(mensagem, "Nao foi possivel inserir.");
        }
    }

    if (GuiButton((Rectangle){164, 370, 206, 50},
                  "Atualizar Estoque")) {
        if (atualizar_estoque(&app->devolucoes_atual,
                              &app->estoque_atual)) {
            strcpy(mensagem, "Estoque atualizado.");
        } else {
            strcpy(mensagem, "Nao foi possivel atualizar.");
        }
    }

    Rectangle painel = {555, 78, 550, 540};
    desenhar_borda(painel, 3, BLACK);

    Rectangle cabecalho_devolucoes = {
        painel.x + 5,
        painel.y + 5,
        painel.width - 10,
        42
    };
    DrawRectangleLinesEx(cabecalho_devolucoes, 1,
                         (Color){150, 150, 150, 255});
    DrawLine((int)(cabecalho_devolucoes.x + 120),
             (int)cabecalho_devolucoes.y,
             (int)(cabecalho_devolucoes.x + 120),
             (int)(cabecalho_devolucoes.y + cabecalho_devolucoes.height),
             (Color){150, 150, 150, 255});
    DrawText("QTD",
             (int)cabecalho_devolucoes.x + 40,
             (int)cabecalho_devolucoes.y + 13,
             15,
             DARKGRAY);
    DrawText("PRODUTO",
             (int)cabecalho_devolucoes.x + 134,
             (int)cabecalho_devolucoes.y + 13,
             15,
             DARKGRAY);

    Rectangle area_devolucoes = {
        painel.x + 5,
        painel.y + 47,
        painel.width - 10,
        painel.height - 54
    };
    const int altura_linha = 44;
    const int linhas_visiveis = (int)(area_devolucoes.height / altura_linha);
    int total_devolucoes = app->devolucoes_atual.top + 1;
    int max_scroll_devolucoes = total_devolucoes > linhas_visiveis
                                    ? total_devolucoes - linhas_visiveis
                                    : 0;

    if (CheckCollisionPointRec(GetMousePosition(), area_devolucoes)) {
        app->scroll_devolucoes -= (int)GetMouseWheelMove();
    }
    if (app->scroll_devolucoes < 0) app->scroll_devolucoes = 0;
    if (app->scroll_devolucoes > max_scroll_devolucoes) {
        app->scroll_devolucoes = max_scroll_devolucoes;
    }

    BeginScissorMode((int)area_devolucoes.x,
                     (int)area_devolucoes.y,
                     (int)area_devolucoes.width,
                     (int)area_devolucoes.height);

    int linha;
    for (linha = 0; linha < linhas_visiveis; linha++) {
        int indice = app->devolucoes_atual.top -
                     app->scroll_devolucoes - linha;
        if (indice < 0) break;

        produto p = app->devolucoes_atual.dados[indice];
        int y = (int)area_devolucoes.y + linha * altura_linha;
        char texto_quantidade[16];
        snprintf(texto_quantidade, sizeof(texto_quantidade), "%d", p.quantidade);

        DrawRectangleLines((int)area_devolucoes.x,
                           y,
                           120,
                           altura_linha,
                           (Color){150, 150, 150, 255});
        DrawText(texto_quantidade,
                 (int)area_devolucoes.x + 50,
                 y + 14,
                 16,
                 DARKGRAY);

        DrawRectangleLines((int)area_devolucoes.x + 120,
                           y,
                           (int)area_devolucoes.width - 120,
                           altura_linha,
                           (Color){150, 150, 150, 255});
        DrawLine((int)area_devolucoes.x + 120, y,
                 (int)area_devolucoes.x + 120, y + altura_linha,
                 (Color){150, 150, 150, 255});
        DrawText(p.nome,
                 (int)area_devolucoes.x + 132,
                 y + 14,
                 16,
                 DARKGRAY);
    }
    EndScissorMode();

    if (mensagem[0] != '\0') {
        DrawText(mensagem, 58, 452, 15, RED);
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        Rectangle form = {36, 78, 470, 360};
        if (!CheckCollisionPointRec(GetMousePosition(), form)) {
            *editando_nome = false;
            *editando_id = false;
            *editando_quantidade = false;
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        return tela_anterior;
    }
    return TELA_DEVOLUCAO;
}

int main(void) {
    mercado m;
    estoque e;
    devolucoes d;

    if (!mercado_init(&m) || !est_init(&e) || !pilha_init(&d)) {
        return 1;
    }

    const int largura = 1140;
    const int altura = 700;

    Aplicacao app = {0};
    app.mercado_atual = m;
    app.estoque_atual = e;
    app.devolucoes_atual = d;
    Tela tela = TELA_MENU;

    char nome_cliente[MAX_NOME_CLIENTE] = "";
    int caixa_destino = 0;
    bool editando_cliente = false;

    char nome_produto[MAX_NOME_CLIENTE] = "";
    char id_produto[16] = "";
    char quantidade_produto[16] = "";
    char posicao_produto[16] = "";
    int campo_estoque = -1;
    bool modo_atualizacao_estoque = false;

    char nome_devolucao[MAX_NOME_CLIENTE] = "";
    char id_devolucao[16] = "";
    char quantidade_devolucao[16] = "";
    bool editando_nome_devolucao = false;
    bool editando_id_devolucao = false;
    bool editando_quantidade_devolucao = false;

    char mensagem_cliente[128] = "";
    char mensagem_estoque[128] = "";
    char mensagem_devolucao[128] = "";

    InitWindow(largura, altura, "Supermercado");
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        Tela nova_tela = tela;

        BeginDrawing();
        ClearBackground(RAYWHITE);

        if (app.modal_atendimento) {
            desenhar_modal_atendimento(&app);
        } else if (tela == TELA_MENU) {
            nova_tela = tela_menu();
        } else if (tela == TELA_CAIXAS) {
            nova_tela = tela_caixas(&app, TELA_MENU);
        } else if (tela == TELA_CLIENTES) {
            nova_tela = tela_clientes(&app,
                                      TELA_CAIXAS,
                                      nome_cliente,
                                      &caixa_destino,
                                      &editando_cliente,
                                      mensagem_cliente);
        } else if (tela == TELA_ESTOQUE) {
            nova_tela = tela_estoque(&app,
                                     TELA_MENU,
                                     nome_produto,
                                     id_produto,
                                     quantidade_produto,
                                     posicao_produto,
                                     &campo_estoque,
                                     &modo_atualizacao_estoque,
                                     mensagem_estoque);
        } else if (tela == TELA_DEVOLUCAO) {
            nova_tela = tela_devolucao(&app,
                                       TELA_MENU,
                                       nome_devolucao,
                                       id_devolucao,
                                       quantidade_devolucao,
                                       &editando_nome_devolucao,
                                       &editando_id_devolucao,
                                       &editando_quantidade_devolucao,
                                       mensagem_devolucao);
        }

        EndDrawing();
        tela = nova_tela;
    }

    CloseWindow();

    return 0;
}