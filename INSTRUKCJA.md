# Porter 1.1.0 — instrukcja obsługi

Porter to symulacja kolumny basowej z tweeterem, domieszką DI i gałką Sustain. Kolumny są zsyntezowane (filtry), nie są kopią konkretnych paczek.

## Instalacja

1. Rozpakuj `release/Porter_1.1.0_MPC.zip` i skopiuj folder `Ml Dean - VST - Porter` do `VST2 Plugins` na dysku MPC.
2. MPC OS 3.10.1 lub nowszy. W Preferences → Enhancements włącz **Enable Enhancements** i **External Plugin Support**.
3. Zrestartuj MPC.
4. Dodaj Porter w slocie **Insert**, z grupy **External Plugins**.

Przed testowaniem zapisz projekt.

## Droga sygnału

```
Bas → przester (np. Perry) → Porter: Sustain → kolumna + tweeter → mikrofon i odległość → DI Mix → Low/High Cut → Level
```

Mikrofon i odległość działają tylko na kolumnę, nie na tweeter ani DI.

## Kontrolki

| Kontrolka | Zakres | Domyślnie | Co robi |
| --- | --- | --- | --- |
| Cab | 1x15 / 4x10 / 8x10 / 1x18 | 8x10 | Wybór kolumny |
| Mic Edge | 0 do 10 | 7 | 0 to środek głośnika (jaśniej), 10 to brzeg (ciemniej) |
| Distance | 0 do 10 | 1,5 | 0 to mikrofon przy siatce (więcej dołu) |
| Sustain | 0 do 10 | 3 | Podbija cichnącą nutę; 0 wyłącza |
| Tweeter | 0 do 10 | 1,5 | Dokłada górę ponad zakres kolumny |
| DI Mix | 0 do 10 | 0,7 | Domieszuje sygnał sprzed kolumny (z obciętą górą, ok. 2,5 kHz) |
| Low Cut | 20 do 150 Hz | 35 Hz | Obcina dół |
| High Cut | 2000 do 12000 Hz | 7000 Hz | Obcina górę |
| Level | -18 do +18 dB | 0 dB | Głośność wyjściowa |
| Blend | 0 do 100% | 100% | Miks z czystym sygnałem: 0 to nieprzetworzone wejście, 100 to sama kolumna. Level i Sustain nie zmieniają czystego toru |

**Q-Linki:** Cab, Mic Edge, Sustain. Z Shift: Tweeter, DI Mix, Level.

Osobnego bypassu we wtyczce nie ma, użyj bypassu insertu na MPC.

DI Mix bierze to, co wchodzi do Portera. Jeśli przed nim stoi przester, czysty bas domieszasz jego gałką Blend.

## Kolumny

- **1x15:** okrągła, ciepła, góra szybko gaśnie.
- **4x10:** wyraźny środek i atak, mniej najniższego dołu.
- **8x10:** duża i zwarta, mocny niski środek.
- **1x18:** głęboki sub, bardzo ciemna (tweeter prawie niesłyszalny).

## Programy

| Program | Cab | Mic Edge | Distance | High Cut | Tweeter | DI Mix |
| --- | --- | --- | --- | --- | --- | --- |
| 8x10 | 8x10 | 7 | 1,5 | 7000 Hz | 1,5 | 0,7 |
| 1x15 Vintage | 1x15 | 7 | 9 | 5000 Hz | 5 | 3 |
| 4x10 | 4x10 | 9 | 3 | 9000 Hz | 7 | 0 |
| 1x18 | 1x18 | 3 | 3 | 7000 Hz | 3 | 0 |

We wszystkich: Low Cut 35 Hz, Level 0 dB. Sustain 3, tylko w 4x10 jest 0,5.

## Gdy coś nie gra

- **Piasek albo syk:** zmniejsz Tweeter, High Cut lub przesuń Mic Edge w stronę 10.
- **Dudni:** zwiększ Low Cut albo Distance.
- **Brakuje ataku:** dodaj DI Mix albo wybierz 4x10.
- **Sustain działa za słabo albo za mocno:** zależy od poziomu sygnału na wejściu.
