#!/bin/sh
set -e
src="$1"
platform="$2"
shift 2
here="$(cd "$(dirname "$0")" && pwd)"
flags="$(tr '\n' ' ' < "$here/flags.txt" | sed 's/ *$//')"
cd "$src"
./configure $flags "$@"
mkdir -p "$here/$platform" "$here/common/libavutil" "$here/common/libavcodec" "$here/common/libavformat"
sed "s|^#define FFMPEG_CONFIGURATION .*|#define FFMPEG_CONFIGURATION \"$flags\"|" config.h > "$here/$platform/config.h"
if [ "$platform" = linux ]; then
  sed -i 's/^#define HAVE_SYSCTL 1$/#define HAVE_SYSCTL 0/' "$here/$platform/config.h"
fi
cp config_components.h "$here/common/"
cp libavutil/avconfig.h "$here/common/libavutil/"
cp libavcodec/codec_list.c libavcodec/parser_list.c libavcodec/bsf_list.c "$here/common/libavcodec/"
cp libavformat/demuxer_list.c libavformat/muxer_list.c libavformat/protocol_list.c "$here/common/libavformat/"
