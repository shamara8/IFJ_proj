# IFJ 26 - Prekladač

Implementácia prekladača jazyka IFJ26 pre predmet **Formálne jazyky a prekladače (IFJ)** na FIT VUT

## Autori
- Štefan Hamara (xhamars00)
- Frederik Remeň (xremenf00)
- Kristián Dlhoš (xdlhosk00)
- Monika Kaňová (xkanovm00)

## Kompilácia
Preklad prekladača sa spustí príkazom

```make``` 

prípadne pre paralelnú kompiláciu 

```make -j4```

Vymazanie preložených bin. súborov

```make clean```

Kontrola syntaxe bez generovania bin. súborov

```make check```

Kontrola pomocou valgrindu (používa program `program.scala` v adresari `src`)

```make valgrind```

Príklad spustenia so vstupným súborom:

```./ifj26 < input.scala```