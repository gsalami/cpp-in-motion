set -euo pipefail
cd "$(dirname "$0")"
clang++ -O3 -ffast-math -std=c++20 film.cpp $(pkg-config --cflags --libs cairo) -o film
if [ "$#" -gt 0 ]; then
for t in "$@"; do ./film "$t" | ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -i - -frames:v 1 -vf scale=640:-1 "$t.png"; done
else
if [[ -f voice.mp3 ]]; then audio=(-i voice.mp3); else audio=(-f lavfi -i anullsrc=r=48000:cl=stereo); fi
./film | ffmpeg -loglevel error -y -f rawvideo -pix_fmt bgra -s 1920x1080 -r 60 -i - "${audio[@]}" -f f32le -ar 48000 -ac 2 -i score90.raw -filter_complex '[1:a]adelay=400:all=1,apad,volume=1.2[v];[v][2:a]amix=inputs=2:duration=shortest:normalize=0,alimiter=limit=0.93:latency=1[a]' -map 0:v -map '[a]' -vf 'scale=out_color_matrix=bt709,format=yuv420p' -colorspace bt709 -color_primaries bt709 -color_trc bt709 -c:v libx264 -crf 16 -preset veryfast -threads 6 -c:a aac -b:a 256k -movflags +faststart Cpp-Katze-60fps.mp4
fi
