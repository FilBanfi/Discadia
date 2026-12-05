# Discadia

**Retro launcher in C11 + SDL2 per console basate su supporti fisici (CD/DVD/USB) e storage locale.**

Leggerissimo (gira su un Raspberry Pi Zero / 512 MB a 60 fps), controller-first,
e completamente data-driven: **nulla di visibile all'utente è hardcoded**. Colori,
layout, animazioni, suoni, stringhe ed emulatori sono JSON. Tutto customizzabile
con i temi, senza ricompilare.

- 🔤 **Nessuna stringa hardcoded** — ogni label passa da `locale_get()` (default: inglese).
- 🎮 **Nessun emulatore hardcoded** — gli engine sono JSON in `<data>/engines/`.
- 🎨 **Nessun look hardcoded** — i temi sono JSON + asset opzionali in `<data>/themes/<nome>/`.
- 💿 **Metadati multilingua** sui dischi — vedi la sezione *Dischi e USB*.
- 🖥️ **Schermata di boot custom procedurale** (non verbose), con fallback se manca tutto.

Documentazione di dettaglio:

| Documento | Contenuto |
|---|---|
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | mappa dei moduli e flusso del main loop |
| [docs/THEMES.md](docs/THEMES.md) | riferimento completo di `theme.json` |
| [docs/ENGINES.md](docs/ENGINES.md) | definizione engine e variabili di comando |
| [store-repo/README.md](store-repo/README.md) | template del repository store |

> La guida per la preparazione dei dischi è in `examples/disc-template/`
> (`metadata.json` commentato); i dettagli dello scanner sono in
> [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), sezione *media/*.

---

## Indice

1. [Requisiti e compilazione](#requisiti-e-compilazione)
   - [Debian / Ubuntu / Raspbian / DietPi](#debian--ubuntu--raspbian--dietpi)
   - [Fedora / RHEL / CentOS Stream](#fedora--rhel--centos-stream)
   - [Arch Linux / Manjaro / EndeavourOS](#arch-linux--manjaro--endeavouros)
   - [Altre distribuzioni (indicazioni generiche)](#altre-distribuzioni-indicazioni-generiche)
2. [Compilare, testare, installare](#compilare-testare-installare)
3. [Variabili d'ambiente](#variabili-dambiente)
4. [Dove vive cosa (directory e file di stato)](#dove-vive-cosa-directory-e-file-di-stato)
5. [Controlli](#controlli)
6. [Dischi e USB](#dischi-e-usb)
7. [Risorse esterne da aggiungere (font, suoni, immagini)](#risorse-esterne-da-aggiungere-font-suoni-immagini)
8. [Store: struttura, collegamento, pubblicazione](#store-struttura-collegamento-pubblicazione)
9. [Debugging di base](#debugging-di-base)
10. [Risoluzione dei problemi](#risoluzione-dei-problemi)
11. [Struttura del repository](#struttura-del-repository)
12. [Licenza](#licenza)

---

## Requisiti e compilazione

**Build-time:** un compilatore C11 (`gcc` o `clang`), `make`, `pkg-config`, `git`.
**Librerie SDL2:** `SDL2`, `SDL2_image`, `SDL2_ttf`, `SDL2_mixer` (pacchetti *-dev*).
**Runtime opzionali:** `curl` (store), `sha256sum` o `openssl` (verifica pacchetti),
`udisks2` + regola udev (montaggio automatico dischi; c'è comunque un fallback a polling).

cJSON è **vendorizzato** in `third_party/cJSON` → nessuna dipendenza extra.

### Debian / Ubuntu / Raspbian / DietPi

```bash
sudo apt update
sudo apt install -y build-essential pkg-config git curl \
    libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libsdl2-mixer-dev
```

Su **DietPi** minimale può mancare il toolchain:

```bash
dietpi-software install 16   # build tools (equivalente a build-essential)
sudo apt install -y pkg-config git libsdl2-dev libsdl2-image-dev \
    libsdl2-ttf-dev libsdl2-mixer-dev
```

### Fedora / RHEL / CentOS Stream

I pacchetti SDL2 completi su Fedora passano spesso da **RPM Fusion**:

```bash
sudo dnf install -y gcc make pkgconf git curl
sudo dnf install -y SDL2-devel SDL2_image-devel SDL2_ttf-devel SDL2_mixer-devel
# Se i pacchetti SDL2_*-devel non si trovano, abilita RPM Fusion:
sudo dnf install -y https://mirrors.rpmfusion.org/free/fedora/rpmfusion-free-release-$(rpm -E %fedora).noarch.rpm
sudo dnf install -y SDL2_image-devel SDL2_ttf-devel SDL2_mixer-devel
```

> Nota: su Fedora i nomi usano il trattino basso (`SDL2_image-devel`).
> Su RHEL/CentOS Stream serve anche EPEL per SDL2_image/ttf/mixer.

### Arch Linux / Manjaro / EndeavourOS

```bash
sudo pacman -Syu --needed base-devel pkgconf git curl \
    sdl2 sdl2_image sdl2_ttf sdl2_mixer
```

(Su Arch i pacchetti hanno il nome con il trattino basso: `sdl2_image`, ecc.
Nulla richiede l'AUR.)

### Altre distribuzioni (indicazioni generiche)

Il progetto usa solo **C11 standard + SDL2 + libc POSIX**; niente librerie
esotiche. Ti servono:

1. `pkg-config` funzionante (o imposta a mano `SDL_CFLAGS`/`SDL_LIBS`, vedi sotto);
2. le quattro librerie SDL2 con header: `libSDL2`, `libSDL2_image`,
   `libSDL2_ttf`, `libSDL2_mixer`;
3. `curl` nel `PATH` per lo store (senza, lo store va in offline mode);
4. un font TrueType di sistema come fallback (DejaVu, Liberation, Noto…).

Se il tuo sistema ha percorsi non standard, puoi forzare i flag senza toccare
il Makefile:

```bash
make SDL_CFLAGS="-I/opt/sdl2/include/SDL2 -D_REENTRANT" \
     SDL_LIBS="-L/opt/sdl2/lib -lSDL2_image -lSDL2_ttf -lSDL2_mixer -lSDL2"
```

Per cross-compilazione embedded (toolchain ARM): esporta `CC` e ripeti lo
stesso trucco puntando alle SDL2 della target rootfs.

---

## Compilare, testare, installare

```bash
git clone https://github.com/filbanfi/discadia.git
cd discadia

make            # release (-O2) -> ./discadia
make DEBUG=1    # debug (-g -O0, logging verboso, FPS counter, bordi layout)
make run        # build + avvio con ./data come data dir (niente installazione)
make test       # suite unit headless (tests/test_main.c)
sudo make install   # binario -> /usr/local/bin, dati -> /etc/discadia
make clean
```

Verifica rapida di una build pulita:

```bash
make clean && make -j$(nproc)   # nessun warning atteso
make test                        # "349 checks: 348 passed" (1 noto, vedi Troubleshooting)
```

### systemd (avvio kiosk al boot)

In `config/discadia.service` c'è un template pronto: copia in
`/etc/systemd/system/discadia.service`, adatta utente/percorsi, poi:

```bash
sudo systemctl daemon-reload
sudo systemctl enable --now discadia
journalctl -u discadia -f        # log del servizio
```

Per il montaggio automatico dei CD installa anche
`config/99-discadia-disc.rules` in `/etc/udev/rules.d/` e ricarica udev
(`sudo udevadm control --reload`).

---

## Variabili d'ambiente

| Variabile | Effetto | Default |
|---|---|---|
| `DISCADIA_DATA_DIR` | forza la directory dei dati (temi, engine, loca) | auto-risolta: env → `/etc/discadia` → `./data` |
| `DISCADIA_DEBUG` | log verbosi + HUD di debug (FPS, bordi layout) | spento |
| `DISCADIA_STORE_URL` | base URL dello store (vedi sezione Store) | repo upstream |
| `DISCADIA_VIDEODRIVER` | forza il backend video SDL (`x11`, `wayland`, `kmsdrm`, `fbcon`, `dummy`) | auto |
| `DISCADIA_MEDIA_DIR` | radice alternativa per giochi/USB montati | auto (mount di sistema) |
| `SDL_AUDIODRIVER` | passthrough SDL standard (`pulseaudio`, `alsa`, …) | auto |

Esempi utili:

```bash
DISCADIA_DEBUG=1 make run                          # sviluppo locale, log verbosi
DISCADIA_VIDEODRIVER=dummy ./discadia              # smoke test senza display
DISCADIA_STORE_URL="https://raw.githubusercontent.com/TUTTO/il-tuo-store/main" ./discadia
```

---

## Dove vive cosa (directory e file di stato)

Lo stato utente sta sempre sotto XDG, separato dai dati di sistema:

| Percorso | Contenuto |
|---|---|
| `~/.config/discadia/config.json` | impostazioni (tema, lingua, audio, animazioni…) |
| `~/.config/discadia/input-map.json` | remapping dei tasti |
| `~/.local/share/discadia/games/` | libreria: giochi/app installati (root della library) |
| `~/.local/share/discadia/saves/` | salvataggi per gioco (template `{saves_base}/{game_id}`) |
| `~/.cache/discadia/store/` | cache dell'indice store + download temporanei |

Tutte le scritture di config sono **atomiche** (tmp + fsync + rename, con
`.bak`). Corrompendo `config.json` a mano, Discadia riparte dai default senza
crashare.

---

## Controlli

| Azione | Controller (default) | Tastiera |
|---|---|---|
| Muovi carousel home | D-Pad SX/DX | Frecce SX/DX |
| Muoviti nelle liste | D-Pad SU/GIÙ | Frecce SU/GIÙ |
| Conferma / Avvia | **A** | Invio |
| Indietro | **B** | Esc |
| Menu Start (overlay) | **START** | — |
| Azione contestuale | **SELECT** | Spazio |
| Quit ovunque | — | Q |

Remap completo da **Settings → Remap Buttons** (persistito subito in
`input-map.json`; SELECT/BACK/Esc annullano il rebind in corso).

Le **animazioni sono un kill-switch globale**: Settings → Animations off fa
saltare tween, fade, spin del disco e animazioni di boot ovunque.

---

## Dischi e USB

Inserisci un CD/DVD o una USB con `metadata.json` nella radice: Discadia lo
rileva (udev o polling), monta, legge i metadati e mostra il gioco nel
carousel con badge "supporto fisico". Esempio pronto in
`examples/disc-template/`; dettagli dello scanner in `docs/ARCHITECTURE.md`.

Campi chiave di `metadata.json` (multilingua: aggiungi il suffisso `_it`,
`_es`, `_fr` a `title`/`description` per localizzare):

```json
{
  "id": "example_ps1_game",
  "title": "Example PS1 Game",
  "title_it": "Gioco PS1 di esempio",
  "year": 1998,
  "platform": "PS1",
  "publisher": "Example Corp",
  "engine": "pcsx-rearmed",
  "game_file": "game.chd",
  "thumbnail": "thumbnail.jpg"
}
```

---

## Risorse esterne da aggiungere (font, suoni, immagini)

**Il launcher funziona al 100% anche senza nulla di questa lista** — ciò che
manca degrada a disegno procedurale, beep sintetizzati e font di sistema.
Queste risorse servono solo a renderlo *tuo*. Tutti i percorsi sono relativi
alla root del tema: `data/themes/<nome>/` in dev,
`/etc/discadia/themes/<nome>/` dopo `make install`.

| File da creare (nel tema corrente) | A cosa serve, in due parole | Formato | Note |
|---|---|---|---|
| `fonts/title.ttf` | font display: titoli, boot screen | TTF/OTF | fallback: DejaVuSans-Bold di sistema |
| `fonts/body.ttf` | font UI: menu, liste, pannelli | TTF/OTF | fallback: DejaVuSans |
| `fonts/small.ttf` | font secondario: badge, footnote | TTF/OTF | opzionale |
| `sounds/navigate.wav` | blip movimento nel carousel | WAV PCM 16-bit | fallback: beep sintetizzato |
| `sounds/select.wav` | suono conferma/avvio | WAV PCM | fallback: beep sintetizzato |
| `sounds/back.wav` | suono indietro/annulla | WAV PCM | fallback: beep sintetizzato |
| `sounds/cd_insert.wav` | jingle inserimento disco | WAV PCM | fallback: beep sintetizzato |
| `assets/frame.png` | cornice cabinet a tutto schermo | PNG trasparente | attivata da `effects.frame_overlay` nel tema |
| `assets/bg-default.jpg` | sfondo della home | JPG/PNG | fallback: gradiente procedurale del tema |
| `assets/icons/settings.png` | icona ingranaggio nella top bar | PNG | fallback: icona disegnata |
| `assets/icons/cd.png` | badge "supporto fisico" sulle cover | PNG | fallback: badge disegnato |
| copertine dei package nello store (`assets/covers/<id>.jpg` nel repo store) | thumbnail in lista/dettaglio | JPG/PNG quadrato (~512px) | fallback: placeholder procedurale |
| copertina sui dischi (`thumbnail.jpg` accanto a `metadata.json`) | artwork nel pannello metadati | JPG/PNG | fallback: placeholder |

Come agganciarli: i percorsi relativi vanno dichiarati in `theme.json`
(`fonts.title`, `sounds.*`, `effects.frame_overlay`, ecc. — riferimento
completo in [docs/THEMES.md](docs/THEMES.md)). I quattro *logical name* dei
suoni usati dal codice (`app_play_sound()`) sono esattamente
`navigate`, `select`, `back`, `cd_insert`.

Font consigliati (licenze libere): **Press Start 2P**, **Inter**,
**JetBrains Mono** (SIL OFL). Suoni: qualsiasi WAV corto (< 1 s, ~44 kHz
mono), es. da freesound.org (licenza CC0).

---

## Store: struttura, collegamento, pubblicazione

### Come si collega Discadia allo store

1. All'apertura della schermata Store, il client scarica `<BASE>/index.json`
   tramite `curl` (pipe, nessuna libreria HTTP linkata).
2. L'indice viene messo in cache (`~/.cache/discadia/store/`) con TTL; se la
   rete manca, lo store apre dalla cache in **offline mode** (toast dedicato).
3. Installando un package, il client scarica l'archivio indicato dal manifest,
   ne verifica lo **SHA-256**, lo estrae nella posizione giusta per tipo
   (`game`/`app` → `games/`, `theme` → `themes/`, `engine` → `engines/`) e
   registra il tutto. Fallimenti → toast d'errore, mai crash.

**BASE** si risolve così, in ordine di priorità:

1. variabile d'ambiente `DISCADIA_STORE_URL`;
2. default built-in:
   `https://raw.githubusercontent.com/filbanfi/discadia-store/main`

Quindi il repo ufficiale da popolare è
**<https://github.com/filbanfi/discadia-store>** — branch `main`, file serviti
all'*root* del branch via raw.githubusercontent.com. Per testare un fork basta:

```bash
DISCADIA_STORE_URL="https://raw.githubusercontent.com/TUTTO/IL-TUO-FORK/main" ./discadia
```

### Struttura richiesta del repository store

Nel progetto è incluso un template funzionante in [`store-repo/`](store-repo/)
(copia il contenuto nella root del tuo repo GitHub):

```
discadia-store/
├── index.json                  ← indice dei package (obbligatorio, alla root)
├── packages/
│   └── <pkg-id>/
│       ├── manifest.json       ← dettagli tecnici del singolo package
│       └── <pkg-id>-<version>.tar.gz   ← payload (archivio estratto dal client)
└── assets/
    └── covers/
        └── <pkg-id>.jpg        ← copertina quadrata (~512px)
```

### `index.json` — schema

```json
{
  "version": "1.0",
  "last_updated": "2026-12-05T12:00:00Z",
  "packages": [
    {
      "id": "doom-share",
      "name": "DOOM (Shareware)",
      "type": "game",
      "version": "1.9",
      "size_mb": 2,
      "description": "Classic first-person shooter.",
      "description_it": "Classico sparatutto in prima persona.",
      "compatible_hardware": ["arm64", "x86_64"]
    }
  ]
}
```

Regole di parsing (difensive, implementate in `src/store/store_index.c`):

- `type`: `game` | `theme` | `engine` | `app` (sconosciuto ⇒ trattato come `game`).
- Descrizioni: cerca prima `description_<lingua-corrente>`, poi
  `description_en`, poi `description` nuda.
- `compatible_hardware`: array di arch (`uname -m` normalizzato: `aarch64` →
  `arm64`, `x86_64`, …). Package incompatibili mostrano badge rosso e
  installazione bloccata.
- Max 128 package nell'indice; entry con `id` vuoto vengono saltate.

### `manifest.json` — schema (dentro `packages/<id>/`)

```json
{
  "id": "doom-share",
  "name": "DOOM (Shareware)",
  "version": "1.9",
  "type": "game",
  "archive": "doom-share-1.9.tar.gz",
  "sha256": "<hex-lowercase>",
  "size_mb": 2,
  "unpacked_size_mb": 5,
  "engine": "ikemen",
  "entry": "DOOM.WAD"
}
```

- `archive` è relativo a `packages/<id>/` rispetto alla BASE dello store.
- `sha256` obbligatorio per l'integrità (verificato con `sha256sum`, fallback
  `openssl dgst -sha256`).
- Dentro l'archivio, i giochi devono contenere il loro `metadata.json`
  (come nei dischi) perché entrino nel carousel.

### Come pubblicare un package (workflow minimo)

```bash
# 1. prepara il payload
mkdir -p mygame && cp -r gamefiles/* metadata.json mygame/
tar czf mygame-1.0.tar.gz mygame
sha256sum mygame-1.0.tar.gz          # ← incolla l'hash nel manifest

# 2. riempi packages/mygame/{manifest.json,mygame-1.0.tar.gz},
#    aggiungi assets/covers/mygame.jpg, aggiungi la voce in index.json

# 3. pubblica
git add . && git commit -m "add mygame 1.0" && git push origin main
```

Da quel momento il package appare nello Store di tutti i client che puntano
al repo (il client riesamina l'indice secondo il TTL della cache;
"Check updates" dallo store forza un refresh).

---

## Debugging di base

### Log

- `DISCADIA_DEBUG=1 ./discadia` → log verbosi su stderr + overlay di debug a
  schermo (FPS counter e bordi dei layout, utile per verificare il tema).
- I moduli loggano dai macro `LOG_INFO/LOG_WARN/LOG_ERROR` (`src/log.h`): in
  modalità normale si vedono solo warn/error.
- Sotto systemd: `journalctl -u discadia -f`.

### Core dump rapidi

```bash
make DEBUG=1
gdb -ex run --args ./discadia           # backtrace automatico su crash
valgrind --leak-check=full ./discadia   # leak check
```

### Test senza monitor / senza pad

```bash
DISCADIA_VIDEODRIVER=dummy ./discadia   # SDL dummy driver: logica, niente GPU
make test                               # suite unit headless (nessun display)
```

La suite copre: parser indice store, compatibilità hardware, manifest,
animazioni, settings save/load atomici, util path/string/fs.

### Simulare un CD senza masterizzarlo

Monta un'immagine ISO e punta Discadia lì:

```bash
sudo mount -o loop mio-gioco.iso /mnt/discadia-media
DISCADIA_MEDIA_DIR=/mnt/discadia-media ./discadia
```

(Lo scanner tratta `DISCADIA_MEDIA_DIR` come sorgente rimovibile: mettici
dentro `metadata.json` e il gioco appare nel carousel.)

### Verificare la config a mano

```bash
python3 -m json.tool ~/.config/discadia/config.json   # valida/sfoglia il JSON
cp ~/.config/discadia/config.json{,.test}             # backup prima di sperimentare
mv ~/.config/discadia/config.json.bak ~/.config/discadia/config.json  # ripristino
```

---

## Risoluzione dei problemi

| Sintomo | Causa probabile | Rimedio |
|---|---|---|
| `XDG_RUNTIME_DIR is invalid or not set` (avvio da console/SSH) | variabile XDG assente nell'ambiente | `export XDG_RUNTIME_DIR=/tmp/xdg && mkdir -p $XDG_RUNTIME_DIR && chmod 700 $XDG_RUNTIME_DIR`; con systemd viene settata in automatico |
| `make` fallisce: `sdl2: No such file or directory` | mancano i pacchetti **-dev** delle SDL2 | reinstalla i dev pkg della tua distro (sez. sopra) oppure esporta `SDL_CFLAGS`/`SDL_LIBS` |
| `undefined reference to IMG_Load/...` | SDL2_image/ttf/mixer non trovati dal linker | verifica `pkg-config --libs SDL2_image SDL2_ttf SDL2_mixer` |
| Schermo nero / `Could not initialize SDL` | nessun server video raggiungibile | prova `DISCADIA_VIDEODRIVER=x11` (o `wayland`, `kmsdrm`, `fbcon`); su console senza X usa `kmsdrm`/`fbcon` |
| Audio muto | mixer SDL senza device, o volume a zero | `DISCADIA_DEBUG=1` guarda i log audio; alza Volume in Settings; controlla `SDL_AUDIODRIVER` (pulse/alsa) |
| Pad non riconosciuto | hotplug non visto, o `/dev/input` non leggibile | aggiungi l'utente al gruppo `input`; ricollega il pad; verifica con `evtest` |
| CD non rilevato | udisks2 assente o permessi mount | il fallback a polling funziona comunque: attendi ~5 s; altrimenti monta a mano e usa `DISCADIA_MEDIA_DIR` |
| Store sempre in offline mode | `curl` mancante, BASE errata, o repo non pubblico | `which curl`; prova `curl -sL $BASE/index.json`; se il repo è privato/raw restituisce 404 |
| Errore sha256 in installazione | archivio modificato dopo l'hash | rigenera `sha256sum` nel manifest e ripubblica |
| Tema rotto dopo edit a mano | JSON malformato | `python3 -m json.tool theme.json`; Discadia torna al tema default se il parse fallisce (log WARN) |
| Config impazzita (valori assurdi) | edit manuale corrotto | cancella `~/.config/discadia/config.json`: riparte dai default (la `.bak` conserva l'ultima versione buona) |
| `make test` → 1 failed | test noto sull'URL d'archivio (escape JSON negli assert, `tests/test_main.c` riga ~173) | ignora o fixa: non blocca il binario |
| Frame rate basso su Pi Zero | effetti pesanti attivi | Settings → Animations off; rimuovi `frame_overlay`/scanline dal tema |

---

## Struttura del repository

```
src/                C11 (app/, ui/, theme/, input/, library/, media/,
                    engine/, settings/, store/, audio/, i18n/, system/, util/)
data/               dati di sistema shipped: locales (en,it), themes, engines
third_party/cJSON   JSON parser vendorizzato (MIT)
config/             regola udev + service systemd per il kiosk
scripts/            fetch-deps.sh (bootstrap dipendenze)
docs/               ARCHITECTURE, THEMES, ENGINES
examples/           template metadata.json per dischi + app desktop installate
store-repo/         template del repo store (index.json, packages/, assets/)
tests/              suite unit headless (make test)
Makefile            build/test/run/install (+ override SDL_CFLAGS/SDL_LIBS)
```

## Licenza

GPLv3 — vedi [LICENSE](LICENSE).

## Third-party libraries

- [cJSON](https://github.com/DaveGamble/cJSON) by Dave Gamble (MIT License)
