# PhantasyStarModern-AP

[English](README.md) | Português (Brasil)

> [!IMPORTANT]
> Este é um projeto não oficial de fãs e **não inclui dados do jogo**. Você
> precisa da sua própria cópia do cartucho **Phantasy Star** do Sega Master
> System (US Rev-A ou a versão brasileira da Tec Toy).

**Phantasy Star para o [Archipelago](https://archipelago.gg)**, o randomizador
multiworld. O jogo roda no
[PSModern](https://github.com/carbiecarbie/psmodern), uma reimplementação em
C++ do original do Master System, com o cliente Archipelago embutido: sem
emulador, sem script Lua, sem patch para aplicar. Seus baús, recompensas de
lutas, presentes da história, itens enterrados e itens de loja guardam itens
de todos os jogos da sala, e os seus ficam espalhados pelos deles. O objetivo
é derrotar Dark Falz.

## Do que você precisa

- A imagem do seu cartucho de Phantasy Star (US Rev-A ou Tec Toy).
- O PSModern com o cliente Archipelago, nos Releases deste repositório (ou
  compilado a partir do código, abaixo).
- `psmodern.apworld`, nos mesmos Releases, e o Archipelago 0.6.7 ou mais
  recente.

## Preparando

O [guia de instalação](ap/apworld/psmodern/docs/setup_en.md) (em inglês)
explica isto com mais detalhes, com o rastreador e a solução de problemas.

1. Coloque `psmodern.apworld` na pasta `custom_worlds` do Archipelago. Deixe
   só uma cópia ali: duas cópias do mesmo mundo fazem a geração falhar.
2. Faça seu arquivo de opções (YAML); o Launcher do Archipelago pode escrever
   um modelo para **Phantasy Star (PSModern)**. Gere e hospede a sala como
   para qualquer outro jogo.
3. Abra o PSModern (na primeira vez, **Choose ROM file** escolhe a imagem do
   seu cartucho) e escolha **ARCHIPELAGO** na tela inicial. Digite o servidor
   (por exemplo `archipelago.gg:38281`), o nome do seu slot e a senha, se
   houver, e depois **CONNECT**. Endereços e senhas podem ser colados com
   Ctrl+V.

O jogo continua se o servidor cair: o que você encontra fica guardado e é
enviado quando ele voltar a responder, mesmo depois de reiniciar, e **PLAY
OFFLINE (LAST SLOT)** começa o seu último slot sem servidor. Se a sala voltar
em outra porta, conecte de novo com o novo endereço e o mesmo slot.

## Opções

| Opção | O que faz |
| --- | --- |
| Item Delivery | Local Items (padrão): seus próprios itens ficam no seu mundo, como no randomizador. Remote Items: cada local guarda um substituto, e todos os seus itens vêm do servidor. |
| Shuffle Shop Stock | Ligada por padrão: os itens das lojas são locais. Desligada deixa as lojas como no original. |
| Shuffle Money Chests | Os mesetas dos baús das masmorras são embaralhados com os itens. |
| Progressive Companions | Myau, Odin e Noah viram itens; eles continuam se juntando na ordem de sempre. |
| NPC Checks | Suelo, os moradores de Uzo e Casba, o líder de Sopia e o ancião de Eppi dão um item; os quatro últimos também dão uma dica de um dos seus itens de progressão. |
| Cheap Key Items | Um item de progressão numa loja custa 1 meseta. |
| Empty Chests | Vanilla (padrão), Shuffled ou Filled com itens comuns. |
| XP as Item | Off (padrão), Standard ou Max: pacotes de experiência substituem itens comuns e pequenas quantias. |

O [guia do jogador](ap/apworld/psmodern/docs/en_Phantasy%20Star%20(PSModern).md)
(em inglês) explica a lógica e as regras próprias do jogo: presentes que você
já carrega, os caminhos para Gothic, Motavia e Dezoris, o TRAP de Myau e a
volta do castelo voador.

## No jogo

- Os itens encontrados e recebidos são anunciados numa nota, com quem enviou
  ou quem recebeu. Com as janelas Enhanced, os nomes dos itens ganham as cores
  do Archipelago (progressão roxo, útil azul, comum ciano, armadilha salmão)
  nas mensagens e nas lojas.
- Um item de outro jogador aparece como um substituto com o nome dele.
- As opções de qualidade de vida do PSModern estão todas aqui (Opções,
  Qualidade de vida): chaves das portas, memória do cursor dos menus, o botão
  do Hovercraft, o mapa revelado, paredes falsas e buracos no automapa, e uma
  opção **Dark Falz** (100%, 75%, 50% ou 25% do HP e do ataque dele). Todas
  começam desligadas, ou em 100%. Veja os
  [controles](docs/player-controls.md#in-game-options) (em inglês).

## Rastreador

Um pacote do [PopTracker](https://github.com/black-sliver/PopTracker) com a
lógica do mundo, um mapa por andar de masmorra e rastreamento automático de
itens, locais e de onde você está:
[PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker).

## Compilando a partir do código

Compile como o PSModern; veja o
[README dele](https://github.com/carbiecarbie/psmodern/blob/main/README.pt-BR.md)
e [docs/development.md](docs/development.md) (em inglês). O cliente
Archipelago vem ligado por padrão (`-DPSMODERN_ARCHIPELAGO=OFF` o deixa de
fora); suas dependências, a exportação dos dados do apworld e as verificações
de ponta a ponta estão em [ap/README.md](ap/README.md) (em inglês).

## Projetos relacionados

- [PSModern](https://github.com/carbiecarbie/psmodern): a reimplementação em
  que este se baseia. O README dele cobre o jogo em si, as plataformas e os
  controles.
- [psmodern-randomizer-and-qol](https://github.com/Hinaloth/psmodern-randomizer-and-qol):
  o randomizador de itens para um jogador e as opções de qualidade de vida em
  que esta edição se baseia.

## Licença

GPL-3.0-or-later, como o PSModern: veja [LICENSE](LICENSE).
