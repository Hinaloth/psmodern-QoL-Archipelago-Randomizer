# PSModern Randomizer and QoL

[English](README.md) | Português (Brasil)

> [!IMPORTANT]
> Este é um projeto não oficial de fãs e **não inclui dados do jogo**. Você
> precisa da sua própria cópia do cartucho **Phantasy Star** do Sega Master
> System (US Rev-A ou a versão brasileira da Tec Toy).

**Phantasy Star com randomizador de itens, suporte ao multiworld do
[Archipelago](https://archipelago.gg) e opções extras de qualidade de vida.**
Ele se baseia no [PSModern](https://github.com/carbiecarbie/psmodern), uma
reimplementação em C++ do original do Master System que roda a partir da
imagem do seu próprio cartucho. Tudo sobre o jogo em si, as plataformas, os
controles, a tela larga, as traduções e as outras opções está no
[README do PSModern](https://github.com/carbiecarbie/psmodern/blob/main/README.pt-BR.md);
esta página trata do que esta versão acrescenta.

Tudo o que foi acrescentado começa desligado. Sem o randomizador e com todas as
opções desligadas, o jogo se comporta como o PSModern, igual ao cartucho.

<p align="center">
  <img src="docs/images/randomizer.png" alt="A tela inicial com o Aleatorizador em Jogar, e a tela do randomizador com uma semente e seus ajustes">
</p>

## Do que você precisa

- A imagem do seu cartucho de Phantasy Star, descompactada: a versão US Rev-A
  (SHA-1 `07fcf297be4f4c9d92cd3f119a7ac48467e06838`) ou a versão brasileira da
  Tec Toy (`fd8dad6acb6fa75dc8e9bbaea2a7e9fd486fc2dd`).
- Esta versão do PSModern, nos Releases deste repositório (Windows), ou
  compilada a partir do código (abaixo).
- Para o Archipelago: `psmodern.apworld`, nos mesmos Releases, e o Archipelago
  0.6.7 ou mais recente.

## O randomizador

**Aleatorizador**, em **Jogar** na tela inicial, começa um jogo para um jogador em
que os itens mudaram de lugar entre os pontos que os dão: baús das masmorras,
recompensas de chefes e de lutas, presentes da história, os dois itens
enterrados e as lojas. Digite ou sorteie uma semente e escolha o que muda:

| Ajuste | O que faz |
| --- | --- |
| Lojas | Misturadas (padrão): o que as lojas vendem também é misturado. Originais deixa as lojas como estão. |
| Baús de dinheiro | Misturados: os mesetas dos baús das masmorras são misturados com os itens. |
| Companheiros progressivos | Myau, Odin e Noah (Lutz) viram itens; eles continuam se juntando na ordem de sempre. |
| Conversas como checks | Suelo, os moradores de Uzo e Casba, o líder de Sopia e o ancião de Eppi dão um item; os quatro últimos também dizem onde está um dos seus itens-chave. |
| Itens-chave baratos | Um item-chave numa loja custa 1 meseta. |
| Baús vazios | Originais (padrão), Misturados, ou Preenchidos com itens comuns. |
| EXP como item | Não (padrão), Sim ou Máximo: pacotes de experiência substituem itens comuns e pequenas quantias (Máximo passa da experiência do nível 30). |

Toda semente pode ser terminada: a lógica coloca cada item-chave onde você
consegue chegar com o que veio antes. O que as pessoas lhe dão é anunciado numa
nota na parte de baixo da tela, já que as falas delas ainda citam o item
original. Cada semente tem seus próprios saves, separados dos comuns, com uma
lista de onde foi parar cada coisa; uma versão mais nova nunca muda os itens de
uma semente já começada. As mesmas sementes começam pela linha de comando com
`--randomizer <semente>` ([detalhes](docs/player-controls.md), em inglês).

O randomizador e o mundo do Archipelago usam uma só lógica: as regras do
apworld são exportadas do próprio código do randomizador e conferidas com ele,
então uma regra que muda para um muda para os dois.

## Archipelago

O cliente do Archipelago vem embutido no jogo: sem emulador, sem script Lua,
sem patch para aplicar. Seus baús, recompensas, presentes, itens enterrados e
itens de loja guardam itens de todos os jogos da sala, e os seus ficam
espalhados pelos deles. O objetivo é derrotar Dark Falz.

O [guia de instalação](ap/apworld/psmodern/docs/setup_en.md) (em inglês)
explica os passos com mais detalhes, com o rastreador e a solução de problemas.

1. Coloque `psmodern.apworld` na pasta `custom_worlds` do Archipelago. Deixe só
   uma cópia ali: duas cópias do mesmo mundo fazem a geração falhar.
2. Faça seu arquivo de opções (YAML); o Launcher do Archipelago pode escrever
   um modelo para **Phantasy Star (PSModern)**. Gere e hospede a sala como para
   qualquer outro jogo.
3. Abra o PSModern (na primeira vez, **Escolher arquivo de ROM** escolhe a imagem do
   seu cartucho) e escolha **Archipelago** na tela inicial. Digite o servidor
   (por exemplo `archipelago.gg:38281`), o nome do seu slot e a senha, se
   houver, e depois **CONNECT**. Ctrl+V cola.

As opções do YAML são os ajustes do randomizador acima, com os nomes em inglês
(o Sim de EXP como item se chama Standard lá), mais **Item Delivery**:
Local Items (padrão) deixa seus próprios itens no seu mundo, como no
randomizador; Remote Items põe um substituto em cada local, e todos os seus
itens vêm do servidor. Um item de outro jogador aparece como um substituto com
o nome dele. Os nomes dos itens mostram sua importância em cores (progressão
dourado, útil azul, comum cinza, armadilha vermelho) nas notas e, com as
janelas Aprimoradas, nas mensagens do jogo e nas lojas.

O jogo continua se o servidor cair: o que você encontra fica guardado e é
enviado quando ele voltar a responder, mesmo depois de reiniciar, e **PLAY
OFFLINE (LAST SLOT)** começa o seu último slot sem servidor. Se a sala voltar
em outra porta, conecte de novo com o novo endereço e o mesmo slot.

Um pacote do [PopTracker](https://github.com/black-sliver/PopTracker), com a
lógica do mundo, um mapa por andar de masmorra e rastreamento automático de
itens, locais e de onde você está, fica em
[PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker).

## Qualidade de vida

Ficam em **Opções**, **Qualidade de vida**, além das opções do próprio
PSModern. Funcionam em qualquer jogo, com ou sem randomizador, e todas começam
desligadas (Dark Falz em 100%).

| Opção | O que faz |
| --- | --- |
| Chaves das portas | Numa masmorra, um botão abre uma porta trancada quando a Dungeon Key ou a Miracle Key está na bolsa, e uma porta mágica quando a Miracle Key está. |
| Cursor dos menus | Os menus abrem onde você deixou o cursor, até o fim da sessão. |
| Botão do Hovercraft | No mapa-múndi, um botão embarca no Hovercraft quando você está de frente para o mar com ele na bolsa, e desce quando está de frente para a terra. |
| Mapa revelado | O automapa mostra cada andar da masmorra inteiro. |
| Paredes falsas | O automapa hachura as passagens escondidas do jogo até você atravessá-las. |
| Alçapões | O automapa mostra os alçapões antes da queda. |
| Dark Falz | Vida e ataque dele em 100%, 75%, 50% ou 25% dos do cartucho. |
| Voltar para casa | Uma ação, confirmada duas vezes: o grupo sai de qualquer masmorra e chega perto da casa de Alis, em Camineet, onde o FLY o deixaria. Uma saída para qualquer travamento. |

<p align="center">
  <img src="docs/images/options-pages.png" alt="A página Qualidade de vida em Voltar para casa, a página Jogabilidade e a página Imagem e som em português">
</p>

Os [controles](docs/player-controls.md#in-game-options) (em inglês) descrevem
cada uma em detalhes.

## O que muda em relação ao original

Um jogo randomizado segue as regras do original, mas os itens podem chegar em
qualquer ordem que a lógica permita, e algumas regras tiveram de ser definidas
para isso. Espere o seguinte:

- **O Hovercraft pode vir primeiro.** Sozinho, ele abre Gothic, Loar, Abion e
  Bortevo pela água, e é o único caminho para a torre da ilha perdida e a
  masmorra de Drasgow. A pé, o caminho é o bueiro, que abre com o recrutamento
  de Noah (Lutz) na caverna Maharu (o Road Pass, o Passport e a carta do
  Governador), e não com Noah no grupo.
- **Motavia e Dezoris sem a nave de Luveno.** O Road Pass, o Passport e o
  Hovercraft chegam a Uzo, Casba e suas cavernas contornando o mar de Motavia a
  partir de Paseo, e a Dezoris a partir de Uzo. Sopia sempre exige o Gas
  Shield, e o Mirror Shield da ilha do lago só pode ser desenterrado depois que
  o líder de Sopia falar.
- **A nave de Luveno antes do Land Rover** deixa Paseo, suas lojas e a caverna
  Maharu isoladas até você ter o Land Rover, ou o Hovercraft. Visite-os antes
  de pegar a nave, se puder.
- **O espaçoporto de Palma sem o Road Pass é uma armadilha.** Pelo lado de
  Gothic dá para entrar nele, mas as saídas, para Gothic e para Camineet,
  exigem o Road Pass, e o Passport só leva ao espaçoporto de Paseo, cuja
  entrada para Paseo também exige o Road Pass. Sem ele, só o FLY, um Transer
  ou Voltar para casa tiram você de lá. A lógica nunca manda você para lá sem
  o Road Pass, então a loja e o escritório de passaportes só contam com ele.
- **Uma saída de masmorra** é a Flute (que nunca se gasta), ou a magia EXIT de
  Myau ou de Noah. O Escaper só serve para fugir de lutas, e o Transer e o FLY
  só funcionam fora de masmorras. A torre da Medusa exige a Dungeon Key ou uma
  saída, porque um alçapão no primeiro andar leva para trás de portas
  trancadas. O alçapão da masmorra do Escudo Lacônico é a armadilha do
  original: a sala fechada só conta quando você tem uma saída.
- **A lógica pede Myau ou Noah, não o nível deles.** TRAP, que desfaz um
  alçapão, é a segunda magia de campo de Myau (nível 15); EXIT é a terceira
  dela e a segunda de Noah. Um companheiro novo pode ainda não conhecê-las.
- **Presentes que você já carrega.** Um presente, vendedor ou ponto enterrado
  que não daria nada porque você já carrega o item dá o item assim mesmo na
  primeira vez, para que o local nunca se perca.
- **Itens-chave não podem ser vendidos nem largados**, e uma loja vende cada um
  uma vez só, porque a semente tem uma cópia de cada.
- **Eventos definidos.** O velho de Bortevo só dá o Hovercraft depois que o
  morador de Casba falar dele, com Hapsby na bolsa. As nozes de Laerma pedem um
  segundo Laconian Pot, além do que a troca de Myau leva. O Governador não dá
  nada depois que Noah entra no grupo, e o escritório de passaportes de Palma
  não vende nada depois que a nave é sua, então os dois só guardam itens
  comuns. A Flash nunca é embaralhada: as lojas que a vendem continuam
  vendendo.
- **O castelo voador**, como no original: depois de Lassic, você precisa do FLY
  ou de um Transer para voltar e terminar o jogo, ou de Voltar para casa.

O [guia do jogador](ap/apworld/psmodern/docs/en_Phantasy%20Star%20(PSModern).md)
(em inglês) tem a lista completa, e o
[capítulo do randomizador](docs/how-it-works/randomizer.md) (em inglês)
explica como cada regra foi definida.

## Compilando a partir do código

Compile como o PSModern; veja o
[README dele](https://github.com/carbiecarbie/psmodern/blob/main/README.pt-BR.md)
e [docs/development.md](docs/development.md) (em inglês). O cliente do
Archipelago vem ligado por padrão (`-DPSMODERN_ARCHIPELAGO=OFF` o deixa de
fora); suas dependências, a exportação dos dados do apworld e as verificações
de ponta a ponta estão em [ap/README.md](ap/README.md) (em inglês).

## Projetos relacionados

- [PSModern](https://github.com/carbiecarbie/psmodern): a reimplementação em
  que este se baseia.
- [PhantasyStarModern-AP-Poptracker](https://github.com/Hinaloth/PhantasyStarModern-AP-Poptracker):
  o pacote do PopTracker.

## Licença

GPL-3.0-or-later, como o PSModern: veja [LICENSE](LICENSE).
