// Face-Cpp-Book: WERSJA REFERENCYJNA (dla prowadzącego).
//
// Dwa poziomy alokacji:
//   FaceCppBook::uzytkownicy  ->  new Uzytkownik[...]
//   Uzytkownik::wpisy         ->  new Wpis[...]   (osobno dla każdego użytkownika)
//
// Kompilacja:
//   g++ -std=c++17 -Wall -Wextra -g main.cpp -o face-cpp-book
//   ./face-cpp-book
// Kontrola wycieków i błędów pamięci:
//   g++ -std=c++17 -Wall -Wextra -g -fsanitize=address,undefined main.cpp -o face-cpp-book
//   ./face-cpp-book < scenariusz.txt

#include <iostream>
#include <sstream>
#include <string>

// ---------------------------------------------------------------------------
// Typy
// ---------------------------------------------------------------------------

struct Wpis {
    std::string tresc;
};

// UWAGA: Uzytkownik zawiera surowy wskaźnik, który POSIADA pamięć.
// Zwykłe kopiowanie (u2 = u1) kopiuje tylko adres, nie wpisy.
// Dwa obiekty wskazują wtedy ten sam blok -> ryzyko podwójnego delete[].
// W tym programie kopiujemy Uzytkownik tylko tam, gdzie zaraz potem
// zerujemy wskaźnik w obiekcie źródłowym (ręczne przeniesienie własności).
struct Uzytkownik {
    std::string imie;
    std::string nazwisko;

    Wpis* wpisy = nullptr;    // dynamiczna tablica: new Wpis[pojemnoscWpisow]
    int liczbaWpisow = 0;     // ile miejsc jest ZAJĘTYCH
    int pojemnoscWpisow = 0;  // ile miejsc jest ZAALOKOWANYCH
};

struct FaceCppBook {
    Uzytkownik* uzytkownicy = nullptr;  // dynamiczna tablica: new Uzytkownik[...]
    int liczbaUzytkownikow = 0;
    int pojemnoscUzytkownikow = 0;
};

// ---------------------------------------------------------------------------
// Deklaracje funkcji
// ---------------------------------------------------------------------------

// --- operacje na portalu (obsługa pamięci) ---
void inicjalizuj(FaceCppBook& portal, int pojemnosc);
void dodajUzytkownika(FaceCppBook& portal, const std::string& imie,
                      const std::string& nazwisko);
bool usunUzytkownika(FaceCppBook& portal, int indeks);
void dodajWpis(Uzytkownik& u, const std::string& tresc);
bool edytujWpis(Uzytkownik& u, int indeks, const std::string& nowaTresc);
bool usunWpis(Uzytkownik& u, int indeks);
void wypisz(const Uzytkownik& u);
void wypisz(const FaceCppBook& portal);
void zwolnij(Uzytkownik& u);
void zniszcz(FaceCppBook& portal);

// --- pomocnicze: wyszukiwanie, wejście/wyjście ---
int znajdzUzytkownika(const FaceCppBook& portal, const std::string& imie,
                      const std::string& nazwisko);
void wypiszMenu();
std::string wczytajLinie(const std::string& pytanie);
int wczytajLiczbe(const std::string& pytanie);
int wybierzUzytkownika(const FaceCppBook& portal);

// ---------------------------------------------------------------------------

int main()
{
    FaceCppBook portal;
    inicjalizuj(portal, 2);

    while (true) {
        wypiszMenu();
        int wybor = wczytajLiczbe("Wybór: ");
        if (!std::cin || wybor == 0) {  // koniec danych albo "0"
            break;
        }

        switch (wybor) {
        case 1:
            wypisz(portal);
            break;

        case 2: {
            std::string imie = wczytajLinie("Imię: ");
            std::string nazwisko = wczytajLinie("Nazwisko: ");
            dodajUzytkownika(portal, imie, nazwisko);
            break;
        }

        case 3: {
            int i = wybierzUzytkownika(portal);
            if (i != -1) {
                usunUzytkownika(portal, i);
            }
            break;
        }

        case 4: {
            int i = wybierzUzytkownika(portal);
            if (i != -1) {
                std::string tresc = wczytajLinie("Treść wpisu: ");
                dodajWpis(portal.uzytkownicy[i], tresc);
            }
            break;
        }

        case 5: {
            int i = wybierzUzytkownika(portal);
            if (i != -1) {
                int nr = wczytajLiczbe("Numer wpisu: ");
                std::string tresc = wczytajLinie("Nowa treść: ");
                if (!edytujWpis(portal.uzytkownicy[i], nr, tresc)) {
                    std::cout << "Nie ma takiego wpisu.\n";
                }
            }
            break;
        }

        case 6: {
            int i = wybierzUzytkownika(portal);
            if (i != -1) {
                int nr = wczytajLiczbe("Numer wpisu: ");
                if (!usunWpis(portal.uzytkownicy[i], nr)) {
                    std::cout << "Nie ma takiego wpisu.\n";
                }
            }
            break;
        }

        case 7: {
            int i = wybierzUzytkownika(portal);
            if (i != -1) {
                wypisz(portal.uzytkownicy[i]);
            }
            break;
        }

        default:
            std::cout << "Nieznana opcja.\n";
        }
    }

    zniszcz(portal);
    std::cout << "Do zobaczenia!\n";
    return 0;
}

// ---------------------------------------------------------------------------
// Definicje: operacje na portalu
// ---------------------------------------------------------------------------

void inicjalizuj(FaceCppBook& portal, int pojemnosc)
{
    // Nie wiemy w czasie kompilacji, ilu będzie użytkowników,
    // więc tablicę tworzymy na stercie, w czasie działania programu.
    portal.uzytkownicy = new Uzytkownik[pojemnosc];
    portal.liczbaUzytkownikow = 0;
    portal.pojemnoscUzytkownikow = pojemnosc;
}

void dodajUzytkownika(FaceCppBook& portal, const std::string& imie,
                      const std::string& nazwisko)
{
    if (portal.liczbaUzytkownikow == portal.pojemnoscUzytkownikow) {
        // Brak miejsca: tablicy nie da się "rozciągnąć". Tworzymy nową,
        // dwa razy większą, przenosimy do niej użytkowników i zwalniamy starą.
        int nowaPojemnosc = portal.pojemnoscUzytkownikow == 0
                                ? 2
                                : 2 * portal.pojemnoscUzytkownikow;
        Uzytkownik* wieksza = new Uzytkownik[nowaPojemnosc];

        for (int i = 0; i < portal.liczbaUzytkownikow; i++) {
            // To przypisanie kopiuje imię, nazwisko, liczniki ORAZ WSKAŹNIK wpisy.
            // Tablica wpisów NIE jest kopiowana: po tej linii stary i nowy
            // obiekt wskazują ten sam blok Wpis[].
            wieksza[i] = portal.uzytkownicy[i];

            // Ręczne przeniesienie własności: od teraz za wpisy odpowiada
            // wyłącznie wieksza[i]. Stary obiekt "zapomina" o bloku.
            portal.uzytkownicy[i].wpisy = nullptr;
            portal.uzytkownicy[i].liczbaWpisow = 0;
            portal.uzytkownicy[i].pojemnoscWpisow = 0;
        }

        // Adresy wypisujemy PRZED delete[]: po zwolnieniu stary adres
        // jest nieważny i nie wolno go już używać (nawet do wypisania).
        std::cout << "[użytkownicy: pojemność " << portal.pojemnoscUzytkownikow
                  << " -> " << nowaPojemnosc << ", adres "
                  << portal.uzytkownicy << " -> " << wieksza << "]\n";

        // delete[] zwalnia tylko obiekty Uzytkownik w starej tablicy.
        // Ich wskaźniki wpisy są już nullptr, więc żadne wpisy nie giną.
        delete[] portal.uzytkownicy;

        portal.uzytkownicy = wieksza;
        portal.pojemnoscUzytkownikow = nowaPojemnosc;
    }

    Uzytkownik& u = portal.uzytkownicy[portal.liczbaUzytkownikow];
    u.imie = imie;
    u.nazwisko = nazwisko;
    u.wpisy = nullptr;  // wpisy zaalokujemy dopiero przy pierwszym dodajWpis
    u.liczbaWpisow = 0;
    u.pojemnoscWpisow = 0;

    portal.liczbaUzytkownikow++;
}

bool usunUzytkownika(FaceCppBook& portal, int indeks)
{
    if (indeks < 0 || indeks >= portal.liczbaUzytkownikow) {
        return false;
    }
    // 1. Usuwany użytkownik oddaje swoją tablicę wpisów.
    zwolnij(portal.uzytkownicy[indeks]);

    // 2. Przesuwamy pozostałych w lewo. Każde przypisanie kopiuje wskaźnik
    //    wpisy, więc przez chwilę dwa sąsiednie obiekty wskazują ten sam blok...
    for (int i = indeks; i < portal.liczbaUzytkownikow - 1; i++) {
        portal.uzytkownicy[i] = portal.uzytkownicy[i + 1];
    }

    // 3. ...dlatego ostatni (zdublowany) obiekt musi zapomnieć o bloku.
    //    Bez tego zniszcz() zwolniłby tę samą tablicę wpisów dwa razy.
    Uzytkownik& ostatni = portal.uzytkownicy[portal.liczbaUzytkownikow - 1];
    ostatni.imie = "";
    ostatni.nazwisko = "";
    ostatni.wpisy = nullptr;
    ostatni.liczbaWpisow = 0;
    ostatni.pojemnoscWpisow = 0;

    portal.liczbaUzytkownikow--;
    return true;
}

void dodajWpis(Uzytkownik& u, const std::string& tresc)
{
    if (u.liczbaWpisow == u.pojemnoscWpisow) {
        // Pierwszy wpis: tablica jeszcze nie istnieje (wpisy == nullptr).
        // Kolejne razy: tablica jest pełna, więc podwajamy pojemność.
        int nowaPojemnosc = u.pojemnoscWpisow == 0 ? 2 : 2 * u.pojemnoscWpisow;
        Wpis* wieksza = new Wpis[nowaPojemnosc];

        for (int i = 0; i < u.liczbaWpisow; i++) {
            wieksza[i] = u.wpisy[i];  // Wpis zawiera tylko std::string: kopia jest bezpieczna
        }

        std::cout << "[wpisy " << u.imie << ": pojemność " << u.pojemnoscWpisow
                  << " -> " << nowaPojemnosc << ", adres " << u.wpisy << " -> "
                  << wieksza << "]\n";

        delete[] u.wpisy;  // delete[] nullptr jest dozwolone i nic nie robi
        u.wpisy = wieksza;
        u.pojemnoscWpisow = nowaPojemnosc;
    }

    u.wpisy[u.liczbaWpisow].tresc = tresc;
    u.liczbaWpisow++;
}

bool edytujWpis(Uzytkownik& u, int indeks, const std::string& nowaTresc)
{
    if (indeks < 0 || indeks >= u.liczbaWpisow) {
        return false;
    }
    u.wpisy[indeks].tresc = nowaTresc;
    return true;
}

bool usunWpis(Uzytkownik& u, int indeks)
{
    if (indeks < 0 || indeks >= u.liczbaWpisow) {
        return false;
    }
    // Przesuwamy kolejne wpisy o jedno miejsce w lewo.
    for (int i = indeks; i < u.liczbaWpisow - 1; i++) {
        u.wpisy[i] = u.wpisy[i + 1];
    }
    u.liczbaWpisow--;
    u.wpisy[u.liczbaWpisow].tresc = "";  // porządek w zwolnionym miejscu
    // Pojemności nie zmniejszamy: miejsce zostaje na kolejne wpisy.
    return true;
}

void wypisz(const Uzytkownik& u)
{
    std::cout << u.imie << ' ' << u.nazwisko << "  (wpisy " << u.liczbaWpisow
              << '/' << u.pojemnoscWpisow << ", adres " << u.wpisy << ")\n";
    for (int i = 0; i < u.liczbaWpisow; i++) {
        std::cout << "    [" << i << "] " << u.wpisy[i].tresc << '\n';
    }
}

void wypisz(const FaceCppBook& portal)
{
    std::cout << "Portal: użytkownicy " << portal.liczbaUzytkownikow << '/'
              << portal.pojemnoscUzytkownikow << ", adres "
              << portal.uzytkownicy << '\n';
    for (int i = 0; i < portal.liczbaUzytkownikow; i++) {
        std::cout << "  ";
        wypisz(portal.uzytkownicy[i]);
    }
}

void zwolnij(Uzytkownik& u)
{
    delete[] u.wpisy;
    u.wpisy = nullptr;  // brak wiszącego wskaźnika; ponowne zwolnij() jest bezpieczne
    u.liczbaWpisow = 0;
    u.pojemnoscWpisow = 0;
}

void zniszcz(FaceCppBook& portal)
{
    // Kolejność ma znaczenie: najpierw zasoby "wewnętrzne" (Wpis[]),
    // dopiero potem tablica, która przechowuje wskaźniki do nich (Uzytkownik[]).
    // Odwrotnie: stracilibyśmy adresy wpisów -> wyciek.
    for (int i = 0; i < portal.liczbaUzytkownikow; i++) {
        zwolnij(portal.uzytkownicy[i]);
    }
    delete[] portal.uzytkownicy;

    portal.uzytkownicy = nullptr;
    portal.liczbaUzytkownikow = 0;
    portal.pojemnoscUzytkownikow = 0;
}

// ---------------------------------------------------------------------------
// Definicje: pomocnicze (wyszukiwanie, wejście/wyjście)
// ---------------------------------------------------------------------------

// Zwraca INDEKS użytkownika albo -1. Indeks, nie wskaźnik: wskaźnik
// przestałby być ważny po powiększeniu tablicy użytkowników.
int znajdzUzytkownika(const FaceCppBook& portal, const std::string& imie,
                      const std::string& nazwisko)
{
    for (int i = 0; i < portal.liczbaUzytkownikow; i++) {
        if (portal.uzytkownicy[i].imie == imie &&
            portal.uzytkownicy[i].nazwisko == nazwisko) {
            return i;
        }
    }
    return -1;
}

void wypiszMenu()
{
    std::cout << "\n=== Face-Cpp-Book ===\n"
                 "1. Wypisz portal\n"
                 "2. Dodaj użytkownika\n"
                 "3. Usuń użytkownika\n"
                 "4. Dodaj wpis\n"
                 "5. Edytuj wpis\n"
                 "6. Usuń wpis\n"
                 "7. Wypisz wpisy użytkownika\n"
                 "0. Koniec\n";
}

// Wczytuje całą linię (treść wpisu może zawierać spacje).
std::string wczytajLinie(const std::string& pytanie)
{
    std::cout << pytanie;
    std::string linia;
    std::getline(std::cin, linia);
    return linia;
}

// Wczytuje liczbę całkowitą; przy błędnych danych zwraca -1.
int wczytajLiczbe(const std::string& pytanie)
{
    std::istringstream we(wczytajLinie(pytanie));
    int liczba = 0;
    if (we >> liczba) {
        return liczba;
    }
    return -1;
}

// Pyta o imię i nazwisko, zwraca indeks użytkownika albo -1.
int wybierzUzytkownika(const FaceCppBook& portal)
{
    std::string imie = wczytajLinie("Imię: ");
    std::string nazwisko = wczytajLinie("Nazwisko: ");
    int i = znajdzUzytkownika(portal, imie, nazwisko);
    if (i == -1) {
        std::cout << "Nie ma takiego użytkownika.\n";
    }
    return i;
}

// ---------------------------------------------------------------------------
// Finał: dla porównania ten sam model z std::vector (NIE używany powyżej).
//
//   struct Wpis        { std::string tresc; };
//   struct Uzytkownik  { std::string imie, nazwisko; std::vector<Wpis> wpisy; };
//   struct FaceCppBook { std::vector<Uzytkownik> uzytkownicy; };
//
//   portal.uzytkownicy.push_back({"Alicja", "Kowalska", {}});
//   portal.uzytkownicy[0].wpisy.push_back({"Cześć!"});
//
// Znikają: liczniki, pojemności, powiększanie w dodajUzytkownika i dodajWpis,
// zwolnij, zniszcz i ręczne przenoszenie własności. vector sam powiększa
// tablicę, kopiuje GŁĘBOKO (albo przenosi) i zwalnia pamięć, gdy obiekt znika.
// ---------------------------------------------------------------------------
