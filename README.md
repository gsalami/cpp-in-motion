# C++ in Bewegung

![Momentaufnahme des Schwarms](schwarm.jpg)

Ein Lichtpunkt bewegt sich mit 2 m/s nach rechts. Bei 25 Bildern pro Sekunde legt er pro Bild 8 cm zurück. Für die 12 000 Punkte im Schwarm ändert sich die Geschwindigkeit mit der Zeit. Die Rechnung bleibt gleich.

```cpp
position += velocity * dt;
```

## Film rendern

Auf macOS mit den Xcode Command Line Tools und Homebrew im Projektordner ausführen.

```sh
brew install cairo pkg-config ffmpeg
bash build.sh
```

Der Export heisst `Cpp.mp4` und dauert 84 Sekunden bei 1920 × 1080 Pixeln und 25 Bildern pro Sekunde. Ohne Sprachdatei läuft nur die in C++ erzeugte Musik. Für eine eigene Vertonung vor dem Rendern eine `voice.mp3` neben das Skript legen. Der [Sprechertext](text.txt) beginnt nach 400 ms. Die deutsche Originalstimme stammt von ElevenLabs und ist im Repository nicht enthalten.

Einzelne Bilder lassen sich schneller prüfen. Die Zahlen geben die Zeit in Sekunden an.

```sh
bash build.sh 12 31 60 79
```

## Im Quellcode

- [film.cpp](film.cpp) erzeugt die Bildfolge und den Stereo-Soundtrack. Cairo zeichnet die Schrift und Linien. Der Renderer berechnet die Lichtpunkte direkt im Pixelpuffer.
- `path` legt die Flugbahnen fest. `timeline` ordnet den Sprechpausen die Szenenwechsel zu. Für eine andere Aufnahme lassen sich die Sekundenwerte im Array `times` anpassen.
- `frame` berechnet die Geschwindigkeit aus zwei aufeinanderfolgenden Positionen der vorgegebenen Bahn. So können sechs Bilder gleichzeitig entstehen. Die Speicheransicht illustriert das Prinzip eines Cache-Zugriffs. Sie zeigt keine Messdaten.
- `score` synthetisiert Bass, Melodie und Geräusche mit Sinusschwingungen und gefiltertem Rauschen.
- [build.sh](build.sh) kompiliert den Renderer und ruft FFmpeg für Tonmischung und MP4-Kodierung auf. Die Schriften Helvetica Neue und Menlo beeinflussen die Form der Buchstaben.
