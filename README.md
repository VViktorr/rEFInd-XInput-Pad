# rEFInd XInput Pad

**Patriot 6.3** jest modyfikacją rEFInd 0.14.2 dla UEFI x86-64. Odbiera wejście z pada 8BitDo Ultimate 2 bezpośrednio w menu rozruchowym. Liczniki USB, diagnostyka wyjść i ustawienia są dostępne przed uruchomieniem systemu operacyjnego.

To aktualizacja istniejącej instalacji Patriot 6.2 na pendrivie. Instalator jest przeznaczony dla konkretnej konfiguracji sprzętu i sprawdza poprzedni obraz EFI, shim oraz nośnik. **Nie uruchamiaj go na innym zestawie.**

## Instalacja na przygotowanym Patriocie

1. Pobierz repozytorium przez **Code → Download ZIP** i rozpakuj całość.
2. Przeczytaj [instrukcję instalacji i MOK](Patriot/Instrukcja.txt). Uruchom `Patriot\Instaluj.cmd` w Windows i wybierz **6**.
3. **P** przygotowuje pliki i kopię 6.2. Dotychczasowy obraz pozostaje aktywny.
4. W istniejącym rEFInd wybierz **F9 → M → MOK - Patriot → Enroll hash from disk**. Zatwierdź wyłącznie zweryfikowany obraz `\Patriot63\GNU63.efi`. 
5. Po powrocie do Windows wybierz **G**. Opcja **R** przywraca 6.2.

Secure Boot pozostaje włączony. Obraz nie ma podpisu Microsoft. Ręczne zatwierdzenie skrótu w MokManager dodaje trwały wpis do listy zaufania MOK. Zachowaj zaufanie do poprzedniego obrazu i dostęp do klucza odzyskiwania BitLocker. Przełączanie wyjść i testy nie zapisują ustawień ekranu w NVRAM.

## Sterowanie

| Funkcja | Obsługa |
| --- | --- |
| Nawigacja | Lewy analog lub krzyżak, A potwierdza, Y wraca |
| Zmiana ekranu w menu głównym | X na padzie, F8 dla monitora, F11 dla TV |
| Profil domyślny | F6 Async + LED, automatyka włączona |
| Ustawienia | Czwarta ikona lub F9 |
| Testy i diagnostyka | Pierwsza pozycja w Ustawieniach |
| Narzędzia | Druga pozycja w Ustawieniach |
| Eksport logów | Opcja 8 w instalatorze Windows |

Odbiornik 2,4 GHz zmienia identyfikator z 2DC8:6013 na 2DC8:310B. W menu ikon wybudzenie pada wybiera TV 4K. Po ponownym wykryciu stacji menu próbuje wrócić na monitor 2560 × 1080. Nie jest wymagany zewnętrzny sterownik DXE.

## Testy wyjść

Wybierz **F9 → Enter → 4 → K**. Każde wyjście ma własny wzorzec z nazwą i odliczaniem przez 15 s. Klawisz Esc przerywa sekwencję. Po powrocie zaznacz, na których ekranach było widać obraz. Wysłanie wzorca przez GOP nie potwierdza widocznego sygnału.

Przełączanie jest ograniczone do rozpoznanej karty AMD 1002:7550 z obsługiwanym Driver Binding oraz pary EDID LG. **F12** wykonuje ręczną próbę klonowania. Najpierw sprawdza dwa odrębne GOP i wspólną ścieżkę zgłoszoną przez UEFI; gdy firmware nie publikuje wspólnej ścieżki, pyta sterownik AMD przez `Supported()` o oba porządki wykrytych ADR-ów DP + HDMI i wywołuje `Start()` wyłącznie po sukcesie. Przy niejednoznacznych ścieżkach lub innych błędach próba jest pomijana. Po zmianie wyjścia wykonywane jest odtworzenie poprzedniego profilu. Klonowanie na tej karcie pozostaje niepotwierdzone.

## Kod i kompilacja

- [Obsługa USB, tryby i analog](src/refind-0.14.2/refind/patriot54.h)
- [Panel ustawień i testów](src/refind-0.14.2/refind/settings63.h)
- [Rozdzielenie narzędzi](src/refind-0.14.2/refind/tools63.h)
- [Przełączanie wyjść](src/refind-0.14.2/refind/single63.h) i [odliczanie](src/refind-0.14.2/refind/pattern63.h)
- [Kontrola sum plików instalatora](Patriot/SHA256.txt)

Pełne źródła z GNU-EFI są w `Patriot/GNU/source63.tar.gz`. Pliki w `src/` można edytować bez rozpakowywania archiwum. Skrypt poniżej rozpakowuje pełne drzewo w katalogu tymczasowym, nakłada pliki z `src/` i uruchamia testy z ASan i UBSan oraz kompilację. Potrzebny jest Linux x86-64 z Bash, GCC, GNU Make, binutils, Pythonem 3 i tar.

```bash
bash build.sh
```

Wynik znajdziesz w `build/refind_x64.efi`. Różne kompilatory mogą wygenerować różne obrazy. Skrypt pozostawia pliki instalatora bez zmian. Nowy obraz wymaga weryfikacji, zaktualizowania sum i oddzielnego zatwierdzenia. Testy są symulacją protokołów. Instalator Windows i zachowanie na docelowym sprzęcie wymagają weryfikacji.

## Licencje

Zachowano informacje o autorach i licencjach upstream. Zobacz [COPYING](Patriot/GNU/COPYING.txt), [LICENSE](Patriot/GNU/LICENSE.txt) oraz nagłówki poszczególnych plików w archiwach źródeł. Dokumentacja projektu bazowego jest dostępna na [stronie rEFInd](https://www.rodsbooks.com/refind/).
