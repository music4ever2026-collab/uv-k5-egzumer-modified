# Broadband Scanner – Konzept und technische Umsetzung

**Status:** Architektur festgehalten – noch keine Implementierung  
**Zielplattform:** Quansheng UV-K5 / BK4819  
**Arbeitsbranch:** `development`  
**Leitidee:** „Nicht mehr hauptsächlich ein Funkgerät, das auch scannen kann, sondern ein Scanner, der zusätzlich ein Funkgerät ist.“

Dieses Dokument beschreibt das gemeinsam festgelegte Ziel, die Quellen der technischen Ideen und die Trennung zwischen wiederverwendbarer Technik und neu zu entwickelnder Funktionalität. Es ist ausdrücklich noch keine Zusage, dass die genannten Geschwindigkeiten auf dem UV-K5 erreicht werden.

---

## 1. Verbindliche Projektregeln

- Ausschließlich auf `development` arbeiten. `main` bleibt unangetastet.
- Vor jeder Dateiänderung den aktuellen Stand und Blob-SHA neu abrufen.
- Vorhandene Funkgerätefunktionen erhalten: AM Fix, Broadcast FM, UART, Audio/MicBar und normale Sende-/Empfangsfunktionen.
- **`app/scanner.c` und `app/scanner.h` bleiben unangetastet.** Sie enthalten den bestehenden Speicher-/Frequenzscanner und die CTCSS/DCS-Erkennung.
- Spectrum nicht entfernen, bevor der neue Scanner integriert und auf dem Gerät erfolgreich geprüft wurde.
- Keine Builds oder GitHub-Actions-Läufe durch den Entwickler-Assistenten starten. Builds und Gerätetests führt der Nutzer selbst aus.
- Keine Testergebnisse oder grünen Builds behaupten, die nicht tatsächlich geprüft wurden.
- Flash-Reserve erhalten; nicht den gesamten verfügbaren Speicher verplanen.

## 2. Quellen: Was wir übernehmen und was nicht

### 2.1 NUNU / Kamilsss655 – wichtigste technische Inspirationsquelle

Projekt: https://github.com/kamilsss655/uv-k5-firmware-custom

Untersuchte Dateien:
- `app/spectrum.c`
- `app/chFrScanner.c`
- `app/scanner.c`
- `Makefile`

**Übernehmen bzw. als Vorlage verwenden:**
- Spectrum-basierte RSSI-Messung und deren zeitliche Abstimmung.
- Glitch-Messung des BK4819 vor dem Auslesen des RSSI-Wertes (Register 0x63 / RSSI Register 0x67 in der untersuchten Implementierung).
- Band-/UHF-bezogene RSSI-Korrektur als Konzept. Die konkreten Offsets müssen auf unserem Gerät neu bewertet und kalibriert werden.
- Schnellerer Messpfad, wo eine vollständige Funkgeräte-Neukonfiguration pro Frequenz nicht nötig ist.
- Blacklist als Bedienidee für störende Frequenzen.
- Übernahme eines gefundenen Frequenztreffers in den VFO als mögliche spätere Komfortfunktion.

**Nicht blind übernehmen:**
- NUNUs Spectrum-UI und dessen Peak-/Wasserfall-orientierte Bedienung. Unser Ziel ist ein eigenständiger Scanner mit großer Frequenzanzeige.
- NUNUs konkrete RSSI-Grenzwerte und Korrekturtabellen. Diese sind nicht ohne Messung auf unsere Firmware-/Gerätekonfiguration übertragbar.
- Die berichtete Geschwindigkeit des Spectrum Channel Scan. Die ca. 4,5-fache Beschleunigung bezieht sich auf gespeicherte Kanäle (im Projektvergleich etwa 200 Kanäle in ca. 4 statt 18 Sekunden), nicht auf einen kontinuierlichen Breitband-Suchlauf.

### 2.2 Armel / F4HWN – FAST-Scan-Prinzip

Dokumentation: https://github.com/armel/uv-k1-k5v3-firmware-custom/wiki/Scanning

**Idee für unseren Scanner:**
- Ein leichter RSSI-Vorcheck kann offensichtlich ruhige Frequenzen bzw. Frequenzblöcke schneller überspringen.
- Nur Kandidaten, die den Vorcheck bestehen, werden vollständig abgestimmt und im Empfangspfad geprüft.
- Ein adaptiver lokaler Rauschboden kann helfen, störanfällige Bereiche nicht dauernd als Treffer zu melden.

**Wichtig:** Das ist ein Architekturvorbild, keine Garantie für eine bestimmte Scanrate oder lückenlose Erkennung. Die Vorprüfung darf keine kurzen oder schwachen Aussendungen systematisch übersehen. PLL-Einschwingzeit, Filterumschaltung und Empfänger-Reaktionszeit müssen berücksichtigt werden.

### 2.3 Bestehende Egzumer-/Projektbasis – wiederverwenden

Unsere aktuelle Basis enthält bereits:
- `app/spectrum.c/.h`: Frequenzabstimmung, Filterpfadwahl, BK4819-RSSI-/Glitch-Messung und Spectrum-Empfangsumschaltung.
- `app/scanner.c/.h`: normaler Speicher-/Frequenzscanner sowie CTCSS/DCS-Erkennung.
- `app/action.c`, `ui/menu.c`, `settings.h`: Menü- und Aktionsintegration.
- `Makefile`: Ein-/Ausschalten und Einbinden der Spectrum-Komponenten.

**Wiederverwenden:** Nur die nach Prüfung geeigneten Hardware- und Messmechanismen aus Spectrum sowie vorhandene Menü-/Radio-Schnittstellen.

**Nicht verändern:** Den bestehenden normalen Scanner in `app/scanner.c`. Der neue Breitbandscanner erhält einen eigenen Modulnamen und eine getrennte Zustandsmaschine.

### 2.4 Lizenz- und Herkunftshinweis

Die untersuchten Projekte sind eigenständige Open-Source-Firmwareprojekte. Vor einer direkten Übernahme von Quellcode müssen Lizenzdateien, Copyright-Hinweise und die jeweiligen Bedingungen geprüft und eingehalten werden. Bevorzugt werden zunächst die dokumentierten technischen Konzepte nach eigener Implementierung. Diese Dokumentation allein kopiert keinen fremden Quellcode.

---

## 3. Zielarchitektur: eigenständiger Breitbandscanner

Vorgesehene neue Dateien:
- `app/broadband_scanner.c`
- `app/broadband_scanner.h`

Die endgültige Dateiaufteilung wird vor der Implementierung anhand der vorhandenen Schnittstellen festgelegt.

Der neue Scanner soll als eigenständige Engine arbeiten:
1. Scanprofil oder manuelle Frequenzspanne laden.
2. Frequenz und Schrittweite bestimmen.
3. Schnellen, hardwaregerechten Mess-/Vorprüfpfad ausführen.
4. Bei einem möglichen Treffer sauber in den vollständigen Empfang wechseln.
5. Signal halten, bis das Signalende zuverlässig bestätigt ist.
6. Automatisch weitersuchen oder auf manuelle Bedienung warten.

Die Engine darf nicht von einer grafischen Spectrum-Darstellung abhängig sein.

### 3.1 Signalprüfung und Empfangsverhalten

- Ein Träger ohne hörbare Sprache („Leerträger“) gilt ebenfalls als Treffer.
- Bei erkanntem Signal sofort auf der Frequenz stoppen und Empfang ermöglichen.
- Solange das Signal anliegt, nicht weitersuchen.
- Wiederaufnahme erst nach bestätigtem Signalende.
- Einzelne RSSI-Einbrüche dürfen keine voreilige Wiederaufnahme auslösen. Dafür sind mehrere stabile Unterschreitungen, Hysterese und eine passende Freigabezeit vorzusehen.
- RSSI, Squelch-Status, Glitch-Messung und ggf. Tail-Interrupt sind unterschiedliche Informationen. Ihre Eignung muss am BK4819 geprüft werden; sie dürfen nicht ohne Nachweis gleichgesetzt werden.
- Die Mess-/Abstimmzeit muss so gewählt werden, dass kurze Aussendungen nicht unnötig verpasst werden.

### 3.2 Bedienzustände

| Zustand / Taste | Verbindliches Verhalten |
|---|---|
| AUTO | Suchlauf aktiv; bei Signal stoppen; nach bestätigtem Signalende automatisch fortsetzen |
| PAUSE | Aktuelle Frequenz unbegrenzt festhalten – unabhängig davon, ob ein Signal vorhanden ist |
| WEITER / RESUME | Nach PAUSE den Suchlauf ausdrücklich fortsetzen |
| SKIP | Aktuelle Frequenz für den Rest der laufenden Scan-Sitzung überspringen |
| EXIT | Scanner beenden und sauber in den vorherigen Funkgerätebetrieb zurückkehren |

PAUSE und signalbedingter Empfangsstopp sind getrennte Zustände. Beispiel: Der Scanner findet ein Gespräch. Nach Gesprächsende möchte der Nutzer noch auf der Frequenz bleiben und drückt PAUSE. Erst WEITER setzt die Suche fort.

SKIP ist zunächst eine sitzungsbezogene Blacklist. Eine dauerhafte, gespeicherte Sperrliste ist eine mögliche spätere Erweiterung, aber kein Bestandteil des ersten funktionsfähigen Standes.

### 3.3 Anzeige

- Große, kontrastreiche Frequenzanzeige als Hauptinhalt.
- Gut erkennbare Statusanzeige: SUCHT, SIGNAL, PAUSE.
- Profilname und ggf. Modulation/Schrittweite kompakt anzeigen.
- Keine Spectrum-Kurve und kein Wasserfall als Voraussetzung.
- Bedienbarkeit und Lesbarkeit haben Vorrang vor optischen Zusatzinformationen.

---

## 4. Scanprofile

Die Profile sollen fest in der Firmware hinterlegt und mit einem Tastendruck über einen neuen Menüpunkt **SCANNING** auswählbar sein. Zusätzlich gibt es einen frei definierbaren Frequenzbereich.

| Profil | Frequenzbereich / Definition | Status |
|---|---|---|
| CB AM | 25,615–30,105 MHz | Bereich vom Nutzer bestätigt |
| CB FM | 25,615–30,105 MHz | Bereich vom Nutzer bestätigt |
| CB SSB/DSB | 25,615–30,105 MHz | Bereich vom Nutzer bestätigt; Modulationsverhalten prüfen |
| Airband LOW | vorläufig 118–125 MHz | Mit IJV-Scanlisten-Fotos abgleichen |
| Airband HIGH | vorläufig 125–137 MHz | Mit IJV-Scanlisten-Fotos abgleichen |
| Airband COMPLETE | vorläufig 118–137 MHz | Mit IJV-Scanlisten-Fotos abgleichen |
| 2-Meter erweitert | grobe Planung 140–150 MHz | Noch nicht bestätigt |
| 70-Zentimeter erweitert | grobe Planung 400–480 MHz | Noch nicht bestätigt |
| Seefunk / Marine VHF | vollständiger Marine-VHF-Bereich | Exakte Grenzen/Schritte anhand IJV-Liste festlegen |
| Manuell | Start, Ende und Schrittweite durch Nutzer | Bestandteil des Konzepts |

**Profilhinweise:**
- Die vorläufigen Airband- und Amateurfunkgrenzen sind Arbeitswerte, keine endgültig freigegebenen Spezifikationen.
- Die IJV-Scanlisten des Nutzers sind die maßgebliche Vorlage für die endgültigen Profilgrenzen und Schritte. Fotos/Angaben dazu werden später eingearbeitet.
- Airband benötigt korrekte AM-Abstimmung und eine saubere 8,33-kHz-Kanalraster-/Kanalbezeichnungsbehandlung. Kanalbezeichnungen dürfen nicht unbesehen mit tatsächlichen Mittenfrequenzen gleichgesetzt werden.
- CB AM, FM und SSB/DSB sind getrennte Profile mit demselben bestätigten Frequenzbereich und jeweils passender Empfangsart.
- Alle Breitbandprofile sind **RX-only**. Ein Scanprofil darf keine Sendefreigabe oder Änderung der TX-Bandgrenzen bewirken.
- CHIRP-Unterstützung für eigene Suchprofile ist nicht bestätigt und wird nicht vorausgesetzt.

---

## 5. Speicher- und Laufzeitbudget

Ein früherer Größenstand (älterer Build, Run #9) lag bei:
- Flash: 56.048 Bytes von 61.440 Bytes (ca. 91,2 %)
- verbleibend: ca. 5.392 Bytes
- statisches RAM: 3.140 Bytes von 16 KiB

Diese Werte sind ein historischer Anhaltspunkt, kein aktueller Build-Nachweis. Vor der Implementierung ist ein frischer, vom Nutzer ausgeführter Build-/Map-Stand erforderlich, sobald der Nutzer ihn bereitstellt.

Daraus folgt:
- Neue Engine klein und modular halten.
- Keine unnötigen großen Puffer oder dynamischen Tabellen.
- Scanprofile möglichst kompakt und konstant ablegen.
- Spectrum erst deaktivieren/entfernen, wenn der neue Scanner funktionsfähig integriert und auf dem Gerät geprüft ist.
- Eine angemessene Flash-Reserve behalten; nicht den gesamten theoretisch freien Speicher belegen.

---

## 6. Geplante Umsetzung in Etappen

### Phase 0 – Daten und Hardwareverhalten klären
- IJV-Profilfotos auswerten und Frequenzgrenzen/Schritte endgültig festlegen.
- BK4819-Verhalten bei PLL-Lock, Glitch-Messung, RSSI, Squelch und Tail-Interrupt untersuchen.
- Geeignete Spectrum-Messfunktionen isolieren, ohne bestehende Funktionen zu beschädigen.

### Phase 1 – Engine ohne Menü
- Eigenständige Breitbandscanner-Zustandsmaschine erstellen.
- Frequenzbereich und Schrittweite verarbeiten.
- AUTO, PAUSE, WEITER und SKIP intern implementieren.
- Signal-Halte- und Signalende-Logik entwickeln.
- Bestehenden normalen Scanner unangetastet lassen.

### Phase 2 – Erste Bedienoberfläche
- Große Frequenzanzeige und Statuszustände integrieren.
- Manuelle Start-/Endfrequenz und Schrittweite anbieten.
- Empfangsumschaltung und Rückkehr in den normalen Funkbetrieb prüfen.

### Phase 3 – Profile und Menü
- SCANNING-Menüpunkt integrieren.
- Bestätigte Profile einbauen.
- Vorläufige Profile erst nach Bestätigung finalisieren.
- RX-only-Schutz für alle Profile sicherstellen.

### Phase 4 – Optimierung
- NUNU-inspirierte Glitch-/RSSI-Messmethodik und bandabhängige Rauschbodenbehandlung testen.
- FAST-Vorprüfung bzw. Batch-Prüfung nur dann einsetzen, wenn die Trefferwahrscheinlichkeit ausreichend bleibt.
- Scanrate und Erkennungsqualität je Band vergleichen.
- Blacklist und Signalende-Hysterese optimieren.

### Phase 5 – Spectrum ablösen
- Erst nach erfolgreicher Geräteprüfung entscheiden, welche alten Spectrum-Menü-/UI-Funktionen deaktiviert oder entfernt werden.
- Nützliche Hardware-/Messroutinen behalten, sofern sie sauber entkoppelt und lizenzrechtlich zulässig sind.
- Speicherbilanz prüfen und Reserve erhalten.

---

## 7. Abnahmekriterien

Der neue Scanner gilt nicht allein deshalb als fertig, weil er schnell durch Frequenzen läuft. Er muss auf dem realen UV-K5 geprüft werden.

- Findet einen stabilen Träger und hält zuverlässig an.
- Erkennt auch einen Leerträger ohne Sprache.
- Läuft während eines anliegenden Signals nicht weiter.
- Setzt erst nach bestätigtem Signalende automatisch fort.
- Ein kurzer RSSI-Einbruch löst keine falsche Fortsetzung aus.
- PAUSE hält die Frequenz unbegrenzt, auch ohne Signal.
- WEITER setzt die Suche kontrolliert fort.
- SKIP überspringt die aktuelle Frequenz bis zum Ende der Sitzung.
- EXIT stellt den vorherigen Funkgerätebetrieb sauber wieder her.
- Frequenz, Modulation und Bandbreite passen zu den ausgewählten Profilen.
- Die vorhandene normale Speicher-/Frequenzsuche und CTCSS/DCS-Funktion bleiben unverändert.
- Keine unbeabsichtigte Sendefreigabe durch Breitbandprofile.
- Speicherverbrauch lässt ausreichend Reserve.
- Geschwindigkeit wird zusammen mit der Erkennungswahrscheinlichkeit bewertet, nicht isoliert.

---

## 8. Referenzen

- NUNU / Kamilsss655: https://github.com/kamilsss655/uv-k5-firmware-custom
- Armel / F4HWN Scanning: https://github.com/armel/uv-k1-k5v3-firmware-custom/wiki/Scanning
- Unser Projekt: https://github.com/music4ever2026-collab/uv-k5-egzumer-modified
- Bestehender Spectrum-Code: `app/spectrum.c`, `app/spectrum.h`
- Bestehender normaler Scanner: `app/scanner.c`, `app/scanner.h`

**Dokumentationsstand:** Konzept konsolidiert auf Basis des Entwicklungsstands `ce4cc0420657d890066fedc3141a64c3b64b2350`. Vor jeder späteren Codeänderung sind die dann aktuellen Dateien und SHAs erneut abzurufen.
