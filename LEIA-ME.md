# Stardew com mods no Switch

Pasta de trabalho do projeto. Nada importante fica em pasta temporária.

## Situação em 28/12/2026

O cartão tem só esta versão (as antigas foram apagadas em 28/12; cópias em `sampi/launchers/`, `out/` e `trabalho/limpeza/`): tela de um perfil só (`stardew-mods.nro`), jogo `pokemon-68-saves.nro` e `SmapiNx.Boot.dll` do ramo `cartao`.

Falta testar no console:
1. Dormir várias noites na `mosu_458085793` (erro da missão do dia).
2. Y usa a ferramenta, X abre o menu.
3. Ligar e desligar mods na tela nova.
4. Tela dividida (depois tirar a PR 8 do rascunho).
5. Na TV: abrir o menu 15 vezes (issue 4).

Depois dos testes: issue e PR do erro da missão (ramo `quest-write`) e PR dos botões (ramo `retail-xy`, texto em `prs/3-botoes.md`).

## Onde está cada coisa

- `seletor/`: a tela de ligar e desligar mods. `seletor-dois-perfis/` é a versão antiga.
- `mods-src/`: nosso mod de ajustes para o Switch.
- `mods-pokemon/`: todos os mods em uso.
- `prs/`: textos das issues e PRs. `prs/ramos/` tem uma pasta por correção do SAMPI-NX; `cartao` junta todas.
- `repos/SAMPI-NX`: cópia do repositório original (origin = autor, fork = xandymelo).
- `sampi/`: compilação. `launchers/` tem os jogos compilados; `gravar/` o que foi para o cartão por último. Não mudar de lugar: a máquina virtual só enxerga esta pasta.
- `tests/`: código dos testes. `trabalho/`: testes compilados e a cópia do jogo do Mac usada neles.
- `tools/mtp/`: leitura e gravação do cartão pelo cabo.
- `backup-saves-*`: backups das fazendas. Não apagar.
- `logs-switch/`: registros lidos do console. `prints/`: fotos dos erros.

## Comandos

- Testar tudo (menos de um minuto): `./testar.sh`
- Abrir uma fazenda no jogo do Mac, em cópia descartável: `./testar.sh jogo mods-pokemon lamoshi_396603038`
- Conferir se os Pokémon sobrevivem a uma noite com o mod desligado (cópia, 2 minutos): `tests/pokemon-desligado/run.sh <pasta do save>`
- Compilar a tela: `colima start -p sampi --activate=false`, `seletor/build.sh`, `colima stop -p sampi`
- Compilar o jogo: `RESUME=1 ./build-sampi-turbo.sh sampi/pokemon` com a mesma máquina ligada
- Backup e leitura do cartão, sem gravar: `tools/mtp/backup.sh`

## Cópia no GitHub

Este projeto vai para a branch `stardew-com-mods` do fork xandymelo/SAMPI-NX (pública, sem PR): `git push`. Não apagar o fork enquanto ela estiver só lá. Jogo, mods de terceiros e fazendas ficam fora.

## Regras

- Gravar no cartão, publicar ou comentar no GitHub só com autorização para aquela vez.
- Antes de gravar: backup das fazendas. Nunca sobrescrever; renomear o antigo para `.bak`.
- `smapi_nx.nro` contém o jogo: nunca publicar.

- Apagar do cartão só com `tools/mtp/bin/mtpdel`, com lista exata, ensaio (`dry`) antes e confirmação da lista.

## Issues e PRs

https://github.com/BlackDes1/SAMPI-NX/issues (1 a 6), PR 7 (desenho) e PR 8 (tela dividida, rascunho).
