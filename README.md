# Drill Z — porte para C++ (raylib)

Porte do jogo `Drill_Z.html` (HTML + Three.js) para C++ com [raylib](https://www.raylib.com/).
Windows, Linux e macOS primeiro; Android depois (mesmo código, raylib suporta).

## Estado atual

| Marco | O quê | Estado |
|---|---|---|
| 0 | Extrair todos os dados embutidos do HTML para arquivos | **Feito** (`tools/extract_assets.py`) |
| 1 | Carregar e mostrar o mapa de São Francisco, câmera livre | **Escrito** — compila contra a API do raylib (checado só a sintaxe com stubs); **ainda não rodado numa janela real** |
| 2 | Player CJ: esqueleto, skinning, animações, física, colisão com o mapa, câmera 3ª pessoa, controles teclado + toque | **Escrito e testado sem janela** (`dev/run_headless_test.sh`); falta rodar numa janela real |
| 3 | Carros: modelos, física (portada de `carPhys`), entrar/sair, motorista sentado, câmera de perseguição | **Escrito e testado sem janela**; falta rodar numa janela real |
| 4 | Armas e tiros (12 armas, recarga, recuo, partículas) | **Escrito e testado sem janela**; itens/roupas (`outfit_db.json` + `ofpack.bin`) ficam para depois |
| 5 | Zumbis: 6 tipos, 15 modelos, 50 animações, IA, navegação A*, ondas, vômito do boomer, empurrão, HUD de vida/onda/mortes | **Escrito e testado sem janela** (`dev/test_zombies.cpp`); falta rodar numa janela real |
| 6 | Soldados/polícia (IA a pé + viaturas), loja da delegacia e armaria, airdrop com sinalizador, itens no chão, kit/colete/capacete, minimapa, save, áudio, menu de modos | **Escrito e testado sem janela** (`dev/test_enemies.cpp`); falta rodar numa janela real |
| 7 | Save, áudio, multiplayer (PeerJS → TCP direto por IP:porta) | Save e áudio: escritos e testados sem janela. **Co-op de zumbis escrito e testado em 127.0.0.1** (host + cliente no mesmo processo); falta testar entre duas máquinas |
| 8 | Build Android (APK/AAB assinados com a chave `drill_z_signkey.p12`) | **Arquivos escritos, NÃO testados** (`android/`, veja `android/README.md`); save já usa a pasta interna do app |

## Como compilar

Precisa de CMake 3.16+, um compilador C++17 e internet na primeira vez (baixa o raylib 5.5).

```bash
cmake -S . -B build
cmake --build build -j
./build/drillz            # Windows: build\Debug\drillz.exe ou build\drillz.exe
```

Rode a partir da raiz do projeto (ou passe a pasta de assets: `drillz caminho/assets`).

**Controles (PC):** WASD mover · **Shift corre rápido** (gasta fôlego) · mouse câmera · **botão esquerdo (ou F) atira** ·
**botão direito mira** · **Q empurra os zumbis** · **R recarrega** · **1–9 ou roda do mouse troca de arma** · Espaço pular · C ou Ctrl agachar ·
**E entrar/sair do carro** (a menos de 3 m) · no carro: W/S acelera/ré, A/D esterça, Espaço ou tiro = freio de mão,
mouse orbita a câmera · K animação de morte (teste) · **F5 libera todas as armas (teste)** · F1 caixas de colisão ·
F2 marcadores (casa vermelho, loja amarelo, viaturas azul, delegacias verde) · F3 câmera livre.
**Celular (modo toque, automático no Android):** joystick na metade esquerda, arrastar na direita = câmera,
botões FOGO, PULAR (no carro vira freio de mão), ENTRAR, AGACHAR, RECARR, TROCAR, MIRAR e CORRER. No PC dá para ver a interface com `drillz --touch` (o toque real só será testado no Android).

Se o mapa não aparecer ou aparecer deformado, me mande o log do terminal.

## Estrutura

```
assets/map_sf/        mapa: header.json, meta.txt, tiles.bin, H/F/B/geo.bin, texN.jpg|png
assets/zombies/       meshes/ (zm_XX.json+.bin), textures/ (*.jpg), anims/ (*.json+.bin)
assets/pack/          ofpack.bin (modelos de itens/roupas, 4,2 MB)
data/                 player_cj.json, outfit_db.json, cars.json
reference_js/         game_logic.js — a lógica original (4.743 linhas) para portar por partes
src/                  código C++ (map_sf, character, player, vehicle, weapons, input, peoplenav, zombies, main)
tools/extract_assets.py   regenera tudo a partir do Drill_Z.html
```

Para regenerar: `python3 tools/extract_assets.py Drill_Z.html .`

## Formatos (descobertos lendo o JS original)

**Mapa (`sfmap`)** — escala 0,55, limites jogáveis X −216..216, Z −312..312.
- `H.bin`: Int16, 512×704, delta por linha (acumula em x), unidade 1/32 m. Origem em (HX0=−256, HZ0=−352), 1 px = 1 m.
- `F.bin`: UInt8 por px. bit0 andável, bit1 rua, bit2 calçada, bit3 dentro da cidade.
- `B.bin`: Int32×6 por caixa (4.380): `cx, cz, meio-x, meio-z, y_min, y_max`, unidade 1/32 m.
- `geo.bin` + `tiles.bin`: 707 tiles. Por tile: posições Int16×3 (/64, + origem ox/oz), normais Int8×4 (/127), UV Float32×2, índices Uint16. Material = `texN` ou cinza (`t = −1`); `al=1` usa alpha test 0,45.
- `poi`: casa, 3 viaturas, loja, 7 delegacias (em `meta.txt`).

**Malhas de zumbi (`zm_XX`)** — `.json`: `bones` (nome + pai), `rest` (pose, 36 ossos × 6 floats), `groups` (material/textura), `nV`, `nI`. `.bin`: vértices/índices (layout a confirmar no marco 5).

**Animações (`za`)** — `.json`: `nodes` + dados de curvas; `.bin`: chaves.

**`ofpack.bin`** — blocos binários indexados por `data/outfit_db.json` → `models[nome]` com offsets `p` (pos Uint16), `n` (normal Int8), `u` (UV Uint16), `j`/`w` (juntas/pesos Uint8×4), `i` (índices Uint16), `nv`, `ni`.

## Player (marco 2)

`assets/player/`: `skeleton.bin` (47 nós: pai, translação, rotação xyzw, escala; 42 juntas; matrizes inversas de bind),
`skeleton.txt` (nomes), `mesh0..3.bin` (pos, normal, uv, juntas uint8×4, pesos float×4, índices), `tex0..3.png`,
`clips/*.bin` (10 animações: Idle, Walking, Running, Crouch_Idle, Crouched_W, Jump, Die, Driving, Sitting_Idle, Hit).
Skinning por CPU com a mesma conta do JS (`juntaMundo × IBM`), escala 1,8/3,29 e giro de π no modelo.
As fórmulas de peso das animações, os fatores de velocidade e o ajuste do quadril foram copiados do `drv()` original.

O que o teste sem janela confirmou: altura do corpo parado 1,72 m, agachado 1,31 m, caído 0,49 m;
correndo a 5,5 m/s seguindo o relevo; pulo de ~0,95 m com retorno ao chão; colisão com as caixas do mapa.

**Valores do jogo original** (`spdNow`/`stepPl` do JS): corrida 6 m/s, sprint 9,5 (gasta 22 de fôlego/s; recupera 12/s andando e 22/s parado; trava até 30), mirando 3,6, agachado 3, pulo 6,2 m/s, gravidade 18.
Único valor estimado: o raio de colisão do player (0,4 m, em `src/player.hpp`).

## Carros (marco 3)

`assets/cars/car1` (civil) e `car2` (viatura): `part_*.bin` (body, bodyG = vidros, doorL/R, wheel0..3, sirenL/R),
`tex.png`, `car.txt` (bounding box, banco, rodas, dobradiças das portas). Formato de cada peça: int32 nv, ni · float pos[nv·3] ·
float normal[nv·3] · float uv[nv·2] · uint16 índices[ni].
Física copiada do JS sem constantes estimadas: `carPhys` (aceleração, freio, ré, esterçamento que diminui com a velocidade,
rampa), `carCollide` (3 círculos de raio 1 m a −1,35/0/+1,45 m contra as caixas do mapa), `updCarTr` (pitch/roll/altura pelo relevo).
Velocidade máxima 25 m/s (civil) e 21 m/s (viatura). O teste sem janela mostrou 83 km/h após 4 s e nenhuma
invasão de caixas de colisão.
No jogo nascem 1 carro civil perto do player e 1 viatura em cada ponto de viatura (3); a direção inicial (yaw 0) é arbitrária.

## Armas (marco 4)

`src/weapon_data.inc` é **gerado** por `tools/gen_weapons.py` direto do JS: tabela `WP` (cadência, dano, balins, espalhamento, recuo,
ponta do cano, alcance corpo a corpo), tabela `AM` (pente, reserva, tempo de recarga) e os 71 blocos/cilindros dos modelos
procedurais das 12 armas (AK-47, pistola, SMG, escopeta, sniper, LMG, revólver, DMR, faca, taco, espada, panela).
Lógica portada de `shoot`/`shoot1`/`stepFx`: balas a 110 m/s em passos de 0,3 m, vida 1,8 s, espalhamento
`spr·(1−0,65·mira)·(agachado ? 0,8 : 1)`, recarga com auto-recarga 0,35 s após o último tiro, recuo, partículas de impacto
(terreno, caixa, carro, inimigo). Grade espacial de 16 m para o teste bala×caixa (idêntica à força bruta em 40 000 pontos).
Você começa só com a AK-47 (como no original); as outras vêm do airdrop/loja (ainda não portados) — **F5** libera todas.

**Diferenças em relação ao original:**
- No JS a arma é presa à câmera (visão em 1ª pessoa); aqui o jogo está em 3ª pessoa, então a arma fica na mão direita do CJ
  apontando para o ponto da mira. Os braços do CJ ainda não levantam para mirar (precisa de IK/animação de mira).
- Clarão da boca simplificado (esfera aditiva); sem som ainda.
- `onMelee` e o callback de acerto em inimigos existem mas só ganham alvos no marco 5 (zumbis/polícia).

## Zumbis (marco 5)

`src/zombies.*` porta `ZT`, `zModel`, `zClip`, `zPick`, `zAnim`, `zHostTick`, `zDamage`, `startWave`, `spawnZ`, o vômito do boomer,
`zPushAt` e o golpe corpo a corpo do JS. `src/peoplenav.*` porta `pnBuild`/`pnLos`/`pnPath` (grade de 0,6 m + A*).
`src/minijson.hpp` lê os `.json` de malhas e animações.

- **Tipos** (valores do `ZT` do JS): COMUM, HUNTER (salta), TANK (40 de vida, soco forte e tremor de câmera), BOOMER (vomita, cega e chama a horda;
  explode ao morrer), CRAWLER, SCREAMER (grito que enfurece a horda). Anel colorido no chão + nome na tela para os especiais.
- **Ondas:** `5 + 4·onda` zumbis (máx. 70), tank a cada 5 ondas, 12 % dos comuns fingem de mortos e levantam a partir da onda 3.
  Matar devolve munição à arma atual. Morrer: tela de morte; R / Espaço / clique reinicia.
- **Modelos:** CPU skinning (36 ossos), animações a 30 fps com crossfade, mesma conta do JS (`Rot(Y,π)·Rot(X,−π/2)·0,0115`). Altura medida: 1,61 m andando.
- **Teste sem janela:** onda 1 = 9 zumbis, nascem a 49–82 m, chegam ao jogador parado em 25 s e atacam; tiro, golpe e empurrão acertam.

**Diferenças em relação ao original:**
- Sem rede: o jogador é o único alvo (nada de `mp.rp`).
- O JS limita os zumbis a ±98 m (sobra do mapa antigo); aqui eles usam os limites do mapa SF (216 × 312 m).
- Sem o campo de fluxo `ffNext` (atalho de rota quando o alvo está perto do player); quem fica sem rota segue em linha reta.
- Árvores/pedras (círculos colocados por `place()` no JS) ainda não existem no C++, então só as caixas do mapa bloqueiam zumbis.
- Carros empurram zumbis pela caixa do carro; atropelar ainda não existe.
- Ainda sem: queda de itens (`dropRoll`), suprimentos por onda, kit médico, colete, som.

## Modos, polícia, loja, airdrop, minimapa, save e áudio (marco 6)

**Menu inicial:** ZUMBIS, SOLDADOS E POLÍCIA, CONTINUAR (se existir `drillz_save.txt`), CO-OP: HOSPEDAR e CO-OP: ENTRAR. Clique/toque nos botões ou use F1..F5 (as teclas 1..5 digitam no campo de IP).

- **Soldados e polícia** (`src/enemies.*`, porte de `updEnemy`, `squadTick`, `findCover`, `eFire`, `polDispatch`): 5 tipos (patrulha, policial, militar,
  SWAT, pesado) com os valores do JS; 18 inimigos pela cidade; modos decidir / ficar / strafe / avançar / flanquear / procurar / ir à cobertura / esconder /
  tiro cego / espiar; esquadrão (atacantes × cobertura × flanco); mira que melhora com o tempo parado, recarga, tiros que cegam; o tiro do jogador faz barulho
  e alerta os vizinhos. Matar dá $60. **A cada 3 mortes uma viatura sai da delegacia**, segue as ruas até ~26 m do jogador (A* em grade de 4 m + ré quando trava)
  e desce 2 policiais. Cabeça = 2× dano no inimigo.
- **Jogador:** vida, colete (absorve 60 %), capacete (absorve 70 % do tiro na cabeça), kit médico (**H**, cura 40 em 1,6 s), dano +10 % por compra na loja.
- **Itens no chão** (`src/world.*`): 46 armas, 8 kits, 6 coletes, 4 capacetes e 1 sinalizador (renasce em 200 s). Andar por cima pega.
- **Airdrop:** **G** joga o sinalizador (arco, quica 2×); 2,5 s depois a caixa desce de paraquedas com feixe vermelho; **E** perto dela abre
  (comum / militar / especial: armas novas, munição, colete, capacete, kits).
- **Lojas** (**B** ou botão LOJA): perto da delegacia = suprimentos (munição, vida+colete, kit, arma aleatória, dano +10 %); perto da armaria = armas, munição
  e armas brancas. Zumbis: paga com pontos (preços ÷ 20, como no JS); soldados: paga com dinheiro. O mundo congela com a loja aberta.
- **Minimapa** (canto superior esquerdo, 160 m): ruas/calçadas/prédios do mapa, zumbis e soldados, viaturas, delegacia, armaria, sinalizador e caixa.
- **Save:** automático a cada 20 s e ao sair (`drillz_save.txt` ao lado do executável): modo, vida, colete, kits, pontos/dinheiro, armas e munição, posição, onda.
- **Áudio:** sons sintetizados na carga (tiro, tiro inimigo, acerto, dano, explosão, pegar item, morte, golpe); sem dispositivo de áudio o jogo roda mudo.

**Diferenças em relação ao original (marco 6):**
- As viaturas seguem uma rota por ruas, mas não têm a física de perseguição/bloqueio do JS (`polAI`); a tripulação desce e luta a pé, e a viatura fica parada.
- Soldados e policiais usam o modelo do jogador com tinta por tipo (azul claro, verde-militar, cinza escuro...); sem as roupas do catálogo.
- A armaria usa a lista de armas do JS (8 de fogo + 4 brancas) mas não tem as linhas de acessórios.
- Sem câmera de morte do original, sem placar online, sem multiplayer.

## Co-op de zumbis (marco 7)

`src/net.*` (TCP não bloqueante, mensagens `[u16 tamanho][u8 tipo][dados]`, Windows/Linux/macOS/Android) e `src/mp.*` (protocolo e jogadores remotos).
O HTML usa PeerJS (WebRTC); aqui o host abre a **porta 7777** e os amigos entram pelo **IP**.

- **Host:** menu "CO-OP: HOSPEDAR" (ou `drillz --host`). Até 3 amigos. O host manda em tudo: ondas, IA, dano e pontos.
- **Entrar:** menu "CO-OP: ENTRAR" com o IP do host no campo (ou `drillz --join 192.168.0.10[:porta]`). Na rede local use o IP da máquina do host;
  pela internet é preciso liberar/redirecionar a porta 7777 (TCP) no roteador do host.
- **O que é sincronizado (15 vezes por segundo):** posição/giro/agachado/morto dos jogadores, todos os zumbis (posição, estado, animação), onda, restantes,
  pontos e mortes (do time), mensagens da onda, explosão do boomer. Zumbis perseguem o jogador mais perto e o dano chega ao cliente pela rede.
- **Acertos:** o cliente testa o tiro/golpe nos zumbis que vê e manda o acerto para o host, que aplica o dano (cabeça 3×). Empurrão também vai para o host.
- **Testado sem janela:** host e cliente em 127.0.0.1: conexão, posições certas dos dois lados, 9 zumbis iguais (erro máx. 0,29 m), dano nos dois jogadores
  (o do cliente via rede), tiro do cliente mata zumbi no host, cliente sai e o host percebe.

**Diferenças em relação ao original:**
- Só zumbis (o modo soldados/polícia continua para um jogador).
- Só o host usa a loja; os pontos são do time. Itens do chão, sinalizador/airdrop e carros **não** são sincronizados (cada um vê os seus).
- Sem lobby/código de sala, sem voz, sem reconexão automática; a conexão é TCP direto (sem prediction/reconciliação): em redes ruins o cliente vê os zumbis um pouco atrasados.
- No celular não há teclado para digitar o IP no menu; use `--join` ou entre pelo PC por enquanto.

## Limitações conhecidas
- Carros ainda sem: interior (bancos/painel), sons, sirenes piscando, colisão carro×carro, atropelar, árvores/pedras como obstáculo,
  tráfego civil e IA da polícia (esses vêm com os marcos 5 e 6).

- O sandbox onde isto foi escrito não tem raylib: o código foi checado por sintaxe contra stubs e a lógica foi testada sem janela. O marco 1 você já confirmou numa janela real; o marco 2 ainda não.
- Só o corpo básico do CJ (sem roupas do catálogo, sem mira/IK de braços, sem armas) — isso vem nos marcos 4 e 5.
- Ainda sem iluminação (o JS usa `MeshLambertMaterial`) e sem alpha test nos tiles com transparência — vêm com um shader no marco 2.
- Multiplayer entre duas máquinas e o Android são os pontos ainda não validados.
- Nunca coloque a senha do keystore no repositório.
