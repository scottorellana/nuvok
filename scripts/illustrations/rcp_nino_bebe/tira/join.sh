#!/bin/sh
# tap marks on panel 1, then the strip, the JPG and the phone-size preview
cd "$(dirname "$0")"
convert p1.png -resize 400% -fill none -stroke '#4a2114' -strokewidth 22 -draw "stroke-linecap round ellipse 760,3246 104,104 142,226" -draw "stroke-linecap round ellipse 760,3246 172,172 147,221" -draw "stroke-linecap round ellipse 760,3246 240,240 151,217" -resize 25% p1t.png
convert -size 1544x1024 xc:'#DDD8CB' p1t.png -geometry +0+0 -composite p2.png -geometry +516+0 -composite p3.png -geometry +1032+0 -composite strip.png
convert strip.png -strip -colorspace sRGB -sampling-factor 4:4:4 -quality 91 rcp_nino_bebe.jpg
convert rcp_nino_bebe.jpg -resize 344x thumb.png
