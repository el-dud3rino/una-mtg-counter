# Promo video

The Mana Life hype video (1920x1080 and 1080x1920, 46 s, 30 fps). It uses the
same pipeline as Stroller Run's: the screens are Real-ESRGAN 4x upscales of the
simulator, set in the black UNA Watch render from the SDK Figma kit
(una-sdk/Docs/Templates/Figma-UI-Kit). Never show raw 240x240 shots: the anime 6B
model keeps text and edges clean, nearest-neighbour looks blocky, and Lanczos looks soft.

The edit, captions and beat flashes follow the first version of the video, so
the cuts still land on its music. That version's audio track is reused as is.

    docker build -t una-video Tools/video
    docker build -t una-video-esr -f Tools/video/Dockerfile.esr Tools/video

    # 1. the screen footage: a screenshot every 100 ms
    Tools/run-sim.sh Tests/sim/video-duel.txt sim-out/vid-duel
    Tools/run-sim.sh Tests/sim/video-four.txt sim-out/vid-four

    # 2. upscale each distinct picture once, named by its md5
    cd sim-out && md5sum vid-duel/*.png vid-four/*.png | sed 's/ \*/  /' > vid-md5.txt
    mkdir -p vid-uniq && sort vid-md5.txt | uniq -w32 | while read h f; do cp "$f" vid-uniq/$h.png; done
    docker run --rm -v "$PWD:/i" -v "$PWD/../Tools/video:/t" una-video-esr \
        sh -c "python /t/upscale.py /models/anime6b.pth /i/vid-uniq/*.png -o /i/vid-uniq/4x"

    # 3. render (Github/ mounted at /g; old.mp4 = the first version, for its audio)
    docker run --rm -v "C:/Users/<you>/Github:/g" -w /g/una-mtg-counter/Tools/video una-video sh -c \
      "python render.py land | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - \
         -i /g/una-mtg-counter/sim-out/video/old.mp4 -map 0:v -map 1:a -c:v libx264 -crf 18 \
         -pix_fmt yuv420p -c:a copy -shortest -movflags +faststart out.mp4"
    # vert: 1080x1920.  Preview frames: python render.py land 9.4 26 38.6 (PNGs in /s/preview)

`screens.txt` says which sim frame the watch shows on each video frame, and which
buttons are down (they glow). `match_old.py` made it by matching every frame of the
first video against the sim frames, and `timeline.py` cleaned that up:

    python timeline.py match.txt sim-out > screens.txt

Re-running the sim scripts gives the same frames, so `screens.txt` stays valid.
If you change a script, re-cut the timeline by hand or re-run the match.

## Store screenshots

`Resources/screenshots/*.png` are the 4x screens (960x960); `framed/` has them in
the watch render (1200x1200). Both stay under the store's 1 MB limit.

    for s in picker play four commander; do Tools/run-sim.sh Tests/sim/$s.txt sim-out/store/$s; done
    # copy the chosen shots to sim-out/store/raw, then upscale as in step 2 (-o /i/4x), and:
    docker run --rm -v "C:/Users/<you>/Github:/g" una-video python \
        /g/una-mtg-counter/Tools/video/store_shots.py /g/una-mtg-counter/sim-out/store/4x /g/una-mtg-counter/sim-out/store/framed
