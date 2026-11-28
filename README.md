# Projekt Systemy Operacyjne 2026/2027 - Temat 11: Metro
**Autor**: Jakub Rajchel\
**Numer albumu**: 158219\
**Grupa laboratoryjna**: 4\
**Link do repozytorium**: https://github.com/rkubapl/SO_Metro

## Opis projektu
Ze stacji metra można odjechać w kierunku A lub w kierunku B.
O tym w którym kierunku odjedzie dany pociąg informuje pasażerów Zawiadowca bezpośrednio przed przyjazdem pociągu na stację.
Na stacji stoi pociąg o pojemności P pasażerów, w którym jednocześnie można przewieźć maksymalnie R rowerów.
Do pociągu są trzy wejścia (każde może pomieścić jedną osobę): dwa dla pasażerów z bagażem podręcznym i trzecie (na końcu składu) dla pasażerów z rowerami.
Do każdego z wejść pasażerowie ustawiają się wg zasady „najkrótszej kolejki”.

Pociąg odjeżdża co określoną ilość czasu T (np.: co 5 minut). W momencie odjazdu maszynista musi dopilnować aby na wejściach nie było żadnego wchodzącego pasażera.
Jednocześnie musi dopilnować by liczba wszystkich pasażerów pociągu nie przekroczyła P i liczba pasażerów z rowerami nie była większa niż R.
Po odjeździe pociągu na jego miejsce pojawia się natychmiast (jeżeli jest dostępny) nowy skład o takiej samej pojemności jak poprzedni.
Łączna liczba pociągów wynosi N, każdy o pojemności P z R miejscami na rowery.

Pasażerowie w różnym wieku przychodzą na stację w losowych momentach czasu.
Przed wejściem na przystanek kupują bilet w kasie (K) na pociąg odjeżdżający w kierunku A lub B.
Istnieje pewna liczba osób VIP (ok. 0.5% na każdy z kierunków) – posiadająca wcześniej wykupiony bilet, które nie płacą za bilet i mogą wejść do metra i do pociągu z pominięciem kolejki oczekujących.
Dzieci w wieku poniżej 8 roku życia mogą wejść do pociągu tylko pod opieką osoby dorosłej (dziecko zajmuje osobne miejsce w pociągu).
Kasa rejestruje wszystkie wchodzące osoby (ID procesu/wątku).
Każdy pasażer przy wejściu do pociągu okazuje maszyniście ważny bilet – do pociągu nie może wejść osoba bez wykupionego wcześniej biletu.

Pociągi przewożą pasażerów do miejsca docelowego (A lub B) i po czasie Ti (wartość losowa dla kierunku A inna niż dla kierunku B) wracają na stację.
Pociąg, który pierwotnie jechał w kierunku A zmienia kierunek i w momencie powrotu na stacje jedzie w kierunku B.

Na polecenie zawiadowcy (sygnał 1) pociąg, który w danym momencie stoi na stacji może odjechać z niepełną liczbą pasażerów.
Po otrzymaniu od zawiadowcy polecenia (sygnał 2) pasażerowie nie mogą wsiąść do żadnego pociągu - nie mogą wejść na dworzec.
Pociągi kończą pracę po rozwiezieniu wszystkich pasażerów.

Napisz programy symulujące działanie zawiadowcy, kasy, maszynisty i pasażerów.
Raport z przebiegu symulacji (logi) zapisać w pliku (plikach) tekstowym.
