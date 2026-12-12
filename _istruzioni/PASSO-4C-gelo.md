# Passo 4C — Talenti e cooldown dell'albero Gelo

Prima: `TASKS.md`, `PASSO-4A-arcano.md` (principio: i passivi li applica `parse_all_passive_talents()`,
il codice serve per proc/buff/azioni), `RIFERIMENTO-talenti-mago.md`, `RIFERIMENTO-wowsims.md`
(`talents_frost.go`, `ice_lance.go`, `cold_snap.go`, `ice_barrier.go`, `ice_block.go`, `frostfire_bolt.go`).

## Elenco (verifica che ogni voce esista nei dati prima di scriverla)

- `ice_lance` — è un TALENTO nell'albero (compare in `RIFERIMENTO-talenti-mago.md`): azione solo se il
  talento è preso (`talent.ice_lance->ok()`); bonus contro bersagli congelati se modellati.
- `cold_snap` — azzera i cooldown di Gelo (e di Frost Nova, ecc.): azione che resetta i cooldown degli incantesimi
  di scuola gelo (guarda come il motore resetta un cooldown: `cooldown->reset( ... )`).
- `ice_barrier` — assorbimento sul mago; ha 4 gradi di talento (11426, 13031, 13032, 13033): modella solo se
  influisce sul danno o sul mana; altrimenti lascia stare.
- `ice_block`, `blink`: difensivi/utilità, **non** influenzano il danno: non scriverli.
- `Winter's Chill`, `Shatter`, `Fingers of Frost`, `Piercing Ice`, `Ice Shards`, `Frost Channeling`,
  `Arctic Reach`, `Improved Blizzard`, `Improved Cone of Cold`: classifica ognuno (passivo / proc / azione)
  e implementa solo i proc e le azioni; `Fingers of Frost` ha 3 voci nei dati (capisci quale è il buff).
- `frostfire_bolt` (esiste come spell): se non l'hai già fatto al passo 2.
- Rotazione Gelo in `apl/mage.cpp`: `frostbolt` come lancio principale, `cone_of_cold`/`frost_nova` se
  sensato, `ice_lance` con i proc di congelamento, `cold_snap` come ripristino, `ice_barrier` a inizio scontro
  se il modello lo rende utile.

## Profilo di prova

`profiles/Mage/mage-gelo-lv60.simc` con una build Gelo dai preset di WoWSims
(`D:\wowsim-forever-setbonus\ui\specs\mage\dps\presets.ts`) convertita nei nomi di
`RIFERIMENTO-talenti-mago.md`.

## Prove

- Profilo Gelo lv60: DPS > 0, `frostbolt` e le azioni attese lanciate, nessun avviso, i buff di proc con
  `uptime` > 0.
- Confronto con/senza ogni talento non passivo, riportato nel rapporto.

## Fine del passo

`TASKS.md`, commit `mage: frost talents and cooldowns`, patch `passo-4C.patch`, rapporto,
**vai al passo 5**.
