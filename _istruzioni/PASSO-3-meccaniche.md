# Passo 3 — Meccaniche del Mago (risorse, buff, Wand)

Prima: `TASKS.md`, `RIFERIMENTO-codice.md` (sezioni 4 e 5), `RIFERIMENTO-wowsims.md` (`evocation.go`,
`mana_gems.go`).

## Obiettivo

Le meccaniche che non sono «un incantesimo che fa danno»: il mana è il vincolo principale del Mago, quindi
senza di esse la rotazione non è credibile oltre i primi secondi.

## Elenco

1. **Clearcasting (Arcane Concentration)** — il buff `Clearcasting` esiste nei dati (controlla l'id con
   `spell_query`). Modello: Omen of Clarity del Druido (`buff.clearcasting`, creato con `make_buff_fallback`,
   fatto scattare da un «driver» al lancio e consumato nell'`execute()` della classe base delle azioni:
   `RIFERIMENTO-codice.md`, sezione 4). Il talento che lo concede è nell'albero Arcano (cercalo in
   `RIFERIMENTO-talenti-mago.md`).
2. **Evocation** — canalizzato che restituisce mana. Modello meccanico: `evocation.go` di WoWSims. Id e
   durata da `spell_query=spell.name=evocation` (ha cooldown lungo).
3. **Mana gems** (Mana Agate / Jade / Citrine / Ruby): vedi le voci «Conjure Mana ...» e gli oggetti nei dati.
   Implementa l'azione che usa la gemma e restituisce mana, solo se i dati lo permettono (`spell_query`
   sugli id delle gemme); in caso contrario `BLOCCO.md` e passa oltre.
4. **Arcane Intellect / Arcane Brilliance** — buff di raid. Controlla se il motore lo fornisce già
   (`sim->overrides.arcane_intellect`, e il buff compare tra i «Constant Buffs» delle simulazioni): in tal
   caso crea solo l'azione (`harmful = false; background = sim->overrides.arcane_intellect != 0;`) sul modello
   di `mark_of_the_wild_t` del Druido.
5. **Wand (Shoot)** — **bassa priorità**: nessun modulo l'ha ancora implementata (il Sacerdote ha solo il
   talento «Wand Specialization» con un `TODO`). Fai questa voce per ULTIMA e solo se i dati di SimC
   (`spell_query=spell.name=shoot`) e il motore lo permettono con poco lavoro; altrimenti scrivi in
   `BLOCCO.md` «Wand: non implementata, nessun modello nel repo» e vai avanti. Non va inventata.

## Prove

- Clearcasting: in una simulazione lunga il buff deve comparire nei «Dynamic Buffs» con un `uptime` > 0 e
  consumare un lancio.
- Evocation: guarda il guadagno di mana («Gains») e che il Mago la usi quando il mana è basso (se la
  aggiungi alla rotazione con `if=mana.pct<...`).
- Il Mago nudo a lv60 con rotazione minima non deve restare fermo quasi sempre: con Evocation / gemme la
  percentuale di tempo «fermo» deve scendere.
- `prova-mago.ps1` verde/giallo.

## Fine del passo

`TASKS.md`, commit `mage: add mechanics (clearcasting, evocation, mana gems, raid buff)`, patch `passo-3.patch`,
rapporto e **vai al passo 4A**.
