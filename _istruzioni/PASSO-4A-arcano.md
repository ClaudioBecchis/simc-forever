# Passo 4A — Talenti e cooldown dell'albero Arcano

Prima: `TASKS.md`, `RIFERIMENTO-talenti-mago.md`, `RIFERIMENTO-wowsims.md` (`talents_arcane.go`,
`arcane_power.go`, `presence_of_mind.go`, `arcane_wrath.go`) e il tuo `ANALISI_mago.md`.

## Principio (valido per 4A, 4B e 4C)

I talenti **passivi** (bonus a danno, critico, costo del mana, ecc.) li applica da solo
`parse_all_passive_talents()`, già chiamato in `init_spells()`: spesso basta questo. Il codice serve solo
per i talenti che attivano un **proc/buff** o un'**azione**. Per sapere cosa serve davvero:

1. crea un profilo con il talento (formato: `class_talents=Nome del talento:rango/...`; i nomi sono quelli di
   `RIFERIMENTO-talenti-mago.md`, spazi e apostrofi compresi: se il nome dà errore, usa `s<spell id>`);
2. confronta il DPS e le statistiche con e senza il talento (stesso seed, `iterations=3000`): se cambia da
   solo, è già a posto, annotalo in `TASKS.md`;
3. se non cambia nulla, controlla con `spell_query` gli effetti dello spell del talento e implementa il proc.

## Profili di prova

Crea `profiles/Mage/mage-arcano-lv60.simc` con una build Arcano realistica. Prendi i punti dai preset di
WoWSims (`D:\wowsim-forever-setbonus\ui\specs\mage\dps\presets.ts`) e convertili nei nomi di
`RIFERIMENTO-talenti-mago.md`. Aggiungi anche un profilo a livello più basso se i punti disponibili sono
diversi (una build a lv40 ha meno punti). Verifica con `spell_query` quanti punti dà ogni livello.

## Elenco (verifica che ogni voce esista nei dati prima di scriverla)

- `presence_of_mind` — cooldown che rende il prossimo incantesimo istantaneo.
- `arcane_power` — cooldown: più danno, più mana consumato.
- `arcane_wrath` / `arcane_blast`, se esistono come incantesimi o talenti.
- Altri talenti Arcano che attivano proc o buff (secondo la tua classificazione del passo 0): Clearcasting
  (già fatto), Arcane Instability, Arcane Impact, Improved Arcane Missiles, ecc. — solo quelli che non sono
  passivi.
- Rotazione Arcano in `apl/mage.cpp`: scegli i lanci con le azioni disponibili (`arcane_missiles`,
  `arcane_explosion`, cooldown) e usa i cooldown quando sono pronti (`if=cooldown.arcane_power.ready` o
  equivalente). Si sceglie la rotazione in base ai talenti dell'albero (vedi passo 5).

## Prove

- Profilo Arcano lv60: DPS > 0, i cooldown vengono usati (`Count` > 0 nel rapporto), nessun avviso.
- Confronto con/senza ogni talento non passivo, riportato nel rapporto.

## Fine del passo

`TASKS.md`, commit `mage: arcane talents and cooldowns`, patch `passo-4A.patch`, rapporto,
**vai al passo 4B**.
