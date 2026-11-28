# Casio fx-CG50 Add-ins

## Autore e sviluppo

Progetto ideato e sviluppato da **Nico**.

- Sito web: [Nico Web Develop](https://nico-web-develop.netlify.app/)
- GitHub: [@menutattico09](https://github.com/menutattico09)
- GitHub: [@nico.webdevelop09](https://github.com/nicowebdevelop09).
- Contatto: [nico.webdevelop@gmail.com](mailto:nico.webdevelop@gmail.com)


Quattro programmi creati da zero per la calcolatrice grafica **Casio fx-CG50**: matematica, chimica, un orologio con cronometro e timer, e un gioco sparatutto. Sono veri add-in (`.g3a`) che compaiono nel menu principale come le app originali.

> Progetto in sviluppo: se trovi un errore o hai un'idea, apri una segnalazione nella scheda **Issues**.

## Le app

### Mate
Il coltellino svizzero del compito in classe.
- **MCD e mcm** con tutti i passaggi dell'algoritmo di Euclide
- **Ruffini**: trova le radici intere di un polinomio (fino al grado 10) e mostra la scomposizione in fattori
- **Frazioni**: le semplifica ai minimi termini
- **Convertitore**: da decimale a esadecimale, ottale e binario
- Menu a riquadri colorati, moduli di inserimento e risultati a scorrimento

### Chimica
Bilancia le reazioni chimiche in pochi secondi.
- **Reazioni normali**: bilanciamento di atomi
- **Redox in ambiente acido o basico**: bilancia atomi e carica, aggiungendo da solo H2O e H+ (o OH-)
- **Tavola periodica** integrata per scrivere le formule con le frecce
- Supporta parentesi, pedici e ioni (es. `MnO4^-`, `Fe^3+`)
- Segnala quando una reazione non si può bilanciare o ha più soluzioni

### Orologio
- **Cronometro** con display a sette segmenti e fino a 5 parziali, ognuno con la differenza dal precedente
- **Timer** con barra di avanzamento e allarme: lo schermo lampeggia di rosso quando il tempo scade
- Il cronometro continua a girare anche se passi al timer

### Sparatutto
Un gioco spaziale in stile arcade.
- Ondate di nemici che scendono e sparano
- Nemici grandi che resistono a più colpi
- Livelli a difficoltà crescente, tre vite, esplosioni, record e pausa

## Come installarle

1. Scarica i file `.g3a` dalla sezione **Releases** di questo repository (colonna a destra).
2. Collega la calcolatrice al PC con il cavo USB.
3. Sulla calcolatrice apri **Link** e scegli **USB Flash**. Sul PC compare come una chiavetta.
4. Copia i file `.g3a` nella cartella principale della "chiavetta".
5. Espelli la calcolatrice in modo sicuro e scollega il cavo.
6. Le app compaiono nel menu principale. Se non le vedi, spegni e riaccendi la calcolatrice.

Se hai già versioni precedenti delle stesse app, cancellale prima di copiare quelle nuove.

## Comandi

| App | Tasti |
|---|---|
| Mate | 1-4 o frecce + EXE per scegliere, EXIT per tornare |
| Chimica | F1 elemento, F2 nuovo composto, F3 freccia, F4 carica, F5 esempio, F6 bilancia |
| Orologio | F1 avvia/ferma, F2 parziale o +10 s, F3 azzera, F6 cambia modalità |
| Sparatutto | Frecce muovi, EXE o SHIFT spara, F1 pausa, EXIT esci |

## Come sono fatti

I programmi sono scritti in **C** con [fxSDK](https://gitea.planet-casio.com/Lephenixnoir/fxSDK) e la libreria grafica [gint](https://gitea.planet-casio.com/Lephenixnoir/gint) di Lephenixnoir (Planète Casio). La compilazione è automatica con **GitHub Actions**: ogni modifica al codice genera i file `.g3a` aggiornati.

```
casio-addins/
├── matematica/   main.c + assets-cg (icone)
├── orologio/
├── chimica/
├── sparatutto/
└── .github/workflows/build.yml
```

### Aggiungere un'app
1. Crea una cartella con un `main.c`, e le icone `icon-uns.png` e `icon-sel.png` (92x64 pixel) in `assets-cg/`.
2. Aggiungi nome e cartella nel file `build.yml`, nella lista `matrix`.
3. Salva: la compilazione parte da sola.

## Compatibilità

Provato sulla **Casio fx-CG50**. Altri modelli con lo stesso sistema grafico potrebbero funzionare, ma non sono stati verificati.

