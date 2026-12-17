# Snake Game

Jogo da cobrinha feito em C++20 com [SFML 3.1](https://www.sfml-dev.org), criado para estudar desenvolvimento de jogos.

![Partida do Snake Game](docs/screenshot.png)

## Sobre o jogo

A cobra anda pelo gramado, cresce a cada fruta e morre se bater na borda de barro ou no próprio corpo. Quem ocupar as 198 casas do gramado vence.

- Telas de menu, pause, configurações, game over e vitória, com mouse e teclado
- Música e efeitos sonoros com volume ajustável
- Teclas de movimento configuráveis, salvas em `settings.cfg`
- Sprites em pixel art desenhados no Aseprite

## Download e instalação

1. Na página de [Releases](https://github.com/JelsonJr/SnakeGame/releases/latest), baixe o arquivo `SnakeGame-Setup-<versão>.exe`.
2. Execute o instalador. Ele não pede permissão de administrador e instala o jogo na sua pasta de usuário (`%LOCALAPPDATA%\Programs\Snake Game`).
3. Se aparecer o aviso "O Windows protegeu o computador", clique em **Mais informações** e depois em **Executar assim mesmo**. O aviso aparece porque o instalador não tem assinatura digital.
4. Abra o jogo pelo atalho no menu Iniciar ou, se você marcou essa opção na instalação, pela área de trabalho.

Requisito: Windows de 64 bits.

Para desinstalar, vá em **Configurações > Aplicativos > Aplicativos instalados**, procure **Snake Game** e escolha **Desinstalar**.

## Controles

| Tecla | Ação |
| --- | --- |
| W A S D ou setas | Mover a cobra (configurável) |
| Esc ou P | Pausar e continuar |
| Enter ou Espaço | Confirmar nos menus |
| F3 | Mostrar o contador de FPS |

## Como compilar

1. Instale o Visual Studio com a carga de trabalho **Desenvolvimento para desktop com C++**.
2. Baixe o SFML 3.1.0 para Visual C++ (64 bits) e extraia em `C:\SFML-3.1.0`. Se usar outra pasta, altere a macro `SFML_DIR` no `SnakeGame.vcxproj`.
3. Abra o `SnakeGame.sln`, escolha `x64` e compile. O pós-build copia as DLLs do SFML e a pasta `assets` para a pasta do executável.

## Arte (Aseprite)

Os sprites foram desenhados no [Aseprite](https://www.aseprite.org). Os arquivos `.aseprite` são os **arquivos-fonte** usados para criar os sprites: para mudar a arte, edite o `.aseprite` e exporte de novo o PNG correspondente.

| Arquivo-fonte | Gera | Conteúdo |
| --- | --- | --- |
| `assets/sprites/snake.aseprite` | `assets/sprites/snake.png` | Cabeça, corpo, curva, cauda e fruta |
| `assets/sprites/grass.aseprite` | `assets/sprites/grass.png` | Quatro detalhes de grama |
| `assets/sprites/icon.aseprite` | `assets/sprites/icon.png` | Ícone usado na janela do jogo e no .exe |

As duas primeiras peças tem 16 × 16 pixels no Aseprite. Exporte em **400%**, para que cada quadro tenha 64 × 64 pixels, o tamanho de uma casa do tabuleiro.
A última tem 32x32 pixels, exportada em **100%** para o ícone da janela e **400%** para o .ico dos .exe.

## Créditos

- **Fontes** (SIL Open Font License 1.1, licenças em `assets/fonts/OFL-*.txt`)
  - Jersey 10: The Soft Type Project Authors ([github.com/scfried/soft-type-jersey](https://github.com/scfried/soft-type-jersey))
  - Pixelify Sans: The Pixelify Sans Project Authors ([github.com/eifetx/Pixelify-Sans](https://github.com/eifetx/Pixelify-Sans))
- **Música** (CC0): "Title Screen" e "Level 1", de Juhani Junkala (Retro Game Music Pack)
- **Efeitos sonoros** (CC0): [Kenney](https://kenney.nl), pacotes Interface Sounds, Digital Audio e Music Jingles
- **Biblioteca**: [SFML](https://www.sfml-dev.org) (licença zlib/png)

Desenvolvido por [JelsonJr](https://github.com/JelsonJr).
