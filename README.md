# rEFInd XInput Pad — Patriot 6.4

**Patriot 6.4** jest eksperymentalną aktualizacją rEFInd 0.14.2 dla UEFI x86-64. Zachowuje obsługę pada 8BitDo Ultimate 2, ręczne przełączanie ekranów F8/F11 i dodaje w F12 próbę uzyskania wspólnego GOP dla DisplayPort + HDMI.

Wydanie jest przeznaczone wyłącznie dla przygotowanego pendrive’a Patriot Memory i konfiguracji opisanej w instrukcji. Aktualizację wykonuj z działającego **Patriot 6.3**. Nie uruchamiaj instalatora na innym nośniku.

## Instalacja z Patriot 6.3

1. Pobierz pakiet **Patriot-6.4-installer.zip**, rozpakuj całość i przeczytaj [instrukcję](Patriot/Instrukcja.txt).
2. Uruchom `Patriot\Instaluj.cmd` w Windows i wybierz **6**. Sprawdź wykryty nośnik, loader i Secure Boot.
3. Wybierz **P**. Instalator zapisze kopię aktywnego 6.3 jako `Patriot64\GNU63.bak`, skopiuje `GNU64.efi` i kopię `refind.conf`. **Nie zmienia aktywnego loadera**.
4. Uruchom komputer ponownie. W rEFInd otwórz **F9 → M → MOK - Patriot → Enroll hash from disk** i wskaż dokładnie `\Patriot64\GNU64.efi`. Nie wybieraj `grubx64.efi`, `bootx64.efi` ani sterownika.
5. Wróć do Windows i wybierz **G**. Wpisz `MOK`, aby aktywować obraz po sprawdzeniu kopii 6.3. Wybierz **6**, aby potwierdzić wersję.

**Powrót:** **B** przywraca zweryfikowany Patriot 6.3; **R** przywraca 6.2. Instalator nie usuwa wpisów MOK.

Secure Boot pozostaje włączony. Zatwierdzenie obrazu w MokManager trwale dodaje jego hash do listy zaufania MOK w NVRAM. Zachowaj zaufanie do poprzedniego obrazu, dostęp do Windows Boot Manager i klucz odzyskiwania BitLocker. Instalator sprawdza oznaczenie i charakterystykę pendrive’a, shim, aktywny loader oraz sumy SHA-256. Nie formatuje dysku i nie zmienia BCD.

## Sterowanie

| Funkcja | Obsługa |
| --- | --- |
| Nawigacja | Lewy analog lub krzyżak, A potwierdza, Y wraca |
| Zmiana ekranu w menu głównym | X na padzie, F8 dla monitora, F11 dla TV |
| Ustawienia | Czwarta ikona lub F9 |
| Testy i diagnostyka | Pierwsza pozycja w Ustawieniach |
| Narzędzia | Druga pozycja w Ustawieniach |
| Eksport logów | Opcja 8 w instalatorze Windows |

Nie jest wymagany zewnętrzny sterownik DXE pada. Zachowano plik ustawień `patriot63.cfg` dla zgodności z istniejącą konfiguracją. Log próby GOP pozostaje pod nazwą `gop63.log`.

## Eksperymentalna próba wspólnego GOP

Wybierz **F9 → Testy i diagnostyka → F12 → K**. Zachowaj podłączoną klawiaturę.

F12 najpierw sprawdza dwa niezależne GOP i wspólną ścieżkę opublikowaną przez firmware. Gdy firmware nie publikuje wspólnej ścieżki, test pyta sterownik AMD przez `Supported()` o dwa porządki wykrytych ADR-ów DP + HDMI. `Start()` zostaje wywołany wyłącznie dla ścieżki zaakceptowanej przez `Supported()`. Gdy oba porządki zostaną odrzucone albo wynik jest niejednoznaczny, obraz nie jest przełączany.

Po wywołaniu `Start()` program ponownie wyszukuje GOP i próbuje przywrócić poprzedni ekran oraz rozdzielczość. To eksperyment — obsługa wspólnego GOP zależy od konkretnego sterownika AMD i firmware. **Testy hostowe i kompilacja nie potwierdzają, że obraz pojawi się fizycznie na obu ekranach.** Zachowaj możliwość uruchomienia Windows Boot Manager. F8 i F11 pozostają dostępne jako ręczne przełączanie.

## Kod, testy i kompilacja

- [Obsługa USB, tryby i analog](src/refind-0.14.2/refind/patriot54.h)
- [Panel ustawień i testów](src/refind-0.14.2/refind/settings63.h)
- [Próba wspólnego GOP](src/refind-0.14.2/refind/clone62.h)
- [Wykrywanie GOP i ADR](src/refind-0.14.2/refind/probe58.h)
- [Kontrola sum plików instalatora](Patriot/SHA256.txt)

Pełne źródła 6.4 z GNU-EFI są w `Patriot/GNU/source64.tar.gz`. Archiwum zawiera pełne źródła bazowe oraz aktualne pliki z `src/`. Na Linux x86-64 z Bash, GCC, GNU Make, binutils, Pythonem 3 i tar można uruchomić:

```bash
bash build.sh
```

Wynik testowego builda znajdziesz w `build/refind_x64.efi`. Różne toolchainy mogą tworzyć różne obrazy; nie podmieniaj ręcznie loadera bez kontroli SHA i procedury MOK z instrukcji. Testy ASan/UBSan symulują protokoły UEFI — nie zastępują próby na fizycznej RX 9070 XT, Denonie, monitorze i TV.

## Licencje

Zachowano informacje o autorach i licencjach upstream. Zobacz [COPYING](Patriot/GNU/COPYING.txt), [LICENSE](Patriot/GNU/LICENSE.txt) oraz nagłówki poszczególnych plików w archiwum źródeł. Dokumentacja projektu bazowego jest dostępna na [stronie rEFInd](https://www.rodsbooks.com/refind/).
