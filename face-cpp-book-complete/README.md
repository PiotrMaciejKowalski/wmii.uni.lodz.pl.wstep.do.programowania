# Face-Cpp-Book: wersja referencyjna

Pełna, poprawna implementacja do przygotowania prowadzącego. Starter do live codingu jest w `../face-cpp-book`.

```bash
g++ -std=c++17 -Wall -Wextra -g main.cpp -o face-cpp-book
./face-cpp-book

# kontrola wycieków i błędów pamięci (powinno być czysto)
g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined main.cpp -o face-cpp-book
./face-cpp-book < scenariusz.txt
```

`scenariusz.txt` to gotowe wejście do menu: dodaje Alicję i Bartka, wpisy, wymusza oba powiększenia, a potem edytuje, usuwa wpis i usuwa Bartka. Przydaje się do szybkiej kontroli przed wykładem.

## Na co zwrócić uwagę w wyjściu

- Przy powiększaniu tablicy użytkowników zmienia się adres `Uzytkownik[]`, a adresy tablic `Wpis[]` każdego użytkownika **zostają te same**. To jest ręczne przeniesienie własności, a nie głęboka kopia.
- Przy powiększaniu tablicy wpisów zmienia się adres `Wpis[]` tylko tego jednego użytkownika.
- `main` obsługuje tylko menu i wejście. Całe zarządzanie pamięcią siedzi w funkcjach portalu.

Dobre miejsca na breakpoint w debuggerze: blok `if` z powiększaniem w `dodajUzytkownika` (porównanie `portal.uzytkownicy` i `wieksza` oraz `portal.uzytkownicy[i].wpisy` przed i po wyzerowaniu) oraz w `dodajWpis`.

## Przenoszenie zamiast głębokiej kopii

Przy powiększaniu `dodajUzytkownika` po `wieksza[i] = portal.uzytkownicy[i]` zeruje wskaźnik `wpisy` i liczniki w starym obiekcie, a dopiero potem wywołuje `delete[]` na starej tablicy. Głęboka kopia (nowe `new Wpis[...]` i przepisanie każdego wpisu) też byłaby poprawna, ale kosztuje: przy każdym powiększeniu portalu kopiujemy WSZYSTKIE wpisy WSZYSTKICH użytkowników, a potem stare i tak zwalniamy. Przeniesienie wskaźnika kosztuje tyle samo niezależnie od liczby wpisów.

## Celowo błędny przykład: `bledy/plytka_kopia.cpp`

**Program ma niezdefiniowane zachowanie.** Uruchamiaj go tylko z sanitizerem:

```bash
cd bledy
g++ -std=c++17 -g -fsanitize=address,undefined plytka_kopia.cpp -o plytka_kopia
./plytka_kopia      # heap-use-after-free
```

Pokazuje, co się dzieje, gdy przy powiększaniu nie przeniesiemy własności, tylko "posprzątamy" stare obiekty: nowa tablica zostaje z wiszącym wskaźnikiem, a na końcu ten sam blok byłby zwalniany dwa razy.

Schemat do narysowania na tablicy:

```
stara[0]   { "Alicja", wpisy ──┐ }
                               ├──>  Wpis[2] { "Pierwszy wpis", "" }
wieksza[0] { "Alicja", wpisy ──┘ }
```

Dwa obiekty, jeden blok. Kto go zwalnia? Jeśli oba: podwójne `delete[]`. Jeśli żaden: wyciek. Jeśli jeden, a drugi dalej czyta: wiszący wskaźnik.
