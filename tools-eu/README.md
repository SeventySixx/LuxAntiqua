# tools-eu: strumenti di confronto di Lux Antiqua

Confrontano i dischi USA e PAL di King's Field IV. **Leggono soltanto** le immagini. Hanno una build separata:
non modificano quella del gioco.

| File | Cosa fa |
|---|---|
| `discread.c`, `CMakeLists.txt` | `eu-discread`: legge `.iso` e `.chd` con i lettori del porting (`disc_image.c`, `iso9660.c`, libchdr) |
| `eudisc.py` | accesso a un disco da Python, compresi gli archivi `KF4*.DAT` |
| `disc_compare.py` | SHA-1 di ogni file e di ogni membro degli archivi; riepilogo per classe |
| `elf_compare.py` | i due eseguibili, funzione per funzione, e i dati che le funzioni referenziano |
| `make_text_pictures_eu.py` | non è un confronto: genera `port/gs/shared/text_pictures_eu_data.h`, le scritte del disco PAL rese più nitide (richiede Pillow) |

## Uso (Windows)

```sh
# in una shell con LLVM-MinGW nel PATH
cmake -S tools-eu -B out/tools-eu -G Ninja -DCMAKE_C_COMPILER=clang
cmake --build out/tools-eu

python tools-eu/disc_compare.py --usa <USA.iso> --pal <PAL.chd>    # circa un minuto
python tools-eu/elf_compare.py  --usa <USA.iso> --pal <PAL.chd>    # pochi secondi
```

Servono Python 3.9 o successivo e il submodule `decomp` (per i simboli).

## Risultati

I rapporti (`.md` e `.json`) vanno in `out/eu-reports/`, ignorata da Git. Contengono nomi di file e di
funzioni, indirizzi, dimensioni, hash, conteggi e singoli valori immediati; **non si committano**. In
`docs-eu/` si riportano solo le conclusioni.

## Limiti di `elf_compare.py`

- Le funzioni sono quelle dell'eseguibile USA (simboli del decomp, nomi `func_XXXXXXXX`, destinazioni delle
  `jal`). Il codice che esiste solo nel PAL compare soltanto nell'elenco delle zone non coperte.
- Il mascheramento degli indirizzi è un'euristica. "relocated" e "addresses" significano uguali secondo
  quella regola, non equivalenza dimostrata: una costante reale che sembra un indirizzo può sfuggire.
- L'abbinamento presuppone che l'ordine delle funzioni si conservi. Una funzione "changed" con 0% può essere
  stata rimossa, spostata o riscritta.
- I dati si confrontano solo dagli indirizzi referenziati dalle funzioni abbinate, fino al successivo
  (per `.lit4`, i soli 4 byte). Restano fuori quelli raggiunti solo tramite puntatori o solo da funzioni
  modificate; un blocco "diverso" può esserlo per un oggetto adiacente senza nome.
- Confrontando l'eseguibile USA con se stesso, tutte le 3.780 funzioni risultano "exact" al proprio posto
  (prova del 2026-11-27, fatta chiamando direttamente le funzioni del modulo).

## make_release.sh

Non è un confronto: prepara in locale la versione firmata per Windows (zip, installer, `SHA256SUMS` e firma). Uso e
passi su GitHub in `docs-eu/LAUNCHER_LUXANTIQUA.md`, "Versione firmata".

## movie_audio.py

I filmati di apertura e finale del disco europeo: sonoro in WAV e confronto dei flussi video tra le lingue (serve
ffmpeg). Scrive materiale del gioco in `out/eu-movies/`, da non committare.

`python tools-eu/movie_audio.py --pal EUROPA.chd --pictures`
