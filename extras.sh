set -euo pipefail
cd "$(dirname "$0")"
clang++ -O3 -ffast-math -std=c++20 film.cpp $(pkg-config --cflags --libs cairo) -o film
encode(){
./film "$1" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r "$2" -i - -vf 'scale=out_color_matrix=bt709,format=yuv420p' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -crf 16 -preset veryfast -threads 6 -movflags +faststart "$3"
}
encode tail 60 cat.mp4
encode clip 120 Cpp-120fps.mp4
