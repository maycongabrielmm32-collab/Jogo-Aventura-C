# Jogo de Aventura em C

Jogo de aventura 2D desenvolvido em **C com a biblioteca raylib**, criado como Trabalho Prático Final da disciplina de Linguagens de Programação do curso de ADS do IFTM Campus Patrocínio.

![Tela de fundo do jogo](assets/fundo.png)

## Sobre o projeto

O jogador acorda em casa, conversa com o avô, explora a vila de Valedouro, atravessa as ruínas do Santuário da Essência e enfrenta o chefe Noxar. O projeto foi construído para praticar os conteúdos da disciplina em um jogo completo e jogável.

## Funcionalidades

- Menu principal, instruções, opções e créditos
- Tela para digitar o nome do personagem
- Introdução com cenas ilustradas e diálogos
- Exploração de cenários: quarto, sala, vila, ruínas e sala do chefe
- NPCs com diálogos na vila
- Sistema de combate contra inimigos e chefe final
- Sprites desenhados por matrizes 16x16 no próprio código
- Colisões com móveis e limites dos cenários
- Músicas por ambiente e tela de game over
- Resolução virtual adaptável a diferentes tamanhos de janela

## Tecnologias e conceitos aplicados

- Linguagem C
- raylib para janela, desenho, entrada e áudio
- Structs, vetores e matrizes
- Strings e manipulação de texto
- Funções com parâmetros e retorno
- Estruturas de decisão e repetição
- Máquina de estados para telas e cenários

## Estrutura

```text
.
├── zelda.c
└── assets/
    ├── fundo.png
    ├── digitarnome.png
    ├── intro/
    ├── cenarios/
    └── musica/
```

As pastas `assets/cenarios` e `assets/musica` recebem os GIFs dos cenários e as trilhas em formato `.ogg` usados pelo jogo.

## Como compilar e executar

Pré-requisito: ter a [raylib](https://www.raylib.com/) instalada e configurada no compilador.

No Windows, com MinGW e raylib configurados:

```bash
gcc zelda.c -o zelda.exe -lraylib -lopengl32 -lgdi32 -lwinmm -lm
./zelda.exe
```

No Linux, com raylib instalada:

```bash
gcc zelda.c -o zelda -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
./zelda
```

Execute o jogo a partir da pasta raiz do projeto, para que os caminhos da pasta `assets` sejam encontrados.

## Autor

**Maycon Gabriel Alves da Silva**  
Estudante de Análise e Desenvolvimento de Sistemas no IFTM Campus Patrocínio.
