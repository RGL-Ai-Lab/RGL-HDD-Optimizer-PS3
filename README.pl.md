# RGL HDD Optimizer PS3 — 0.1.4 Auto

[English](README.md) · [Weryfikacja sprzętowa](VALIDATION.md) · [Sumy SHA-256](SHA256SUMS)

Natywne narzędzie homebrew PS3 odczytujące ATA IDENTIFY i SMART wewnętrznego HDD. APM 254 ogranicza agresywną politykę oszczędzania energii, co może zmniejszać liczbę cykli parkowania głowicy. Nie jest to ustawienie konkretnego czasu parkowania ani gwarancja jego wyłączenia.

## Pobieranie i zgodność

- [Aplikacja z interfejsem 0.1.3 (PKG)](RGL-HDD-Optimizer-PS3-0.1.3.pkg).
- [Helper autonomiczny 0.1.4 (PKG)](RGL-HDD-Optimizer-PS3-0.1.4-auto.pkg).
- [Skrypt startowy](auto-apm-boot.bat), [token zgody](auto.enabled.template), [przykładowy autoexec](autoexec.example.bat).

**Wersja eksperymentalna, sprawdzona na jednej konfiguracji:** PS3 Pro V4, CFW 4.93 CEX, Cobra 8.5, webMAN MOD 1.47.50c Full, HDD HGST HTS721010A9E630 z bazowym APM 128. Inne modele dysków są blokowane przy próbie zapisu. Nie kwalifikowano niezależnie innych firmware, HEN ani zimnego startu. Operacje ATA mogą zawiesić konsolę; wykonaj backup danych i nie używaj na uszkodzonym dysku.

## Jednorazowe uruchomienie automatyki

1. Zainstaluj oba PKG. Uruchom aplikację ręczną RGLHD0003, zaakceptuj odczyt, potwierdź zgodny dysk i bazowe APM 128. Wybierz optymalizację i potwierdź oba ostrzeżenia. Powstanie plik original.bin powiązany z konkretnym HDD.
2. Lokalnym menedżerem plików lub narzędziami webMAN skopiuj auto-apm-boot.bat do /dev_hdd0/game/RGLHD0004/USRDIR/auto-apm-boot.bat. Skopiuj auto.enabled.template jako /dev_hdd0/game/RGLHD0003/USRDIR/auto.enabled (dokładne bajty, zakończenie LF). Token oznacza świadomą zgodę na automat.
3. Zabezpiecz istniejący /dev_hdd0/autoexec.bat. Jeśli pliku nie ma, skopiuj tam autoexec.example.bat. Jeśli istnieje, dopisz po dotychczasowych zadaniach startowych, zachowując CRLF oraz nowy wiersz przed blokiem:

       wait xmb
       wait 45
       call /dev_hdd0/game/RGLHD0004/USRDIR/auto-apm-boot.bat

   Nie nadpisuj cudzego autoexec.bat. webMAN musi obsługiwać wykonywanie lokalnego autoexec i ikonę app_home/PS3_GAME. Na testowanej konsoli stosowano istniejący 35-sekundowy etap startu menu, a potem 10 sekund opóźnienia. Przykład dla nowej instalacji nie był oddzielnie kwalifikowany.
4. Zrestartuj konsolę w XMB, nie używaj kontrolera w trakcie startu. Helper sam sprawdzi i ewentualnie przywróci APM 254. W auto.log powinno pojawić się AUTO VERIFIED APM=254 lub AUTO NOOP: fresh IDENTIFY APM=254 oraz AUTO EXIT complete. Po konfiguracji nie jest wymagany komputer, serwer ani internet.

## Zabezpieczenia

L1 na początku skryptu pomija próbę. Blokady auto.pending, auto.running i pending.lock zapobiegają ponowieniu przy niepewnym stanie. Helper sprawdza dysk, SMART, oryginalny profil i zgodę. Gdy APM=254 nie wykonuje kolejnego zapisu. Przy błędzie, zawieszeniu lub blokadzie nie ponawiaj operacji w ciemno.

Aby wyłączyć automat, w XMB i bez aktywnej operacji zmień nazwę auto.enabled i usuń tylko dopisany blok autoexec (lub przywróć niezmienioną kopię). Przywrócenie oryginalnego APM jest możliwe aplikacją ręczną. Usunięcie PKG nie przywraca ustawienia automatycznie. Zachowaj original.bin prywatnie i nie kopiuj między dyskami.

## Kompilacja

Kod źródłowy w manual/ i auto/. Zależność: https://github.com/lucasdaddiego/ps3gfx.git, commit 047e850cff3ef438a20e95a157d777f513e65b42, katalog ps3gfx/ obok tych dwóch katalogów. Zbuduj bibliotekę zgodnie z jej instrukcją, ustaw PS3DEV i wykonaj sh build.sh w obu katalogach. Licencje MIT i osobne licencje zasobów w licenses/. Pakiety są dokładnie tymi, których binaria przetestowano na sprzęcie; sam montaż PKG nie włącza automatu bez jednorazowej konfiguracji.
