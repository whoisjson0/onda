#!/bin/sh
# still_paper.sh VIDEO OUT.gif: the paper of a film trembles a little in every picture, and a GIF would have to keep all
# of it. Here only two places go on, where the number stands and where the balloon rises; all else stays as it was in the
# first picture, where nothing but the paper moves. The boxes are width, height, x, y in the 960x540 video.
number=225:170:450:210; balloon=158:512:676:0
ffmpeg -v error -y -i "$1" -filter_complex "[0]fps=12,trim=end_frame=96,setpts=N/12/TB,split=3[a][b][c];\
[a]trim=end_frame=1,loop=95:1,setpts=N/12/TB[still];[b]crop=$number[number];[c]crop=$balloon[balloon];\
[still][number]overlay=${number#*:*:}[one];[one][balloon]overlay=${balloon#*:*:},split[x][y];\
[x]palettegen=max_colors=128:stats_mode=full[p];[y][p]paletteuse=dither=none:diff_mode=rectangle" -loop 0 "$2" < /dev/null
