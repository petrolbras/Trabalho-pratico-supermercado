# ATP de Projeto de Algoritmos

Grupo - Megabrain

A biblioteca gráfica usada foi a RAYLIB, mais especificadamente o módulo completementar RAYGUI (este tendo como função a implementação de interfaces gráficas do usuário (GUI))

## Para instalar o programa siga estes passos:

    1 - Para compilar os arquivos base -> make;

    2 - Para rodar o arquivo criado -> make run;

    3 - Para limpar -> make clean.

# Introdução do projeto

O presente projeto é uma implementação da lógica de atendimento de caixas de supermercado, estoque e devolução. Como diz a descrição do trabalho prático no moodle: "Supermercado com N caixas - Filas dos caixas; estoque numa lista; devoluções numa pilha. Escolha gulosa de fila e redistribuição dos clientes quando um caixa fecha."

Aqui, nós utilizamos a linguagem C para fazer tal implementação, separando, originalmente, cada lógica em três pastas principais contendo: onde usamos listas ligadas, pilhas e filas. Agora, o projeto não possui três pastas, e sim uma aglutinação de todos os conteúdos implantados anteriormente numa lógica só, sem separar em múltiplos arquivos repetitivos, o que demonstra a evolução do projeto e sua finalização.

# Exemplos de uso

- Exemplo 1

    Estoque criado e iniciado -> produto p1 é criado com id = 1, quantidade = 50 e nome = "Arroz" -> produto p1 é inserido -> busco o produto por id -> atualizo sua quantidade para 45.

- Exemplo 2

    Crio a pilha de devoluções -> Crio um produto com id = 3, quantidade = 2, nome = "Arroz" -> dou um push do produto para a pilha de devoluções -> dou um pop no último item que já estava na pilha -> ele volta para o estoque

- Exemplo 3

    Inicio um mercado -> abro 2 caixas -> crio dois clientes, um chamado "Joao" e o outro "Pedro" -> dou um enqueue nos dois, cada um em um caixa diferente -> Atendo o caixa 1 (Onde estava joao) e fecho o caixa 2 (onde estava maria) -> uso a função de redistribuição gulosa, assim maria vai para o caixa 1

# Complexidade das Operações (Big-O)

Aqui está a análise das operações implementadas em cada estrutura de dados do projeto, separando por lógica de estoque, devolução, filas e redistribuição gulosa dos clientes.

## 1. Estoque - Lista ligada sequencial (Arquivos: lista.h/lista.c)

Representa o estoque de produtos em um vetor fixo (armazem[MAX_ARMAZEM]) com contador tamanho (n produtos armazenados).

Operações:

    est_init -> O(1) - Apenas faz uma atribuição.

    est_cheio -> O(1) - Apenas retorna uma comparação.

    est_remover -> O(n) - Itera na lista uma vez.

    est_insert -> O(n) - Itera na lista uma vez.

    est_buscar -> O(n) - Itera na lista uma vez.

    est_atualizar_quantidade -> O(n) - Itera na lista uma vez.


## 2. Devoluções - Lista ligada com comportamento de pilha (Arquivos: pilha.h/pilha.c)

Representa os produtos devolvidos seguindo o comportamento LIFO (Last in, first out) sobre um vetor fixo (dados[MAX_DADOS]) com índice "top" (elemento mais cedo colocado). E o índice top contribui muito para que a complexidade seja constante e não linear.

Operações:

    pilha_push -> O(1) - Não precisa de iterações, só adiciona no top.

    pilha_pop -> O(1) - Mesma coisa do push, neste caso ele salva o item removido e decrementa top.

    pilha_topo -> O(1) - Apenas faz uma atribuição.

    pilha_vazio -> O(1) - Faz uma comparação.

    pilha_cheia -> O(1) - Faz uma comparação.

    pilha_tamanho -> O(1) - Apenas retorna uma soma.


## 3. Filas dos Caixas - Lista ligada com comportamento de Fila Circular (Arquivos: fila.h/fila.c)

Representa a fila de clientes de cada caixa usando o comportamento FIFO (First In, first Out) de forma circular (clientes[MAX_CLIENTES_FILA]) com índices de "inicio", "fim" e contador tamanho, com n clientes na fila. O uso da fila circular evita deslocamentos O(n) na remoção para O(1).

Operações:

    fila_isfull -> O(1) - Apenas retorna uma comparação.
    
    fila_vazia -> O(1) - Apenas retorna uma comparação.

    fila_enqueue -> O(1) - Apenas atribui na posição "fim" o argumento "Cliente" passado e delimita um novo fim.

    fila_dequeue -> O(1) - Salva o removido e "pula" o elemento que está a mais tempo.

    fila_top -> O(1) - Apenas faz uma atribuição.

    fila_tamanho -> O(1) - Faz um retorno apenas.

## 4. Supermercado e Caixas - Redistribuição gulosa dos clientes (Arquivos: mercado.h/mercado.c)

Gerencia o conjunto de N caixas e a redistribuição gulosa de X clientes provenientes de caixas fechados armazenados temporariamente em um vetor auxiliar AUX.

Operações:

    mercado_init -> O(n^2) -> faz duas iterações uma em cima da outra em uma das horas, então tomamos ela como a operação preponderante.

    fechar_caixa -> O(1) - Apenas faz uma atribuição.

    abrir_caixa -> O(1) - Apenas faz uma atribuição.

    atender_caixa -> O(1) - Apenas faz um dequeue (que é O(1))

    caixa_fechado -> O(1) - Apenas faz um retorno.

    caixa_tem_clientes -> O(1) - Apenas faz uma comparação

    redistribuicao_gulosa_caixas: 
        1. Pré-checagem -> O(n) - Faz uma iteração apenas.
        2. Coleta para o vetor auxiliar -> O(n + x) - Faz uma iteração for e possui um while que soma pois pega apenas os clientes reais (ignora posições vazias).
        3. Redistribuição gulosa -> O(n * x) - Aqui é multiplicação pois é tem um for completo para cada while, independente de ser posição vazia ou não.

    Portanto, a redistribuição gulosa tem, simplificando, O(N * X) quando há clientes para redistribuir, e é O(n) se não tiver

# O que cada integrante fez

Pietro Gouvêa Reple: Contribuição quase que integral na produção do código, pesquisei exemplos de códigos correlatos em todas as revisões bibliográficas, revisei textos de outros membros para a revisão bibliográfica (diversos), fiz os protótipos das funções e suas respectivas entradas e saídas e cheguei a fazer um dos exemplos à mão (mais precisamente da primeira revisão). Além de ter guiado a inteligência artificial copilot para a implementação da interface gráfica

Enzo Yamashita: Na primeira revisão bibliografia realizei pesquisas base para o trabalho incluindo listas, pilhas e filas, escrevendo sobre os temas, além de ir atrás das funções e seus custos, ajudei levemente na organização em alguns trechos, já na segunda revisão fiz a pesquisa mais pesquisas sobre o projeto, entretanto mais aprofundadas, escrevi sobre um dos códigos relacionados e outras pequenas ajudas em organização e formação, já na terceira acabei por enviar pesquisar para meu grupo, ajudei na divisão de tarefas e peguei pra tentar entender melhor o assunto, já no código geral ajudei de forma mais teórica dando ideias de estruturas e formas de fazer certos trechos

Patrícia Nicodemos: Durante todas as etapas do projeto, fez a parte de explicar/compreender o problema, fez uma parte da tabela de aplicação prática e o tópico que mudou durante a entrega.
Contribuiu  com as revisões bibliográficas e na formatação de referências. 
Pesquisou artigos e vídeos que poderiam ajudar no projeto, e por fim fez a interface gráfica do projeto junto a Analice.

Analice Jacinto: Na revisão bibliográfica 1, eu realizei algumas pesquisas para realização do trabalho geral; cuidei da formatação do texto, tabela, parágrafos, linhas, estrutura e formatação ABNT, formatação das referências; ajudei a organizar e planejar o trabalho, além de dividir as tarefas da revisão bibliográfica com o grupo; e revisei os textos, estruturei as pesquisas para o formato de trabalho. Na revisão bibliográfica 2, fiz o desenvolvimento 3, exceto o 3.1; e direcionei o grupo, formatei todas as referências, formatei o trabalho todo e dei suporte pro grupo. Na revisão bibliográfica 3, juntei todos os arquivos e os organizei, revisei e formatei tudo em ABNT, revisei os textos, imagens e tabelas, analisei um dos códigos correlatos, desenvolvi ideias para a partes de filas, fiz a pesquisa aprofundada de filas, em foco no conceito e operações, depois dicionei a pesquisa de custos que o Enzo havia realizado, interligando as operações com seus respectivos custos. Por fim, contribui com a ideia da utilização da fila circular no código e contribui no desenvolvimento do mercado.c. Eu também testei o código e revisei ele, além de elaborar o design da interface gráfica junto com a Patrícia.

Arthur Eliezer: Fez os designs de todas as revisões bibliográficas exceto a primeira, além de contribuir no desenvolvimento da seção "O que mudou desde a entrega anterior" da revisão bibliográfica 2.


