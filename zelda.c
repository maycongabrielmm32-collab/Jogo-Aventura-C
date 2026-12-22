//NOME: MAYCON GABRIEL ALVES DA SILVA
#include "raylib.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

//Largura e altura da janela durante o jogo inteiro
#define LARGURA 900
#define ALTURA 550

// =====================================================================
//  TELA ADAPTAVEL (RESOLUCAO VIRTUAL)
//  O jogo continua sendo desenhado em 900x550. A imagem final e
//  redimensionada proporcionalmente para a janela/monitor.
// =====================================================================
RenderTexture2D telaVirtual;
Rectangle areaTela = {0};
float escalaTela = 1.0f;

// Calcula a area onde o jogo sera exibido, mantendo a proporcao 900x550.
void atualizarAreaTela(void){
    float escalaX = (float)GetScreenWidth() / (float)LARGURA;
    float escalaY = (float)GetScreenHeight() / (float)ALTURA;
    escalaTela = (escalaX < escalaY) ? escalaX : escalaY;

    float largura = LARGURA * escalaTela;
    float altura = ALTURA * escalaTela;

    areaTela = (Rectangle){
        (GetScreenWidth() - largura) / 2.0f,
        (GetScreenHeight() - altura) / 2.0f,
        largura,
        altura
    };
}

// Converte a posicao real do mouse para as coordenadas internas 900x550.
// Assim, botoes e cliques continuam alinhados mesmo em tela cheia.
Vector2 obterMouseVirtual(void){
    atualizarAreaTela();
    Vector2 mouse = GetMousePosition();
    return (Vector2){
        (mouse.x - areaTela.x) / escalaTela,
        (mouse.y - areaTela.y) / escalaTela
    };
}

// Substitui BeginDrawing: todo o jogo e desenhado na textura virtual.
void iniciarDesenhoVirtual(void){
    if(IsKeyPressed(KEY_F11)) ToggleFullscreen();
    atualizarAreaTela();
    BeginTextureMode(telaVirtual);
}

// Substitui EndDrawing: apresenta a textura virtual centralizada na janela.
void finalizarDesenhoVirtual(void){
    EndTextureMode();

    BeginDrawing();
    ClearBackground(BLACK); // barras laterais/superiores quando a proporcao divergir

    DrawTexturePro(
        telaVirtual.texture,
        (Rectangle){0, 0, (float)LARGURA, (float)-ALTURA},
        areaTela,
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    EndDrawing();
}

typedef struct {
    char nome[21];
    int vida;
    int danoespada;
    int defesa;

    //coordenadas do link na tela
    float x;
    float y;

} Personagem;

// MATRIZ DO PROTAGONISTA - jovem aventureiro com espada e escudo
int spriteLink[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,6,0},
    {0,0,0,0,0,3,3,3,3,3,3,0,0,0,6,0},
    {0,0,0,0,3,3,3,3,3,3,3,3,0,0,6,0},
    {0,0,0,0,3,3,3,3,3,3,3,3,0,0,6,0},
    {0,0,0,0,3,2,2,2,2,2,2,3,0,0,6,0},
    {0,0,0,0,0,2,5,2,2,5,2,0,0,0,6,0},
    {0,0,0,0,0,2,2,2,2,2,2,0,0,0,6,0},
    {0,0,0,0,0,0,2,2,2,2,0,0,0,0,6,0},
    {0,0,7,7,7,1,1,1,1,1,1,1,0,5,5,5},
    {0,0,7,6,7,1,1,1,1,1,1,1,0,2,5,0},
    {0,0,7,6,7,1,1,1,1,1,1,1,2,2,5,0},
    {0,0,0,7,0,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,0,5,5,5,5,5,5,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0},
    {0,0,0,0,0,4,4,0,0,4,4,0,0,0,0,0},
    {0,0,0,0,0,4,4,0,0,4,4,0,0,0,0,0}
};

typedef enum {
    SAIR,
    MENU,
    CRIAR_PERSONAGEM,
    INTRO_QUARTO,
    JOGO,
    GAME_OVER,
    CREDITOS,
    INSTRUCOES,
    OPCOES
} EstadoJogo;

// =====================================================================
//  DIFICULDADE (muda apenas os atributos iniciais do Link)
// =====================================================================
typedef struct {
    const char *nome;
    int vida;
    int defesa;
    int ataque;
} Dificuldade; //struct para dificultade

#define NUM_DIFICULDADES 3

const Dificuldade dificuldades[NUM_DIFICULDADES] = { // pega os dados da struct dificuldade
    // nome     vida defesa ataque
    { "FÁCIL",   115,   6,   12 },
    { "NORMAL",  100,   5,   10 },
    { "DIFÍCIL",  90,   4,   10 }
};

int dificuldadeAtual = 1; // comeca em NORMAL

//CENAS PARA CUTSCENE QUARTO
#define TOTAL_CENAS 4

Texture2D cenasIntro[TOTAL_CENAS];

void carregarIntro(){

    cenasIntro[0] = LoadTexture("assets/intro/cena1_link_dormindo.png");
    cenasIntro[1] = LoadTexture("assets/intro/cena2_avo_entrando.png");
    cenasIntro[2] = LoadTexture("assets/intro/cena3_conversa.png");
    cenasIntro[3] = LoadTexture("assets/intro/cena4_link_acordando.png");

}

void descarregarIntro(){

    for(int i = 0; i < TOTAL_CENAS; i++){
        UnloadTexture(cenasIntro[i]);
    }

}

// =====================================================================
//  MUSICAS
// =====================================================================
typedef enum {
    MUSICA_MENU,
    MUSICA_CASA,     // quarto, sala e introducao
    MUSICA_VILA,
    MUSICA_RUINAS,
    MUSICA_BOSS,
    MUSICA_CREDITOS,
    MUSICA_GAMEOVER,
    NUM_MUSICAS // ja defino a quantidade de musicas aqui - 7.
} IdMusica;

const char *arquivosMusica[NUM_MUSICAS] = { //const nao permite que seja alterado. o ponteiro aponta para a frase inteira na posicao do vetor
    "assets/musica/menu.ogg",
    "assets/musica/casa.ogg",
    "assets/musica/vila.ogg",
    "assets/musica/ruinas.ogg",
    "assets/musica/boss.ogg",
    "assets/musica/creditos.ogg",
    "assets/musica/gameover.ogg"
};

#define VOLUME_MUSICA 0.5f // de 0.0 ate 1.0, que seria de 0% a 100%

Music musicas[NUM_MUSICAS] = {0}; // Propria Raylib possui o tipo musica
int musicaAtual = -1; // -1 = nenhuma tocando

void carregarMusicas(void){
    for(int i = 0; i < NUM_MUSICAS; i++){
        if(!FileExists(arquivosMusica[i])){
            TraceLog(LOG_WARNING, "Musica NAO encontrada: %s", arquivosMusica[i]);
            continue;//pula o restante da repeticao e passa para proxima
        }
        musicas[i] = LoadMusicStream(arquivosMusica[i]);
        SetMusicVolume(musicas[i], VOLUME_MUSICA);
    }
}

void pararMusica(void){
    if(musicaAtual >= 0 && musicas[musicaAtual].frameCount > 0) //framecount significa se a musica foi carregada com sucesso
        StopMusicStream(musicas[musicaAtual]);  //funcao para parar a musica
    musicaAtual = -1;
}

// chamar em todo loop, uma vez por frame: troca a musica se precisar
void tocarMusica(int qual){

    if(qual != musicaAtual){
        pararMusica();
        musicaAtual = qual;
        if(musicas[qual].frameCount > 0) PlayMusicStream(musicas[qual]); // se foi carregado corretamente comeca a tocar a musica
    }

    if(musicas[qual].frameCount > 0) UpdateMusicStream(musicas[qual]); // UpdateMusicStream - funcao para continuar processando a musica
}

void descarregarMusicas(void){
    pararMusica();
    for(int i = 0; i < NUM_MUSICAS; i++)
        if(musicas[i].frameCount > 0) UnloadMusicStream(musicas[i]);
}

void esperarSoltarMouse() {
    while (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && !WindowShouldClose()) {
        PollInputEvents(); //processa as entradas, no caso o clique do mouse
        if(musicaAtual >= 0) tocarMusica(musicaAtual); //aqui como chamei outra funcao, é pra manter a msc tocando
    }
}

EstadoJogo mostrarmenu(){

    if (FileExists("assets/fundo.png")) {
        TraceLog(LOG_INFO, "O arquivo foi encontrado!");
    } else {
        TraceLog(LOG_ERROR, "O arquivo NAO existe nesse caminho!");
    }
    Texture2D fundo = LoadTexture("assets/fundo.png");

    const char *opcoes[] = { "JOGAR", "INSTRUCOES", "OPCOES", "SAIR" };
    //char * ponteiro para caracter, usado pra string, aponta para a frase inteira guardada na memoria.
    //const indica para nao modificar o conteudo da string

    int selecionado = -1;
    //variavel para detectar se o mouse esta em algum botao do vetor

    while (!WindowShouldClose()){    //enquanto minha janela estiver aberta

        tocarMusica(MUSICA_MENU); //vai para funcao com valor 0
        Vector2 mouse = obterMouseVirtual(); // - obterMouseVirtual()- funcao de retornar a posicao do mouse na tela
        //tipo vector2 de x e y
        selecionado = -1;

        for (int i = 0; i < 4; i++){
            Rectangle botao = { 325, 220 + i * 65, 250, 50 };
            //horizontal, vertical(posiciona com 65 pixel de diferenca), largura, altura
            if (CheckCollisionPointRec(mouse, botao)){
                //checa se minha variavel mouse, esta sobre o botao:
                selecionado = i;
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){ //IsMouseButtonPressed(MOUSE_BUTTON_LEFT funcao para identificar se clicou
                    if (i == 0){
                        TraceLog(LOG_INFO, "JOGAR selecionado!");
                        esperarSoltarMouse();
                        UnloadTexture(fundo);
                        return CRIAR_PERSONAGEM;
                    }
                    if (i == 1){
                        TraceLog(LOG_INFO, "INSTRUCOES selecionadas!");
                        esperarSoltarMouse();
                        UnloadTexture(fundo);
                        return INSTRUCOES;
                    }
                    if (i == 2){
                        TraceLog(LOG_INFO, "OPCOES selecionadas!");
                        esperarSoltarMouse();
                        UnloadTexture(fundo);
                        return OPCOES;
                    }
                    if (i == 3){
                        TraceLog(LOG_INFO, "SAIR selecionado!");
                        UnloadTexture(fundo);
                        return SAIR;
                    }
                }
            }
        }

        //parte para desenhar as opcoes na tela:

        iniciarDesenhoVirtual();

        ClearBackground(BLACK);
        DrawTexturePro(
            fundo,
            (Rectangle){0, 0, fundo.width, fundo.height},
            (Rectangle){0, 0, LARGURA, ALTURA},
            (Vector2){0, 0},
            0.0f,
            WHITE
        );
        //upa o meu fundo

        DrawText("ELYSANDRA", (LARGURA - MeasureText("ELYSANDRA", 42)) / 2, 85, 42, GOLD);
        //coordenadas x, y, tamanho e cor
        DrawText("O CORAÇÃO DA ESSÊNCIA", (LARGURA - MeasureText("O CORAÇÃO DA ESSÊNCIA", 25)) / 2, 145, 25, RAYWHITE);

        for (int i = 0; i < 4; i++){

            Rectangle botao = { 325, 220 + i * 65, 250, 50 };

            //aqui e quase um if else compactado
            Color fundo = (selecionado == i)
                ? GOLD
                : (Color){40, 80, 60, 255};
            //se selecionado, fica dourado, se nao, verde

            Color texto = (selecionado == i)
                ? DARKGREEN
                : RAYWHITE;
            //mesma coisa aqui

            DrawRectangleRec(botao, fundo);
            //retangulo, e abaixo o contorno do retangulo
            //2 define a espessura e dps a cor do contorno
            DrawRectangleLinesEx(botao, 2, GOLD);

            int tamanho = MeasureText(opcoes[i], 22);
            //formula para centralizar o texto dos botoes
            DrawText(
                opcoes[i],
                (int)(botao.x + (botao.width - tamanho) / 2),
                (int)(botao.y + 14),
                22,
                texto
            );
        }

        DrawText("Use o mouse para selecionar", 290, 510, 18, LIGHTGRAY);

        finalizarDesenhoVirtual();
    }
    UnloadTexture(fundo);

    return SAIR;

}

// desenha um botao e devolve true quando ele for clicado
bool botaoClicado(Rectangle botao, const char *texto, bool marcado){

    bool sobre = CheckCollisionPointRec(obterMouseVirtual(), botao); // verifica se o mouse esta sobre o botao
    bool destaque = sobre || marcado; // da destaque se for clicado, ou se estiver sobre ele

    DrawRectangleRec(botao, destaque ? GOLD : (Color){40, 80, 60, 255}); // ? - se verdadeiro destaca gold, se nao, a outra cor
    DrawRectangleLinesEx(botao, 2, GOLD); // 2 - é a expessura

    DrawText(texto,
             (int)(botao.x + (botao.width - MeasureText(texto, 22)) / 2),
             (int)(botao.y + (botao.height - 22) / 2),
             22, destaque ? DARKGREEN : RAYWHITE); // pega a posicao do botao x e y, divide por 2 e centraliza o texto

    return sobre && IsMouseButtonPressed(MOUSE_BUTTON_LEFT); // se estiver sobre e for clicado, retorna true
}

// fundo do menu escurecido, com um painel e o titulo
void desenharPainel(Texture2D fundo, const char *titulo){

    DrawTexturePro( //funcao para carregar o fundo da imagem
        fundo,
        (Rectangle){0, 0, fundo.width, fundo.height},
        (Rectangle){0, 0, LARGURA, ALTURA},
        (Vector2){0, 0},
        0.0f,
        WHITE
    );

    DrawRectangle(60, 25, 780, 500, (Color){20, 25, 40, 235}); //desenha o retangulo x, y, largura, altura
    DrawRectangleLinesEx((Rectangle){60, 25, 780, 500}, 3, GOLD); // desenha o contorno dele
    DrawText(titulo, (LARGURA - MeasureText(titulo, 34)) / 2, 40, 34, GOLD); // MeasureText - funcao indicando quantos pixels de largura um texto ocupa
}

EstadoJogo mostrarInstrucoes(void){

    Texture2D fundo = LoadTexture("assets/fundo.png");
    EstadoJogo proximo = SAIR;

    // linhas que comecam com '#' sao subtitulos
    const char *linhas[] = {
        "#COMO JOGAR",
        "Ande com WASD ou SETAS. Aperte ENTER para conversar e usar portas.",
        "Saia de casa, cruze Valedouro, entre no Santuário e vença Noxar.",
        "Fale com o povo de Valedouro: o guardião pode dar um escudo (+5 defesa).",
        "#COMBATE",
        "Chegue perto de um inimigo para iniciar a batalha, que é por turnos.",
        "Clique em ATACAR (ou ENTER). Você ataca primeiro, depois o inimigo.",
        "Seu ataque tira vida direto do inimigo.",
        "O dano que você recebe é reduzido pela sua defesa.",
        "Cada ataque tem 30% de chance de errar (35% na luta contra Noxar).",
        "A vida NÃO se recupera entre as batalhas. A defesa não se gasta.",
        "Se a sua vida chegar a zero: GAME OVER."
    };
    int total = sizeof(linhas) / sizeof(linhas[0]); //para descobrir quantos elementos há no vetor - tamanhototal ocupado / tamanho de cada elemento

    while(!WindowShouldClose()){

        tocarMusica(MUSICA_MENU);

        iniciarDesenhoVirtual(); // comeca a desenhar a tela
        ClearBackground(BLACK);
        desenharPainel(fundo, "INSTRUCOES");

        int y = 92;
        for(int i = 0; i < total; i++){
            if(linhas[i][0] == '#'){ //se for subtitulo desenha dessa forma:
                y += 6;
                DrawText(linhas[i] + 1, 90, y, 22, GOLD); // o + 1 ignora o #, 90 é o x, 22 tamanho fonte, cor
                y += 32;
            }
            else{
                DrawText(linhas[i], 90, y, 18, WHITE);
                y += 27;
            } // vou aumentando o y para que os textos n fiquem um em cima do outro
        }

        bool voltar = botaoClicado((Rectangle){375, 468, 150, 42}, "VOLTAR", false);

        finalizarDesenhoVirtual();

        if(voltar || IsKeyPressed(KEY_ESCAPE)){ //se voltar for true ou pressionar esc
            esperarSoltarMouse();
            proximo = MENU;
            break;
        }
    }

    UnloadTexture(fundo);
    return proximo;
}

EstadoJogo mostrarOpcoes(void){

    Texture2D fundo = LoadTexture("assets/fundo.png");
    EstadoJogo proximo = SAIR;

    while(!WindowShouldClose()){

        tocarMusica(MUSICA_MENU);

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);
        desenharPainel(fundo, "OPCOES");

        DrawText("DIFICULDADE", (LARGURA - MeasureText("DIFICULDADE", 22)) / 2, 105, 22, RAYWHITE);
        // desenhar o texto centralizado horizontal na tela

        for(int i = 0; i < NUM_DIFICULDADES; i++){
            Rectangle botao = { 180 + i * 190, 145, 160, 50 };
            if(botaoClicado(botao, dificuldades[i].nome, i == dificuldadeAtual)) // se for true muda a dificuldade, o ultimo esta passando uma comparacao
                dificuldadeAtual = i;
        }

        const Dificuldade *d = &dificuldades[dificuldadeAtual]; //o meu d aponta para o endereco de memoria na posicao q tiver dificuldade

        DrawText("ATRIBUTOS INICIAIS DO HERÓI",
                 (LARGURA - MeasureText("ATRIBUTOS INICIAIS DO HERÓI", 22)) / 2,
                 235, 22, GOLD);
        DrawRectangleLines(300, 270, 300, 130, GOLD);
        DrawText(TextFormat("VIDA:    %d", d->vida), 370, 288, 24, GREEN);
        DrawText(TextFormat("DEFESA:  %d", d->defesa), 370, 323, 24, SKYBLUE);
        DrawText(TextFormat("ATAQUE:  %d", d->ataque), 370, 358, 24, ORANGE);

        //desenho na tela a dificuldade que foi selecionada, e os valores do vetor

        bool voltar = botaoClicado((Rectangle){375, 450, 150, 45}, "VOLTAR", false);

        finalizarDesenhoVirtual();

        if(voltar || IsKeyPressed(KEY_ESCAPE)){ //mesmo trecho se o botao voltar retornar true, volto para o menu
            esperarSoltarMouse();
            proximo = MENU;
            break;
        }
    }

    UnloadTexture(fundo);
    return proximo;
}

EstadoJogo jogar(Personagem *personagem){

    if (FileExists("assets/digitarnome.png")) {
        TraceLog(LOG_INFO, "O arquivo foi encontrado!");
    } else {
        TraceLog(LOG_ERROR, "O arquivo NAO existe nesse caminho!");
    }
    Texture2D fundo = LoadTexture("assets/digitarnome.png");

    const char *opcoes[] = { "OK", "VOLTAR" };

    char nome[21] = ""; //cria a string vazia:
    int letras = 0;
    int selecionado = -1; //se nao estiver sobre nenhum botao

   while (!WindowShouldClose()){

        tocarMusica(MUSICA_MENU);

        Vector2 mouse = obterMouseVirtual();
        selecionado = -1;

        // Captura os caracteres digitados pelo teclado
        int tecla = GetCharPressed();

        while (tecla > 0) {
            if (tecla >= 32 && tecla <= 125 && letras < 21 - 1) { //aqui é pra verificar se esta dentro da tabela ASCII
                nome[letras] = (char)tecla;
                letras++;
                nome[letras] = '\0';
            }
            tecla = GetCharPressed(); // quando nao ha nada pressionado, retorna 0
        }

        if (IsKeyPressed(KEY_BACKSPACE) && letras > 0) {
            letras--;
            nome[letras] = '\0';
        }

        Rectangle botao[2] = {
            { 355, 347, 90, 110 },
            { 468, 417, 149, 43 }
        };

        for (int i = 0; i < 2; i++){

                if (CheckCollisionPointRec(mouse, botao[i])){ // se o meu mouse estiver sobre o botao
                    selecionado = i;
                    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                        if (i == 0){
                            if (letras > 0) {
                                strcpy(personagem->nome, nome); //copiei o que digitei e armazenei na struct do link

                                // atributos conforme a dificuldade escolhida
                                personagem->vida = dificuldades[dificuldadeAtual].vida;
                                personagem->danoespada = dificuldades[dificuldadeAtual].ataque;
                                personagem->defesa = dificuldades[dificuldadeAtual].defesa;
                                //posicao inicial do link
                                personagem->x = 640;
                                personagem->y = 250;

                                TraceLog(LOG_INFO, "Personagem criado: %s", personagem->nome);
                                TraceLog(LOG_INFO, "OK selecionado!");

                                esperarSoltarMouse();
                                UnloadTexture(fundo);
                                return INTRO_QUARTO;
                            }
                        }
                        if (i == 1){
                            TraceLog(LOG_INFO, "VOLTAR selecionado!");
                            esperarSoltarMouse();
                            UnloadTexture(fundo);
                            return MENU;
                        }

                }
            }

        }

        iniciarDesenhoVirtual();

        ClearBackground(BLACK);
        DrawTexturePro(   //carrega a imagem selecionada nessa funcao
            fundo,
            (Rectangle){0, 0, fundo.width, fundo.height},
            (Rectangle){0, 0, LARGURA, ALTURA},
            (Vector2){0, 0},
            0.0f,
            WHITE
        );

        DrawText("NOME DO HEROI", 355, 88, 22, GOLD);
        DrawRectangle(358, 204, 261, 61, (Color){40, 80, 60, 255});
        DrawRectangleLines(358, 204, 261, 61, GOLD);

        DrawText(nome, 373, 222, 22, WHITE);

        for (int i = 0; i < 2; i++){

            Color corfundo = (selecionado == i) ? GOLD : (Color){40, 80, 60, 255};

            Color texto = (selecionado == i) ? DARKGREEN : RAYWHITE;

            DrawRectangleRec(botao[i], corfundo);
            DrawRectangleLinesEx(botao[i], 2, GOLD);

            int tamanho = MeasureText(opcoes[i], 22);
            DrawText(
                opcoes[i],
                (int)(botao[i].x + (botao[i].width - tamanho) / 2),
                (int)(botao[i].y + 14),
                22,
                texto
            );
            //desenhei os retangulos e centralizei as opcoes

        }

        DrawText("Use o mouse para selecionar", 290, 510, 18, LIGHTGRAY);

        finalizarDesenhoVirtual();
    }

    UnloadTexture(fundo);
    return SAIR;
}

// =====================================================================
//  SPRITES DOS NPCS, INIMIGOS E BOSS (matrizes 16x16, igual ao Link)
//  0 = vazio | 1 a 5 = cores da paleta de cada personagem
// =====================================================================

// MORADOR DE VALEDOURO (ponte): 1 chapeu, 2 pele, 3 barba, 4 roupa simples, 5 olhos/cinto
int spriteAldeao[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,1,1,0,0,0},
    {0,0,0,0,0,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,0,2,2,5,2,2,5,2,2,0,0,0,0},
    {0,0,0,0,0,3,2,2,2,2,3,0,0,0,0,0},
    {0,0,0,0,0,3,3,3,3,3,3,0,0,0,0,0},
    {0,0,0,0,4,4,3,3,3,3,4,4,0,0,0,0},
    {0,0,0,4,4,4,4,3,3,4,4,4,4,0,0,0},
    {0,0,0,2,4,4,4,4,4,4,4,4,2,0,0,0},
    {0,0,0,0,4,5,5,5,5,5,5,4,0,0,0,0},
    {0,0,0,0,0,4,4,4,4,4,4,0,0,0,0,0},
    {0,0,0,0,0,5,5,0,0,5,5,0,0,0,0,0},
    {0,0,0,0,0,5,5,0,0,5,5,0,0,0,0,0}
};

// GUARDIAO DE VALEDOURO: 1 elmo/armadura, 2 pele, 3 escudo, 4 detalhe dourado, 5 olhos/botas
int spriteGuardia[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0},
    {0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0},
    {0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0},
    {0,0,0,0,1,2,5,2,2,5,2,1,0,0,0,0},
    {0,0,0,0,1,1,2,2,2,2,1,1,0,0,0,0},
    {0,0,0,0,0,1,1,2,2,1,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,4,4,1,1,1,0,0,0,0},
    {0,0,0,1,1,1,1,1,1,3,3,3,3,3,0,0},
    {0,0,0,2,1,1,1,1,1,3,4,4,4,3,0,0},
    {0,0,0,0,1,4,4,4,4,3,3,4,3,3,0,0},
    {0,0,0,0,1,1,1,1,1,1,3,3,3,0,0,0},
    {0,0,0,1,1,1,1,1,1,1,1,3,0,0,0,0},
    {0,0,0,0,0,5,5,0,0,5,5,0,0,0,0,0}
};

// GRUK, O SAQUEADOR (1o inimigo): 1 pele, 2 couro, 3 olhos, 4 clava, 5 presas, 6 espinhos
int spriteGoblin[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,6,4,4,6},
    {0,0,0,0,0,0,0,0,0,0,0,0,4,4,4,0},
    {0,0,0,0,0,0,0,0,0,0,0,0,6,4,6,0},
    {0,0,0,0,0,1,1,1,1,1,0,0,0,4,0,0},
    {0,1,1,1,1,1,1,1,1,1,1,0,0,4,0,0},
    {0,0,1,1,1,3,1,1,1,3,1,0,0,4,0,0},
    {0,0,0,0,1,1,1,1,1,1,1,0,0,4,0,0},
    {0,0,0,0,1,5,1,1,1,5,1,0,0,4,0,0},
    {0,0,0,1,1,2,2,2,2,2,2,1,1,1,0,0},
    {0,0,1,1,2,2,2,6,2,2,2,1,1,1,0,0},
    {0,0,1,1,2,2,2,2,2,2,2,1,1,0,0,0},
    {0,0,1,0,0,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,0,0,2,6,2,2,6,2,0,0,0,0,0},
    {0,0,0,0,0,2,2,2,2,2,2,0,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,1,1,1,0,0,0,0}
};

// VARKUN, O GUARDIAO CAIDO (2o inimigo): 1 armadura, 2 brilho corrompido, 3 elmo/ombreiras, 4 lamina, 5 cabo/manto rasgado
int spriteEsqueleto[16][16] = {
    {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,3,0,0,0,0,3,0,0,0,4,0},
    {0,0,0,0,0,3,3,3,3,3,3,0,0,0,4,0},
    {0,0,0,0,3,3,3,3,3,3,3,3,0,0,4,0},
    {0,0,0,0,3,3,1,1,1,1,3,3,0,0,4,0},
    {0,0,0,0,3,1,2,1,1,2,1,3,0,0,4,0},
    {0,0,0,0,0,3,1,1,1,1,3,0,0,0,4,0},
    {0,0,0,0,0,0,3,3,3,3,0,0,0,0,4,0},
    {0,0,0,3,3,3,1,2,2,1,3,3,3,0,4,0},
    {0,0,3,3,3,1,1,2,2,1,1,3,3,5,5,5},
    {0,0,0,3,0,1,1,1,1,1,1,0,3,3,5,0},
    {0,0,0,1,0,1,2,1,1,2,1,0,0,0,0,0},
    {0,0,0,0,0,5,1,1,1,1,5,0,0,0,0,0},
    {0,0,0,0,5,5,1,1,1,1,5,5,0,0,0,0},
    {0,0,0,0,0,1,1,0,0,1,1,0,0,0,0,0},
    {0,0,0,0,1,1,1,0,0,1,1,1,0,0,0,0}
};

// NOXAR (boss): 1 chifres, 2 rosto palido, 3 manto sombrio, 4 olhos luminosos, 5 energia escura
int spriteBoss[16][16] = {
    {0,1,0,0,0,0,5,0,0,5,0,0,0,0,1,0},
    {0,1,1,0,0,0,0,0,0,0,0,0,0,1,1,0},
    {0,0,1,1,0,0,3,3,3,3,0,0,1,1,0,0},
    {0,0,0,1,1,3,3,3,3,3,3,1,1,0,0,0},
    {0,0,0,0,3,2,2,2,2,2,2,3,0,0,0,0},
    {0,0,0,0,3,2,4,2,2,4,2,3,0,0,0,0},
    {0,0,0,0,3,2,2,2,2,2,2,3,0,0,0,0},
    {0,0,0,0,0,3,2,5,5,2,3,0,0,0,0,0},
    {0,0,5,5,3,3,3,3,3,3,3,3,5,5,0,0},
    {0,5,5,3,3,3,3,5,5,3,3,3,3,5,5,0},
    {0,0,3,3,3,3,5,4,4,5,3,3,3,3,0,0},
    {0,2,2,0,3,3,3,5,5,3,3,3,0,2,2,0},
    {0,5,0,0,3,3,3,3,3,3,3,3,0,0,5,0},
    {0,0,0,3,3,3,3,5,5,3,3,3,3,0,0,0},
    {0,0,3,3,3,3,3,5,5,3,3,3,3,3,0,0},
    {0,3,3,0,3,3,0,3,3,0,3,3,0,3,3,0}
};

// ---------------------------------------------------------------------
//  PALETAS (a posicao 0 e sempre transparente)
// ---------------------------------------------------------------------
Color coresLink[] = {
    BLANK,
    {45, 95, 170, 255},    // Tunica azul
    {238, 190, 140, 255},  // Pele
    {110, 65, 35, 255},    // Cabelo castanho
    {80, 50, 35, 255},     // Botas
    {60, 40, 30, 255},     // Olhos e cinto
    {195, 205, 220, 255},  // Aco (espada e escudo)
    {220, 170, 50, 255}    // Dourado (borda do escudo)
};

Color coresAldeao[] = {
    BLANK,
    {120, 85, 55, 255}, {238, 190, 140, 255}, {225, 225, 225, 255},
    {95, 120, 70, 255}, {55, 35, 25, 255}
};

Color coresGuardia[] = {
    BLANK,
    {135, 145, 160, 255}, {238, 190, 140, 255}, {160, 45, 45, 255},
    {240, 195, 50, 255}, {45, 30, 40, 255}
};

Color coresGoblin[] = {
    BLANK,
    {85, 120, 50, 255}, {105, 65, 40, 255}, {255, 200, 30, 255},
    {140, 95, 55, 255}, {240, 235, 205, 255}, {150, 155, 165, 255}
};

Color coresEsqueleto[] = {
    BLANK,
    {60, 65, 85, 255}, {190, 70, 255, 255}, {105, 110, 130, 255},
    {200, 190, 235, 255}, {115, 40, 65, 255}
};

Color coresBoss[] = {
    BLANK,
    {120, 70, 170, 255}, {170, 160, 205, 255}, {28, 14, 45, 255},
    {120, 240, 255, 255}, {150, 60, 220, 255}
};

// desenha qualquer matriz 16x16 com contorno preto
void desenharSprite(int sprite[16][16], Color cores[], float posX, float posY, int tamanhoPixel){

    // 1a PASSADA: CONTORNO PRETO
    // Pinta de preto todo pixel vazio que encosta em um pixel do desenho
    for(int y = -1; y <= 16; y++){

        for(int x = -1; x <= 16; x++){

            bool vazio = (x < 0 || x > 15 || y < 0 || y > 15 ||
                          sprite[y][x] == 0);

            if(!vazio) continue;

            bool encostaNoDesenho = false;

            for(int dy = -1; dy <= 1; dy++){
                for(int dx = -1; dx <= 1; dx++){

                    int nx = x + dx;
                    int ny = y + dy;

                    if(nx >= 0 && nx < 16 && ny >= 0 && ny < 16 &&
                       sprite[ny][nx] != 0){
                        encostaNoDesenho = true;
                    }
                }
            }

            if(encostaNoDesenho){

                DrawRectangle(
                    (int)posX + x * tamanhoPixel,
                    (int)posY + y * tamanhoPixel,
                    tamanhoPixel,
                    tamanhoPixel,
                    BLACK
                );

            }
        }
    }

    // 2a PASSADA: CORES DO PERSONAGEM
    for(int y = 0; y < 16; y++){

        for(int x = 0; x < 16; x++){

            int cor = sprite[y][x];

            if(cor != 0){

                DrawRectangle(
                    (int)posX + x * tamanhoPixel,
                    (int)posY + y * tamanhoPixel,
                    tamanhoPixel,
                    tamanhoPixel,
                    cores[cor]
                );

            }
        }
    }
}

void desenharLink(Personagem *personagem){
    // TAMANHO DE CADA PIXEL = 3
    desenharSprite(spriteLink, coresLink, personagem->x, personagem->y, 3);
}

void desenharDialogo(const char *texto, const char *nome) {

    DrawRectangle(35, 405, 830, 115, (Color){20, 25, 40, 235});

    DrawRectangleLinesEx(
        (Rectangle){35, 405, 830, 115},
        3,
        GOLD
    );

    DrawText(nome, 60, 420, 20, GOLD);

    DrawText(texto, 60, 455, 18, WHITE);

    DrawText("ENTER para continuar", 680, 497, 14, LIGHTGRAY);
}

EstadoJogo introducao(Personagem *personagem) {

    carregarIntro(); //carrega as imagens

    int cenaAtual = 0;
    int falaAtual = 0;

    // Quantidade de dialogos em cada imagem
    int totalFalas[] = {3, 3, 5, 3};

    const char *nomes[] = {
        "Narrador",
        "Avô",
        "Avô",
        "Narrador"
    };

    const char *dialogos[4][5] = { // 4 espacos, e 5 colunas, que reserva ate 5 dialogos em uma cena

        // CENA 1 - LINK DORMINDO
        {
            "Durante séculos, a Essência Primordial manteve\no mundo em equilíbrio, guardada em Elysandra...",

            "Mas, nas últimas semanas, criaturas estranhas\ncomeçaram a surgir ao redor de Valedouro.",

            "E naquela manhã, algo antigo estava prestes a\ndespertar na vida de %s."
        },

        // CENA 2 - AVO ENTRANDO
        {
            "%s! Acorde, meu garoto! Algo estranho\nestá acontecendo lá fora.",

            "Criaturas desconhecidas foram vistas perto de\nValedouro durante a noite.",

            "Velhas estruturas estão despertando e as proteções\nancestrais enfraquecem. Algo antigo está voltando."
        },

        // CENA 3 - AVO CONVERSANDO
        {
            "Há séculos, os Guardiões da Essência enfrentaram\nNoxar, que tentou dominar Elysandra.",

            "Para que seu poder não fosse usado para destruir,\no cristal foi escondido no Santuário da Essência.",

            "A prisão de Noxar está enfraquecendo. Se ele\nrecuperar seu poder, o equilíbrio do mundo cairá.",

            "Você precisa encontrar Elysandra, o Coração\nda Essência, antes que ele a alcance.",

            "Leve esta espada ancestral, usada pelos antigos\nguerreiros. Seu elo com a nossa família é um mistério."
        },

        // CENA 4 - LINK ACORDANDO
        {
            "%s compreendeu a gravidade da situação\ne sentiu o peso da espada em suas mãos.",

            "Sem saber o que encontraria pelo caminho,\ndecidiu partir rumo ao Santuário da Essência.",

            "Sua jornada estava apenas começando..."
        }
    };

    while (!WindowShouldClose()) {

        tocarMusica(MUSICA_MENU);

        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {

            if (falaAtual < totalFalas[cenaAtual] - 1) { //total falas é o vetor, se tiver na mesma linha vou pular para proxima cena

                // Avanca apenas o dialogo
                falaAtual++;

            } else {

                // Terminou os dialogos: troca a imagem
                cenaAtual++;
                falaAtual = 0;

                if (cenaAtual >= TOTAL_CENAS) {
                    descarregarIntro();
                    return JOGO;
                }
            }
        }

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);

        DrawTexturePro(
            cenasIntro[cenaAtual], //desenha a cena
            (Rectangle){
                0, 0,
                cenasIntro[cenaAtual].width,
                cenasIntro[cenaAtual].height
            },
            (Rectangle){0, 0, LARGURA, ALTURA},
            (Vector2){0, 0},
            0.0f,
            WHITE
        );

        desenharDialogo(TextFormat(dialogos[cenaAtual][falaAtual], personagem->nome),nomes[cenaAtual]);
        //TextFormat(dialogos[cenaAtual][falaAtual], personagem->nome) - estou passando o %s formatado já

        finalizarDesenhoVirtual();
    }

    descarregarIntro();
    return SAIR;
}

bool colidiuComMoveis(Rectangle jogador, Rectangle moveis[], int total){

    for(int i = 0; i < total; i++)
    {
        if(CheckCollisionRecs(jogador, moveis[i])){ //verifica se colidiu os dois retangulos
            return true;
        }
    }

    return false;
}

// =====================================================================
//  CENARIOS EM GIF  (quarto -> sala -> vila -> ruinas -> sala do chefe)
//  Todos os GIFs tem 900x550 (mesmo tamanho da janela) e 0.09 s por frame.
//  Apenas UM cenario fica carregado na memoria por vez.
// =====================================================================

typedef enum {
    CENA_QUARTO,
    CENA_SALA,
    CENA_VILA,
    CENA_RUINAS,
    CENA_BOSS,
    NUM_CENAS_GIF
} CenaJogo;

#define ATRASO_FRAME 0.09f

typedef struct {
    Image imagem;
    Texture2D textura;
    int frames;
    int frameAtual;
    int alturaFrame;
    float tempo;
    float atraso;       // tempo de cada frame, em segundos
} GifCena;

void carregarGif(GifCena *g, const char *arquivo){

    g->imagem = (Image){0};
    g->textura = (Texture2D){0};
    g->frames = 0;
    g->frameAtual = 0;
    g->alturaFrame = 0;
    g->tempo = 0;

    TraceLog(LOG_INFO, "Carregando GIF: %s", arquivo);

    if(!FileExists(arquivo)){
        TraceLog(LOG_ERROR, "GIF NAO encontrado: %s", arquivo);
        return;
    }

    g->imagem = LoadImageAnim(arquivo, &g->frames);

    if(g->imagem.data == NULL || g->frames <= 0){
        TraceLog(LOG_ERROR, "Falha ao carregar GIF!");
        return;
    }

    g->alturaFrame = g->imagem.height / g->frames;

    TraceLog(LOG_INFO,
        "GIF carregado: %d x %d | Frames: %d | Altura por frame: %d",
        g->imagem.width,
        g->imagem.height,
        g->frames,
        g->alturaFrame
    );

    g->textura = LoadTextureFromImage(g->imagem);

    TraceLog(LOG_INFO, "Textura criada com sucesso!");
}

void descarregarGif(GifCena *g){

    if(g->textura.id > 0) UnloadTexture(g->textura);
    if(g->imagem.data != NULL) UnloadImage(g->imagem);

    g->imagem = (Image){0};
    g->textura = (Texture2D){0};
    g->frames = 0;
}

void atualizarGif(GifCena *g, float dt){

    if(g->frames <= 1 || g->textura.id == 0) return; //verifica se tem um gif valido, se possui frame e se foi carregada

    g->tempo += dt; //acumula o tempo do frame do gif

    bool mudou = false;
    while(g->tempo >= g->atraso){ //se ja passou o tempo para trocar o frame
        g->tempo -= g->atraso; //subtraio o tempo utilizado na troca
        g->frameAtual = (g->frameAtual + 1) % g->frames; //conta para resetar o frame ao primeiro, fazendo o loop
        mudou = true;
    }

    if(mudou){
        size_t deslocamento = (size_t)g->imagem.width * g->imagem.height * 4 * g->frameAtual; // conta para mover o frame para o proximo na memoria
        UpdateTexture(g->textura, ((unsigned char *)g->imagem.data) + deslocamento); // atualiza a textura com os pixel do frame atual
    }
}

// ---------------------------------------------------------------------
//  COLISOES (coordenadas da janela 900x550)
// ---------------------------------------------------------------------

// ===== QUARTO =====
Rectangle colisoesQuarto[] = {
    {102, 118, 90, 122},   // Cama
    {200, 113, 36, 45},    // Criado-mudo
    {267, 109, 72, 63},    // Estante 1
    {399, 109, 102, 77},   // Escrivaninha
    {432, 204, 36, 31},    // Cadeira
    {561, 109, 72, 63},    // Estante 2
    {702, 113, 75, 73},    // Guarda-roupa
    {129, 240, 54, 41},    // Bau
    {89, 448, 36, 36},     // Planta
    {775, 448, 45, 36},    // Planta
    {784, 253, 36, 28},    // Planta
    {769, 317, 40, 68},    // Espelho
    {673, 276, 62, 64},    // Poltrona
    {688, 403, 40, 36},    // Mesinha com abajur
    {234, 371, 31, 27}     // Banquinho
};

// ===== SALA =====
Rectangle colisoesSala[] = {
    {361, 104, 178, 50},   // Lareira
    {85, 136, 35, 41},     // Relogio de pe
    {258, 118, 72, 63},    // Estante esquerda
    {570, 118, 72, 63},    // Estante direita
    {341, 165, 49, 25},    // Cachorro
    {227, 267, 63, 63},    // Poltrona esquerda
    {610, 267, 63, 63},    // Poltrona direita
    {412, 290, 76, 45},    // Mesa de centro
    {385, 362, 130, 64},   // Sofa
    {85, 253, 35, 37},     // Planta
    {85, 444, 35, 36},     // Planta
    {784, 258, 36, 36},    // Planta
    {176, 385, 40, 36},    // Mesinha com abajur
    {704, 349, 62, 54},    // Mesa redonda
    {666, 412, 31, 27},    // Banquinho
    {777, 416, 32, 28},    // Banquinho
    {120, 308, 54, 41}     // Bau
};

// ===== VILA =====
Rectangle colisoesVila[] = {

    // ===== CASAS =====
    {232, 106, 58, 57},   // Casa 1 - vermelha larga
    {352,  74, 56, 58},   // Casa 2 - vermelha (norte)
    {500,  93, 60, 66},   // Casa 3 - vermelha
    {603, 103, 54, 62},   // Casa 4 - azul (nordeste)
    {190, 174, 60, 72},   // Casa 5 - palha
    {325, 161, 57, 87},   // Casa 6 - azul alta
    {524, 180, 48, 64},   // Casa 7 - verde
    {603, 189, 57, 57},   // Casa 8 - casa do Link
    {190, 268, 58, 77},   // Casa 9 - marrom
    {300, 288, 56, 68},   // Casa 10 - azul
    {534, 291, 54, 58},   // Casa 11 - palha
    {622, 294, 48, 56},   // Casa 12 - marrom escuro
    {392, 342, 32, 16},   // Casa 13 - ponta do telhado
    {359, 358, 68, 61},   // Casa 13 - vermelha
    {478, 342, 47, 73},   // Casa 14 - azul

    // ===== POCO, BANCOS E POSTES =====
    {436, 262, 28, 27},   // Poco
    {408, 237, 21,  9},   // Banco norte esquerdo
    {471, 237, 22,  9},   // Banco norte direito
    {498, 238,  7, 17},   // Banco lateral nordeste
    {396, 301,  7, 18},   // Banco lateral sudoeste
    {408, 315, 21,  9},   // Banco sul esquerdo
    {471, 315, 21,  9},   // Banco sul direito
    {498, 301,  7, 18},   // Banco lateral sudeste
    {427, 352,  7,  7},   // Poste sul esquerdo
    {466, 349,  7,  7},   // Poste sul direito
    {556, 250,  8,  7},   // Poste da casa verde

    // ===== BARRIS E OBJETOS =====
    {342, 111,  9, 22},   // Barril da casa 2
    {409, 113,  9, 10},   // Vaso da casa 2
    {594, 132,  8, 35},   // Objetos da casa 4
    {368, 419, 21, 14},   // Barris da casa 13
    {627, 350, 20,  7},   // Barris da casa 12
    {670, 348,  9, 12},   // Barril direito da casa 12

    // ===== ARVORES =====
    {183, 125, 31, 35},
    {157, 177, 33, 38},
    {290,  78, 52, 56},
    {297, 195, 28, 50},
    {391, 166, 34, 50},
    {568,  78, 28, 52},
    {674, 145, 22, 36},
    {469, 182, 32, 40},
    {665, 210, 34, 40},
    {684,   0, 26, 32},
    {248, 278, 14, 26},
    {227, 350, 32, 38},
    {356, 288, 20, 28},
    {334, 350, 21, 32},
    {526, 352, 28, 60},
    {587, 368, 33, 40},
    {672, 288, 28, 42},

    // ===== PEDRAS =====
    {195,  18, 17, 14},
    {181,  39, 14, 15},
    {196,  55, 14, 12},
    {161,  67, 21, 19},
    { 70, 186, 25, 32},
    {423,  70, 12, 10},

    // ===== RIO (parte de cima, ate a ponte) =====
    {728,   0, 42, 70},
    {728,  70, 60, 28},
    {748,  98, 39, 62},
    {736, 160, 50, 16},
    {722, 176, 62, 14},
    {712, 190, 64, 22},
    {710, 212, 50, 20},
    {710, 232, 40, 32},

    // ===== RIO (abaixo da ponte) =====
    {710, 290, 40, 66},
    {698, 356, 50, 16},
    {686, 372, 54, 14},
    {675, 386, 48, 16},
    {663, 402, 52, 12},
    {650, 414, 58, 12},
    {642, 426, 56, 16},
    {640, 442, 46, 14},
    {630, 456, 52, 12},
    {622, 468, 50, 12},
    {620, 480, 44, 70},

    // ===== FLORESTA E PENHASCO OESTE =====
    {  0,   0, 196, 22},
    {  0,  22, 172, 22},
    {  0,  44, 150, 18},
    {  0,  62, 125, 12},
    {  0,  74,  92, 84},
    {  0, 158,  82, 22},
    {  0, 180,  70, 20},
    {  0, 200,  55, 22},
    {  0, 222,  45, 60},
    {  0, 282,  95, 63},
    {  0, 345, 118, 35},
    {  0, 380, 135, 22},
    {  0, 402, 152, 23},
    {  0, 425, 170, 26},

    // ===== FLORESTA SUL =====
    {  0, 451, 270, 99},
    {270, 478,  30, 72},
    {300, 470, 150, 80},
    {450, 475, 172, 75},

    // ===== FLORESTA NORTE (tunel livre no meio) =====
    {252,   0,  48, 15},
    {275,  15,  25, 13},
    {300,   0,  50, 45},
    {350,   0,  84, 58},
    {465,   0,  60, 64},
    {525,   0,  62, 45},
    {587,   0,  26, 18},

    // ===== MARGEM LESTE (so a estrada fica livre) =====
    {750, 232,  38, 30},
    {750, 290,  28, 60},
    {740, 350,  38, 36},
    {718, 386,  60, 40},
    {686, 426,  92, 40},
    {664, 466, 114, 84},

    // ===== LADO LESTE =====
    {770,   0, 130,  70},
    {788,  70, 112, 192},
    {780, 262, 120,  28}, // Fim da estrada depois da ponte
    {778, 290, 122, 260}
};

// ===== RUINAS =====
// Aqui os retangulos marcam o que NAO da para andar (agua, penhascos,
// muros, estatuas, cristal central). O resto e chao livre.
Rectangle colisoesRuinas[] = {
    {465, 0, 435, 160},
    {475, 160, 425, 25},
    {475, 185, 170, 5},
    {685, 185, 20, 5},
    {715, 185, 185, 5},
    {690, 190, 15, 5},
    {0, 0, 430, 200},
    {475, 190, 165, 10},
    {690, 195, 10, 5},
    {320, 200, 40, 5},
    {550, 200, 90, 15},
    {720, 190, 180, 25},
    {0, 200, 250, 30},
    {150, 230, 100, 15},
    {320, 205, 35, 40},
    {550, 215, 100, 35},
    {580, 250, 70, 10},
    {725, 235, 35, 25},
    {150, 245, 55, 20},
    {580, 260, 65, 5},
    {0, 230, 40, 40},
    {0, 270, 145, 5},
    {0, 275, 150, 20},
    {0, 295, 245, 5},
    {390, 225, 130, 85},
    {490, 315, 25, 5},
    {0, 300, 250, 30},
    {490, 320, 30, 10},
    {580, 265, 60, 65},
    {475, 330, 110, 5},
    {475, 335, 90, 30},
    {835, 215, 65, 150},
    {0, 330, 430, 65},
    {475, 365, 165, 30},
    {560, 395, 80, 5},
    {320, 415, 45, 15},
    {565, 400, 75, 45},
    {565, 445, 25, 5},
    {670, 390, 95, 60},
    {405, 425, 20, 30},
    {485, 425, 20, 30},
    {665, 450, 100, 5},
    {825, 365, 75, 90},
    {320, 430, 70, 40},
    {355, 470, 35, 5},
    {0, 395, 185, 100},
    {580, 460, 50, 35},
    {660, 455, 240, 40},
    {470, 495, 95, 5},
    {655, 495, 245, 5},
    {0, 495, 430, 55},
    {470, 500, 430, 50}
};

// ===== SALA DO CHEFE =====
Rectangle colisoesBoss[] = {
    {408, 174, 84, 123},   // Trono
    {392, 267, 116, 14},   // Plataforma (cima)
    {361, 281, 178, 59},   // Plataforma (meio)
    {392, 340, 116, 22},   // Plataforma (baixo)
    {214, 226, 36, 32},    // Pilar
    {650, 226, 36, 32},    // Pilar
    {214, 398, 36, 32},    // Pilar
    {650, 398, 36, 32},    // Pilar
    {87, 195, 31, 27},     // Coluna lateral
    {782, 195, 31, 27},    // Coluna lateral
    {87, 371, 31, 27},     // Coluna lateral
    {782, 371, 31, 27},    // Coluna lateral
    {359, 122, 31, 27},    // Braseiro
    {510, 122, 31, 27},    // Braseiro
    {149, 290, 31, 27},    // Braseiro
    {720, 290, 31, 27},    // Braseiro
    {319, 444, 31, 27},    // Braseiro
    {550, 444, 31, 27},    // Braseiro
    {87, 403, 58, 23},     // Entulho
    {760, 410, 49, 20},    // Entulho
    {203, 466, 40, 18},    // Entulho
    {653, 106, 49, 21},    // Entulho
    {234, 138, 58, 25},    // Tambor
    {586, 459, 58, 25},    // Tambor
    {67, 444, 13, 13},     // Canto inferior esquerdo (em degraus)
    {67, 457, 29, 16},
    {67, 473, 42, 14},
    {67, 487, 58, 15},
    {820, 444, 13, 13},    // Canto inferior direito (em degraus)
    {804, 457, 29, 16},
    {791, 473, 42, 14},
    {775, 487, 58, 15}
};

// ---------------------------------------------------------------------
//  CONFIGURACAO DE CADA CENARIO
//  arquivo, colisoes, total, hitbox dos pes (x,y,larg,alt) e limites
//  (minX, maxX, minY, maxY) da posicao do Link
// ---------------------------------------------------------------------
typedef struct {
    const char *arquivo;
    Rectangle *colisoes;
    int total;
    float pesX, pesY, pesLargura, pesAltura; //pes pra verificar colisao do link
    float minX, maxX, minY, maxY; // limite do cenario
} ConfigCena;

ConfigCena cenas[NUM_CENAS_GIF] = {

    // CENA_QUARTO
    { "assets/cenarios/quarto.gif",
      colisoesQuarto, sizeof(colisoesQuarto) / sizeof(colisoesQuarto[0]),
      12, 25, 24, 20,   58, 794, 93, 455 },

    // CENA_SALA
    { "assets/cenarios/sala.gif",
      colisoesSala, sizeof(colisoesSala) / sizeof(colisoesSala[0]),
      12, 25, 24, 20,   58, 794, 93, 455 },

    // CENA_VILA  (hitbox dos pes menor, alinhada com as botas)
    { "assets/cenarios/vila.gif",
      colisoesVila, sizeof(colisoesVila) / sizeof(colisoesVila[0]),
      9, 36, 24, 12,   0, 850, 0, 500 },

    // CENA_RUINAS
    { "assets/cenarios/ruinas.gif",
      colisoesRuinas, sizeof(colisoesRuinas) / sizeof(colisoesRuinas[0]),
      9, 36, 24, 12,   0, 850, 0, 500 },

    // CENA_BOSS
    { "assets/cenarios/sala_boss.gif",
      colisoesBoss, sizeof(colisoesBoss) / sizeof(colisoesBoss[0]),
      12, 25, 24, 20,   58, 794, 80, 455 }
};

// ---------------------------------------------------------------------
//  PORTAIS (TRANSICOES ENTRE CENARIOS)
//  origem, area, destino, posicao do Link ao chegar (x, y), texto
// ---------------------------------------------------------------------
typedef struct {
    int origem;
    Rectangle area;
    int destino;
    float spawnX, spawnY;
    const char *texto;
} Portal;

Portal portais[] = {

    // QUARTO -> SALA (porta de baixo)
    { CENA_QUARTO, {410, 444, 80, 68},  CENA_SALA,   711, 239, "ENTER - Descer para a sala" },

    // SALA -> QUARTO (escada) | SALA -> VILA (porta de baixo)
    { CENA_SALA,   {740, 127, 89, 108}, CENA_QUARTO, 426, 397, "ENTER - Subir para o quarto" },
    { CENA_SALA,   {410, 444, 80, 68},  CENA_VILA,   599, 218, "ENTER - Sair para Valedouro" },

    // VILA -> SALA (porta da casa 8) | VILA -> RUINAS (tunel ao norte)
    { CENA_VILA,   {600, 238, 64, 14},  CENA_SALA,   426, 440, "ENTER - Entrar em casa" },
    { CENA_VILA,   {430,   0, 40, 70},  CENA_RUINAS, 427,  33, "ENTER - Entrar no Santuário da Essência" },

    // RUINAS -> VILA (caminho de cima) | RUINAS -> SALA DO CHEFE (caminho de baixo)
    { CENA_RUINAS, {425,  20, 45, 45},  CENA_VILA,   427,  39, "ENTER - Voltar para Valedouro" },
    { CENA_RUINAS, {425, 505, 50, 45},  CENA_BOSS,   426, 122, "ENTER - Enfrentar Noxar" },

    // SALA DO CHEFE -> RUINAS
    { CENA_BOSS,   {419,  81, 62, 50},  CENA_RUINAS, 427, 443, "ENTER - Voltar ao Santuário" }
};

int totalPortais = sizeof(portais) / sizeof(portais[0]);

// ---------------------------------------------------------------------
//  PRE-CARREGAMENTO DOS CENARIOS
// ---------------------------------------------------------------------
GifCena gifs[NUM_CENAS_GIF] = {0};
bool cenasCarregadas = false;

void carregarTodasCenas(void){

    if(cenasCarregadas) return; // so carrega na primeira vez

    pararMusica(); // evita a musica engasgar durante o carregamento

    for(int i = 0; i < NUM_CENAS_GIF; i++){

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);
        DrawText("CARREGANDO O REINO...", 310, 230, 22, GOLD);
        DrawRectangle(250, 280, 400 * (i + 1) / NUM_CENAS_GIF, 20, GOLD);
        DrawRectangleLines(250, 280, 400, 20, RAYWHITE);
        finalizarDesenhoVirtual();

        carregarGif(&gifs[i], cenas[i].arquivo);

        // o GIF da vila tem metade dos frames, entao cada um fica 2x mais tempo
        gifs[i].atraso = (i == CENA_VILA) ? ATRASO_FRAME * 2 : ATRASO_FRAME;
    }

    cenasCarregadas = true;
}

void descarregarTodasCenas(void){

    for(int i = 0; i < NUM_CENAS_GIF; i++)
        descarregarGif(&gifs[i]);

    cenasCarregadas = false;
}

// =====================================================================
//  NPCS DA VILA
// =====================================================================
#define NUM_NPCS 2
#define NPC_PONTE 0
#define NPC_GUARDIA 1

typedef struct {
    const char *nome;
    int (*sprite)[16];
    Color *cores;
    float x, y;
} Npc;

Npc npcs[NUM_NPCS] = {
    { "Morador", spriteAldeao,  coresAldeao,  748, 244 }, // ao lado da ponte
    { "Guardião", spriteGuardia, coresGuardia, 494,  52 }  // caminho das ruinas
};

// pes do NPC (o Link nao atravessa)
Rectangle pesNpc(int i){
    return (Rectangle){ npcs[i].x + 12, npcs[i].y + 36, 24, 12 };
}

// area onde o ENTER inicia a conversa
Rectangle areaConversa(int i){
    return (Rectangle){ npcs[i].x - 20, npcs[i].y + 10, 88, 65 };
}

const char *falasAldeao[] = {
    "Olá, %s! Está pensando em seguir viagem?",
    "Cuidado. Criaturas perigosas rondam o Santuário da\nEssência, ao norte. Os viajantes evitam o caminho.",
    "Dizem que Gruk, o Saqueador, e Varkun, o Guardião\nCaído, vigiam as passagens antigas.",
    "E no fundo do santuário, algo sombrio desperta.\nNão vá despreparado!"
};

const char *falasGuardia[] = {
    "Pare, %s! O caminho até o santuário está\ncada vez mais perigoso.",
    "Vejo que se prepara para enfrentar as sombras.\nNão posso deixar que vá desprotegido.",
    "Leve este escudo, usado pelos antigos protetores\nda região. É mais resistente que qualquer outro.",
    "Você recebeu o ESCUDO REFORÇADO!\nDefesa +5."
};
#define FALA_ENTREGA_ESCUDO 3

const char *falasGuardiaDepois[] = {
    "Use bem o escudo, %s.\nQue a Essência guie o seu caminho."
};

// =====================================================================
//  INIMIGOS E BOSS
// =====================================================================
#define NUM_INIMIGOS 3

typedef struct {
    const char *nome;
    int cena;
    int (*sprite)[16];
    Color *cores;
    float x, y;
    int tamanhoPixel;    // 3 = igual ao Link | 5 = boss maior
    Rectangle area;      // encostou aqui, comeca a batalha
    int vidaMaxima;
    int dano;
    int chanceDesvio;    // em %, vale para os dois lados
    int vida;            // vida atual
} Inimigo;

Inimigo inimigos[NUM_INIMIGOS] = {
    { "Gruk, o Saqueador", CENA_RUINAS, spriteGoblin, coresGoblin,
      208, 246, 3, {195, 225, 65, 75},   40, 15, 30, 40 },

    { "Varkun, o Guardião Caído", CENA_RUINAS, spriteEsqueleto, coresEsqueleto,
      425, 400, 3, {345, 400, 230, 50},  50, 17, 30, 50 },

    { "Noxar", CENA_BOSS, spriteBoss, coresBoss,
      405, 300, 5, {320, 270, 250, 140}, 80, 16, 35, 80 }
};
#define INIMIGO_BOSS 2

// =====================================================================
//  BATALHA POR TURNOS
// =====================================================================
typedef enum {
    TURNO_JOGADOR,   // esperando apertar ATACAR
    ATAQUE_JOGADOR,  // mostrando o resultado do ataque do Link
    ATAQUE_INIMIGO,  // mostrando o resultado do ataque do inimigo
    VITORIA
} FaseBatalha;

typedef struct {
    Inimigo *inimigo;
    FaseBatalha fase;
    float tempo;
    bool desviou;
    int dano;
    char mensagem[120];
} Batalha;

#define TEMPO_ATAQUE 1.4f

Rectangle botaoAtacar = { 700, 478, 160, 48 };

void iniciarBatalha(Batalha *b, Inimigo *inimigo){
    b->inimigo = inimigo; //recebe o inimigo que colidi
    b->fase = TURNO_JOGADOR;
    b->tempo = 0; //controle de frames
    b->desviou = false;
    b->dano = 0;
    snprintf(b->mensagem, sizeof(b->mensagem), "%s apareceu! É a sua vez.", inimigo->nome);//monta uma string e armazena em b->mensagem
}

void atacarInimigo(Batalha *b, Personagem *p){
    Inimigo *ini = b->inimigo; // recebe a struct do meu inimigo
    b->desviou = GetRandomValue(1, 100) <= ini->chanceDesvio; //inimigos padroes a chance desvio é 30, retorna true ou false
    // o dano da espada vai direto na vida do inimigo
    b->dano = b->desviou ? 0 : p->danoespada; //se retornar true 0, se nao o dano da espada

    ini->vida -= b->dano; // subtraio o dano na vida do inimigo
    if(ini->vida < 0) ini->vida = 0; // se for menor q 0, ja zera a vida dele

    if(b->desviou)
        snprintf(b->mensagem, sizeof(b->mensagem), "Você errou! %s desviou.", ini->nome); //monta uma string e armazena em b->mensagem
    else
        snprintf(b->mensagem, sizeof(b->mensagem), "Você acertou! -%d de vida no inimigo.", b->dano); //monta uma string e armazena em b->mensagem

    b->fase = ATAQUE_JOGADOR;
    b->tempo = 0; // zero o tempo novamente
}

void atacarJogador(Batalha *b, Personagem *p){
    Inimigo *ini = b->inimigo;
    b->desviou = GetRandomValue(1, 100) <= ini->chanceDesvio;
    // a defesa reduz o dano e o que sobrar sai da vida (a defesa nao gasta)
    b->dano = b->desviou ? 0 : ini->dano - p->defesa;
    if(b->dano < 0) b->dano = 0;

    p->vida -= b->dano;
    if(p->vida < 0) p->vida = 0;

    if(b->desviou)
        snprintf(b->mensagem, sizeof(b->mensagem), "Você desviou do ataque!");
    else
        snprintf(b->mensagem, sizeof(b->mensagem), "%s atacou! -%d de vida.", ini->nome, b->dano);

    b->fase = ATAQUE_INIMIGO;
    b->tempo = 0;
}

// devolve JOGO enquanto continua; GAME_OVER ou CREDITOS quando o jogo acaba
EstadoJogo atualizarBatalha(Batalha *b, Personagem *p, float dt){ // isso vai ficar atualizando, com o while do jogar game, ate retornar algo q pare

    b->tempo += dt; //adiciona o tempo q passou desde o ultimo frame

    switch(b->fase){

        case TURNO_JOGADOR: //comeca com 0, entao entra aqui
            if(IsKeyPressed(KEY_ENTER) ||
               (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(obterMouseVirtual(), botaoAtacar))) //retangulo botao atacar criado mais em cima
                atacarInimigo(b, p); //ataco ele e mudo para ATAQUE_JOGADOR
            break;

        case ATAQUE_JOGADOR:
            if(b->tempo >= TEMPO_ATAQUE){
                if(b->inimigo->vida <= 0){ // se eu derrotar ele
                    b->fase = VITORIA;
                    b->tempo = 0;
                    snprintf(b->mensagem, sizeof(b->mensagem),
                             "%s foi derrotado!", b->inimigo->nome);
                }
                else atacarJogador(b, p);
            }
            break;

        case ATAQUE_INIMIGO:
            if(b->tempo >= TEMPO_ATAQUE){
                if(p->vida <= 0) return GAME_OVER; // se eu perder (SAIO AQUI)
                b->fase = TURNO_JOGADOR;
            }
            break;

        case VITORIA:
            if(IsKeyPressed(KEY_ENTER)){
                bool eraBoss = (b->inimigo == &inimigos[INIMIGO_BOSS]); // se eu ganhei e foi o boss, retorno os creditos
                b->inimigo = NULL; // fim da batalha, retorno para NULL meu inimigo se n for o boss (SAIO AQUI)
                if(eraBoss) return CREDITOS; // se for boss, finalizo aqui
            }
            break;
    }

    return JOGO;
}

void desenharBatalha(Batalha *b, Personagem *p){

    Inimigo *ini = b->inimigo;
    bool atacando = (b->fase == ATAQUE_JOGADOR || b->fase == ATAQUE_INIMIGO);

    // TELA PISCANDO: branco quando o Link acerta, vermelho quando ele apanha
    if(atacando && !b->desviou && b->tempo < 0.5f && ((int)(b->tempo / 0.1f)) % 2 == 0){
        Color flash = (b->fase == ATAQUE_JOGADOR)
            ? (Color){255, 255, 255, 140}
            : (Color){220, 20, 20, 140};
        DrawRectangle(0, 0, LARGURA, ALTURA, flash);
    }

    // NUMERO DO DANO SUBINDO EM CIMA DE QUEM FOI ATINGIDO
    if(atacando){
        bool noInimigo = (b->fase == ATAQUE_JOGADOR);
        float alvoX = noInimigo ? ini->x + 8 * ini->tamanhoPixel : p->x + 24;
        float alvoY = noInimigo ? ini->y : p->y;

        const char *texto = b->desviou ? "DESVIOU!" : TextFormat("-%d", b->dano);
        int largura = MeasureText(texto, 30);
        int posX = (int)alvoX - largura / 2;
        int posY = (int)(alvoY - 20 - b->tempo * 20);

        DrawText(texto, posX + 2, posY + 2, 30, BLACK);
        DrawText(texto, posX, posY, 30, b->desviou ? SKYBLUE : RED);
    }

    // CAIXA DE TEXTO DA BATALHA
    Rectangle caixa = { 20, 455, 860, 85 };
    DrawRectangleRec(caixa, (Color){20, 25, 40, 240});
    DrawRectangleLinesEx(caixa, 3, GOLD);

    DrawText(TextFormat("%s  VIDA: %d/%d", p->nome, p->vida,
                        dificuldades[dificuldadeAtual].vida), 40, 468, 18, GREEN);
    DrawText(TextFormat("%s  VIDA: %d/%d", ini->nome, ini->vida, ini->vidaMaxima),
             360, 468, 18, ORANGE);
    DrawText(b->mensagem, 40, 508, 18, WHITE);

    if(b->fase == TURNO_JOGADOR){
        bool sobre = CheckCollisionPointRec(obterMouseVirtual(), botaoAtacar);
        DrawRectangleRec(botaoAtacar, sobre ? GOLD : (Color){40, 80, 60, 255});
        DrawRectangleLinesEx(botaoAtacar, 2, GOLD);
        DrawText("ATACAR", (int)botaoAtacar.x + (160 - MeasureText("ATACAR", 22)) / 2,
                 (int)botaoAtacar.y + 13, 22, sobre ? DARKGREEN : RAYWHITE);
    }
    else if(b->fase == VITORIA){
        DrawText("ENTER para continuar", 690, 515, 14, LIGHTGRAY);
    }
}

// =====================================================================
//  TELAS DE FIM DE JOGO
// =====================================================================
EstadoJogo telaGameOver(void){

    float tempo = 0;

    while(!WindowShouldClose()){

        tocarMusica(MUSICA_GAMEOVER);

        tempo += GetFrameTime();

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);
        DrawText("GAME OVER", (LARGURA - MeasureText("GAME OVER", 60)) / 2, 220, 60, RED);
        if(tempo > 1.0f)
            DrawText("ENTER para voltar ao menu",
                     (LARGURA - MeasureText("ENTER para voltar ao menu", 20)) / 2,
                     330, 20, LIGHTGRAY);
        finalizarDesenhoVirtual();

        // espera 1s para o ENTER da batalha nao pular a tela
        if(tempo > 1.0f && IsKeyPressed(KEY_ENTER)) return MENU;
    }

    return SAIR;
}

EstadoJogo telaCreditos(void){

    // Linhas iniciadas com # sao titulos destacados em dourado.
    const char *linhas[] = {
        "#ELYSANDRA: O CORAÇÃO DA ESSÊNCIA",
        "",
        "Noxar foi derrotado e Elysandra devolveu",
        "o equilíbrio ao mundo.",
        "As criaturas corrompidas já não são ameaça",
        "e Valedouro volta a respirar em paz.",
        "",
        "Ao olhar a espada herdada de seu avô,",
        "o herói vê um símbolo antigo brilhar na lâmina,",
        "idêntico a um registro do Santuário da Essência.",
        "Qual é a verdadeira ligação de sua família",
        "com os Guardiões da Essência?",
        "",
        "Obrigado por jogar!",
        "",
        "#DESENVOLVIMENTO",
        "Desenvolvido por:",
        "Maycon Gabriel Alves da Silva",
        "",
        "Jogo desenvolvido em linguagem C",
        "Utilizando a biblioteca Raylib",
        "",
        "#PROJETO ACADÊMICO",
        "Projeto desenvolvido no IFTM",
        "Instituto Federal do Triângulo Mineiro",
        "Curso: Análise e Desenvolvimento de Sistemas",
        "",
        "#TRILHA SONORA",
        "Músicas adquiridas em:",
        "opengameart.org",
        "",
        "#AGRADECIMENTOS",
        "A todos que apoiaram o desenvolvimento",
        "e a todos que jogaram esta aventura!",
        "",
        "Obrigado por fazer parte desta jornada."
    };

    const int total = sizeof(linhas) / sizeof(linhas[0]);
    const int espacamento = 38;

    float y = ALTURA;
    float tempo = 0;

    while(!WindowShouldClose()){

        tocarMusica(MUSICA_CREDITOS);

        float dt = GetFrameTime();
        if(dt > 0.1f) dt = 0.1f;

        tempo += dt;
        y -= 45 * dt; // velocidade da subida dos creditos

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);

        for(int i = 0; i < total; i++){

            // Pula linhas vazias para criar espaco entre os blocos.
            if(linhas[i][0] == '\0') continue;

            bool titulo = (linhas[i][0] == '#');
            const char *texto = titulo ? linhas[i] + 1 : linhas[i];

            int tamanhoFonte = titulo ? 25 : 20;
            Color corTexto = titulo ? GOLD : RAYWHITE;

            int larguraTexto = MeasureText(texto, tamanhoFonte);
            int posX = (LARGURA - larguraTexto) / 2;
            int posY = (int)y + i * espacamento;

            DrawText(texto, posX, posY, tamanhoFonte, corTexto);
        }

        finalizarDesenhoVirtual();

        // Retorna ao menu quando todos os creditos sairem da tela.
        if(y + total * espacamento < 0) return MENU;

        // ENTER permite pular os creditos depois de um segundo.
        if(tempo > 1.0f && IsKeyPressed(KEY_ENTER)) return MENU;
    }

    return SAIR;
}

EstadoJogo jogargame(Personagem *personagem){

    int cenaAtual = CENA_QUARTO; //pega la da struct

    carregarTodasCenas();
    GifCena *gif = &gifs[cenaAtual]; //aponta pro meu gif atual

    // POSICAO INICIAL DO LINK NO QUARTO (perto da cama)
    personagem->x = 190;
    personagem->y = 287;

    bool mostrarHitbox = false; // F1 liga/desliga

    // 0 = jogando | 1 = escurecendo | 2 = clareando
    int fase = 0;
    float fade = 0.0f; // controlar o escurecimento da tela
    Portal *portalPendente = NULL;

    // REINICIA NPCS E INIMIGOS A CADA NOVO JOGO
    for(int i = 0; i < NUM_INIMIGOS; i++)
        inimigos[i].vida = inimigos[i].vidaMaxima;

    bool temEscudo = false;

    // conversa atual (falas == NULL significa que nao ha conversa)
    const char **falas = NULL; //aponta para um vetor de strings,por isso é um ponteiro apontando para ponteiro
    const char *nomeFalante = ""; //ponteiro para string vazia
    int totalFalas = 0;
    int falaAtual = 0;

    Batalha batalha = {0}; // batalha.inimigo == NULL: sem batalha

    while(!WindowShouldClose()){

        // a musica depende do cenario onde o Link esta
        if(cenaAtual == CENA_VILA)        tocarMusica(MUSICA_VILA);
        else if(cenaAtual == CENA_RUINAS) tocarMusica(MUSICA_RUINAS);
        else if(cenaAtual == CENA_BOSS)   tocarMusica(MUSICA_BOSS);
        else                              tocarMusica(MUSICA_CASA);

        float dt = GetFrameTime(); //retorna quanto tempo passou desde o último frame (delta time)
        if(dt > 0.1f) dt = 0.1f;   //se for maior q 0.1, reseto ele, se for mais q isso, pula mto frame ou avanca mto rapido

        ConfigCena *cfg = &cenas[cenaAtual]; //aponta pra minha config de cena atual

        // 1. MOVIMENTACAO COM COLISAO (travada durante a transicao)
        float velocidade = 3.5f; //velocidade link

        bool livre = (falas == NULL && batalha.inimigo == NULL); //se eu n estiver conversando ou batalhando

        if(fase == 0 && livre){

            float antesX = personagem->x;
            float antesY = personagem->y;
            //posicao atual do link

            // MOVIMENTO HORIZONTAL
            float novoX = personagem->x;

            if(IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) novoX += velocidade; //somo o x horizontal com a velocidade do personagem, desloco ele
            if(IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) novoX -= velocidade;

            Rectangle testeX = { //crio um retangulo com a nova posicao dos pes do link
                novoX + cfg->pesX, //Posição horizontal da área dos pés
                personagem->y + cfg->pesY, // posicao vertical
                cfg->pesLargura, //largura e altura da area de colisao
                cfg->pesAltura
            };

            if(!colidiuComMoveis(testeX, cfg->colisoes, cfg->total)) //passa os valores do retangulo pra verificar se colidiu
                personagem->x = novoX; //se nao, atribuo horizontal a posicao dele

            // MOVIMENTO VERTICAL
            float novoY = personagem->y;

            if(IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) novoY += velocidade;
            if(IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) novoY -= velocidade;

            Rectangle testeY = {
                personagem->x + cfg->pesX,
                novoY + cfg->pesY,
                cfg->pesLargura,
                cfg->pesAltura
            };

            if(!colidiuComMoveis(testeY, cfg->colisoes, cfg->total))
                personagem->y = novoY;
            //mesma coisa aqui verticalmente

            // NPCS SAO SOLIDOS
            if(cenaAtual == CENA_VILA){
                for(int i = 0; i < NUM_NPCS; i++){
                    Rectangle pes = {
                                    personagem->x + cfg->pesX,
                                    personagem->y + cfg->pesY,
                                    cfg->pesLargura,
                                    cfg->pesAltura
                                    }; // pés da posicao do link
                    if(CheckCollisionRecs(pes, pesNpc(i))){ //compara com os pés dos npcs
                        personagem->x = antesX;
                        personagem->y = antesY;
                    } //se colidir nao anda
                }
            }
        }

        // 2. LIMITES DO AMBIENTE
        if(personagem->x < cfg->minX) personagem->x = cfg->minX;
        if(personagem->x > cfg->maxX) personagem->x = cfg->maxX;
        if(personagem->y < cfg->minY) personagem->y = cfg->minY;
        if(personagem->y > cfg->maxY) personagem->y = cfg->maxY;
        // se eu atingir o limite de qualquer uma das posicoes, nao passo

        // HITBOX DO LINK (AREA DOS PES)
        Rectangle jogador = {
            personagem->x + cfg->pesX,
            personagem->y + cfg->pesY,
            cfg->pesLargura,
            cfg->pesAltura
        };

        // 3. VERIFICAR PROXIMIDADE DOS PORTAIS
        Portal *portalAtual = NULL;

        if(fase == 0 && livre){
            for(int i = 0; i < totalPortais; i++){
                if(portais[i].origem == cenaAtual && CheckCollisionRecs(jogador, portais[i].area)){ // se na cena q eu estou, colidir com o portal
                    portalAtual = &portais[i];
                    break;
                }
            }
        }

        // CONVERSA COM OS NPCS
        int npcPerto = -1;

        if(batalha.inimigo != NULL){ // se eu entrar em batalha

            EstadoJogo resultado = atualizarBatalha(&batalha, personagem, dt);
            if(resultado != JOGO) return resultado;

        }
        else if(falas != NULL){

            if(IsKeyPressed(KEY_ENTER)){
                falaAtual++;

                if(falaAtual >= totalFalas){
                    falas = NULL;
                }
                else if(falas == falasGuardia && falaAtual == FALA_ENTREGA_ESCUDO && !temEscudo){
                    temEscudo = true;
                    personagem->defesa += 5; // so atribuo o escudo uma unica vez
                }
            }
        }
        else if(fase == 0){

            if(cenaAtual == CENA_VILA){
                for(int i = 0; i < NUM_NPCS; i++){
                    if(CheckCollisionRecs(jogador, areaConversa(i))) npcPerto = i; // checa se colidi com alguns dos npcs da vila
                }
            }

            if(npcPerto >= 0 && IsKeyPressed(KEY_ENTER)){
                nomeFalante = npcs[npcPerto].nome; // recebo o nome do npc que estou perto
                falaAtual = 0;

                if(npcPerto == NPC_PONTE){
                    falas = falasAldeao;
                    totalFalas = 4;
                }
                else if(!temEscudo){
                    falas = falasGuardia;
                    totalFalas = 4;
                }
                else{
                    falas = falasGuardiaDepois;
                    totalFalas = 1;
                }
            }

            // ENCOSTOU EM UM INIMIGO VIVO: COMECA A BATALHA
            for(int i = 0; i < NUM_INIMIGOS; i++){
                if(inimigos[i].cena == cenaAtual && inimigos[i].vida > 0 &&
                   CheckCollisionRecs(jogador, inimigos[i].area)){ // se colidi com os inimigos
                    iniciarBatalha(&batalha, &inimigos[i]);
                    portalAtual = NULL;
                    break;
                }
            }
        }

        // 4. TRANSICOES ENTRE OS AMBIENTES
        if(portalAtual != NULL && IsKeyPressed(KEY_ENTER)){
            portalPendente = portalAtual; //guardo as informacoes do meu portal
            fase = 1;
            fade = 0.0f; //fade, comeca com brilho normal
        }

        if(fase == 1){

            fade += dt / 0.25f; // vou escurecendo a tela

            if(fade >= 1.0f){
                fade = 1.0f;

                // Troca instantanea: o cenario ja esta na memoria
                cenaAtual = portalPendente->destino;
                gif = &gifs[cenaAtual];

                gif->frameAtual = 0;
                gif->tempo = 0;
                if(gif->textura.id > 0)
                    UpdateTexture(gif->textura, gif->imagem.data); //atualizo a textura

                personagem->x = portalPendente->spawnX; //spawna o personagem com essas posicoes
                personagem->y = portalPendente->spawnY;

                portalPendente = NULL;
                fase = 2;
            }
        }
        else if(fase == 2){

            fade -= dt / 0.25f; // clareia a fase novamente

            if(fade <= 0.0f){
                fade = 0.0f;
                fase = 0; // volto para o estado jogando
            }
        }

        // 5. ANIMACAO DO GIF
        atualizarGif(gif, dt); // fica atualizando o gif constantemente

        // 6. DESENHAR AMBIENTE
        cfg = &cenas[cenaAtual];

        iniciarDesenhoVirtual();
        ClearBackground(BLACK);

        if(gif->textura.id > 0){
            DrawTexturePro(
                gif->textura, //desenha o meu gif
                (Rectangle){0, 0, gif->textura.width, gif->textura.height},
                (Rectangle){0, 0, LARGURA, ALTURA},
                (Vector2){0, 0},
                0.0f,
                WHITE
            );
        }
        else{
            DrawText("GIF nao encontrado:", 40, 230, 22, RED);
            DrawText(cfg->arquivo, 40, 265, 18, WHITE);
        }

        if(IsKeyPressed(KEY_F1))
            mostrarHitbox = !mostrarHitbox;

        if(mostrarHitbox) { //mostro os hitbox dos lugares, e dos portais

            for(int i = 0; i < cfg->total; i++) {
                DrawRectangleRec(cfg->colisoes[i], (Color){255, 0, 0, 70});
                DrawRectangleLinesEx(cfg->colisoes[i], 1, RED);
            }

            // portais em azul
            for(int i = 0; i < totalPortais; i++) {
                if(portais[i].origem == cenaAtual){
                    DrawRectangleRec(portais[i].area, (Color){0, 120, 255, 70});
                    DrawRectangleLinesEx(portais[i].area, 1, BLUE);
                }
            }
        }

        // NPCS DA VILA
        if(cenaAtual == CENA_VILA){ // desenho os npcs
            for(int i = 0; i < NUM_NPCS; i++)
                desenharSprite(npcs[i].sprite, npcs[i].cores, npcs[i].x, npcs[i].y, 3);
        }

        // INIMIGOS VIVOS (o derrotado some depois da batalha)
        for(int i = 0; i < NUM_INIMIGOS; i++){
            Inimigo *ini = &inimigos[i];
            if(ini->cena == cenaAtual && (ini->vida > 0 || batalha.inimigo == ini))
                desenharSprite(ini->sprite, ini->cores, ini->x, ini->y, ini->tamanhoPixel);
        } // desenho os inimigos

        // DESENHA O LINK POR CIMA DO CENARIO
        desenharLink(personagem);

        if(mostrarHitbox) { //retangulos dos hitbox
            DrawRectangleLines(
                (int)(personagem->x + cfg->pesX),
                (int)(personagem->y + cfg->pesY),
                (int)cfg->pesLargura,
                (int)cfg->pesAltura,
                SKYBLUE
            );
        }

        // 7. INFORMACOES NA TELA
        DrawText("WASD ou SETAS para movimentar", 15, 15, 18, WHITE);
        DrawText(TextFormat("VIDA: %d   DEFESA: %d", personagem->vida, personagem->defesa),
                 660, 15, 18, WHITE);

        if(npcPerto >= 0 && falas == NULL){ // desenha a fala se eu estiver perto
            DrawRectangle(230, 475, 440, 40, (Color){20, 25, 40, 230});
            DrawRectangleLines(230, 475, 440, 40, GOLD);
            const char *aviso = "ENTER - Conversar";
            DrawText(aviso, 230 + (440 - MeasureText(aviso, 18)) / 2, 485, 18, WHITE);
        }

        if(falas != NULL)
            desenharDialogo(TextFormat(falas[falaAtual], personagem->nome), nomeFalante); //passo as falas, e o nome do npc q tiver perto

        if(batalha.inimigo != NULL)
            desenharBatalha(&batalha, personagem); // desenho os quadrados da batalha

        if(portalAtual != NULL && fase == 0 && batalha.inimigo == NULL && falas == NULL){
            DrawRectangle(230, 475, 440, 40, (Color){20, 25, 40, 230});
            DrawRectangleLines(230, 475, 440, 40, GOLD);

            int tamanho = MeasureText(portalAtual->texto, 18);
            DrawText(portalAtual->texto,
                     230 + (440 - tamanho) / 2, 485, 18, WHITE);
        } //desenha a fala do portal que estou proximo

        // FADE DA TRANSICAO
        if(fade > 0.0f){
            DrawRectangle(0, 0, LARGURA, ALTURA,
                (Color){0, 0, 0, (unsigned char)(fade * 255)});
        }

        finalizarDesenhoVirtual();

        // 8. VOLTAR AO MENU
        if(IsKeyPressed(KEY_ESCAPE))
            return MENU;
    }

    return SAIR;
}


int main(void){

    // procura a pasta assets ao lado do executavel
    ChangeDirectory(GetApplicationDirectory());

    // Permite redimensionar a janela; F11 alterna entre janela e tela cheia.
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(LARGURA, ALTURA, "Elysandra: O Coração da Essência");

    // A resolucao interna permanece fixa para preservar todos os posicionamentos.
    telaVirtual = LoadRenderTexture(LARGURA, ALTURA);
    SetTextureFilter(telaVirtual.texture, TEXTURE_FILTER_POINT);
    SetExitKey(KEY_NULL); // ESC deixa de fechar a janela
    SetTargetFPS(60);

    InitAudioDevice(); // Funcao Raylib inicializa o audio do computador
    carregarMusicas();

    Personagem heroi = {0}; //comeco com minha struct zerada

    EstadoJogo estado = MENU;
    // do while: executa pelo menos uma vez e testa no final
    do{

        // fechar no X da janela encerra o jogo
        if(WindowShouldClose()) break;

        switch (estado){

            case MENU:
                estado = mostrarmenu();
                break;
            case CRIAR_PERSONAGEM:
                estado = jogar(&heroi);
                break;
            case INTRO_QUARTO:
                TraceLog(LOG_INFO, "Nome do heroi: %s", heroi.nome);
                estado = introducao(&heroi);
                break;
            case JOGO:
                estado = jogargame(&heroi);
                break;
            case GAME_OVER:
                estado = telaGameOver();
                break;
            case CREDITOS:
                estado = telaCreditos();
                break;
            case INSTRUCOES:
                estado = mostrarInstrucoes();
                break;
            case OPCOES:
                estado = mostrarOpcoes();
                break;
            default:
                estado = SAIR;
                break;
        }
    } while(estado != SAIR);

    descarregarTodasCenas();
    descarregarMusicas();
    CloseAudioDevice();
    UnloadRenderTexture(telaVirtual);
    CloseWindow();

    return 0;
}
