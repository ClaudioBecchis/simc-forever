# Passo 4B — Talenti e cooldown dell'albero Fuoco

Prima: `TASKS.md`, `PASSO-4A-arcano.md` (il principio è lo stesso: i passivi li applica
`parse_all_passive_talents()`, il codice serve per proc/buff/azioni), `RIFERIMENTO-talenti-mago.md`,
`RIFERIMENTO-wowsims.md` (`talents_fire.go`, `combustion.go`, `pyroblast.go`, `fire_blast.go`).

## Elenco (verifica che ogni voce esista nei dati prima di scriverla)

- `pyroblast` — cast lungo con danno e DoT (hai già visto i gradi: 11366, 12505, 12522…); è anche un
  talento: guarda `RIFERIMENTO-talenti-mago.md`.
- `combustion` — cooldown che aumenta il critico dei lanci di Fuoco e si consuma coi critici: modello
  meccanico in `combustion.go` di WoWSims; i buff e i proc dai dati (`spell_query=spell.name=combustion`,
  compare 2 volte: capire quale è il cooldown e quale il buff).
- `Impact`, `Critical Mass`, `Improved Scorch`, `Ignite` o equivalenti: classifica nel tuo
  `ANALISI_mago.md` quali sono passivi e quali attivano un proc.
- `Hot Streak` esiste nei dati (2 voci): verifica con `spell_query` cosa sia e se faccia parte di Forever o di
  un altro talento; non scriverlo se non è un proc del gioco.
- Rotazione Fuoco in `apl/mage.cpp`: `scorch` per mantenere il debuff, `fireball` come riempitivo, `fire_blast`
  quando pronto, `pyroblast` se è sensato, `combustion` come cooldown.

## Profilo di prova

`profiles/Mage/mage-fuoco-lv60.simc` con una build Fuoco dai preset di WoWSims
(`D:\wowsim-forever-setbonus\ui\specs\mage\dps\presets.ts`) convertita nei nomi di
`RIFERIMENTO-talenti-mago.md`.

## Prove

- Profilo Fuoco lv60: DPS > 0, `scorch`/`fireball`/`combustion` lanciati, nessun avviso, `Impact`/`Ignite`
  (se implementati) con `uptime` > 0.
- Confronto con/senza ogni talento non passivo, riportato nel rapporto.

## Fine del passo

`TASKS.md`, commit `mage: fire talents and cooldowns`, patch `passo-4B.patch`, rapporto,
**vai al passo 4C**.
