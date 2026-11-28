if(WIN32)
  set(BMS_FFMPEG_PLATFORM windows)
elseif(APPLE)
  set(BMS_FFMPEG_PLATFORM macos)
else()
  set(BMS_FFMPEG_PLATFORM linux)
endif()

set(BMS_FFMPEG_DIR ${ffmpeg_SOURCE_DIR})
set(BMS_FFMPEG_INCLUDE ${CMAKE_CURRENT_BINARY_DIR}/include)

foreach(library libavutil libavcodec libavformat libswresample)
  file(COPY ${BMS_FFMPEG_DIR}/${library} DESTINATION ${BMS_FFMPEG_INCLUDE} FILES_MATCHING PATTERN "*.h")
endforeach()

set(BMS_FFMPEG_SOURCES
  libavcodec/aac/aacdec.c
  libavcodec/aac/aacdec_ac.c
  libavcodec/aac/aacdec_float.c
  libavcodec/aac/aacdec_lpd.c
  libavcodec/aac/aacdec_tab.c
  libavcodec/aac/aacdec_usac.c
  libavcodec/aac/aacdec_usac_mps212.c
  libavcodec/aac_ac3_parser.c
  libavcodec/aac_parser.c
  libavcodec/aacps_common.c
  libavcodec/aacps_float.c
  libavcodec/aacpsdsp_float.c
  libavcodec/aacsbr.c
  libavcodec/aactab.c
  libavcodec/ac3_channel_layout_tab.c
  libavcodec/ac3_parser.c
  libavcodec/adts_header.c
  libavcodec/adts_parser.c
  libavcodec/allcodecs.c
  libavcodec/aom_film_grain.c
  libavcodec/atsc_a53.c
  libavcodec/avcodec.c
  libavcodec/avdct.c
  libavcodec/bitstream.c
  libavcodec/bitstream_filters.c
  libavcodec/bitstreamfilter.c
  libavcodec/bsf.c
  libavcodec/bsf/packetsync.c
  libavcodec/bsf/sink.c
  libavcodec/bsf/source.c
  libavcodec/bsfgraph.c
  libavcodec/bswapdsp.c
  libavcodec/cabac.c
  libavcodec/cbrt_data.c
  libavcodec/cbrt_tablegen_common.c
  libavcodec/codec_desc.c
  libavcodec/codec_par.c
  libavcodec/d3d11va.c
  libavcodec/dct32_fixed.c
  libavcodec/dct32_float.c
  libavcodec/decode.c
  libavcodec/dirac.c
  libavcodec/dovi_rpu.c
  libavcodec/dovi_rpudec.c
  libavcodec/dv_profile.c
  libavcodec/dynamic_hdr_vivid.c
  libavcodec/encode.c
  libavcodec/error_resilience.c
  libavcodec/exif.c
  libavcodec/faandct.c
  libavcodec/faanidct.c
  libavcodec/fdctdsp.c
  libavcodec/flac.c
  libavcodec/flac_parser.c
  libavcodec/flacdata.c
  libavcodec/flacdec.c
  libavcodec/flacdsp.c
  libavcodec/get_buffer.c
  libavcodec/golomb.c
  libavcodec/h2645_parse.c
  libavcodec/h2645_sei.c
  libavcodec/h2645_vui.c
  libavcodec/h2645data.c
  libavcodec/h264_cabac.c
  libavcodec/h264_cavlc.c
  libavcodec/h264_direct.c
  libavcodec/h264_loopfilter.c
  libavcodec/h264_mb.c
  libavcodec/h264_parse.c
  libavcodec/h264_parser.c
  libavcodec/h264_picture.c
  libavcodec/h264_ps.c
  libavcodec/h264_refs.c
  libavcodec/h264_sei.c
  libavcodec/h264_slice.c
  libavcodec/h264chroma.c
  libavcodec/h264data.c
  libavcodec/h264dec.c
  libavcodec/h264dsp.c
  libavcodec/h264idct.c
  libavcodec/h264pred.c
  libavcodec/h264qpel.c
  libavcodec/h274.c
  libavcodec/idctdsp.c
  libavcodec/imgconvert.c
  libavcodec/itut35.c
  libavcodec/jfdctfst.c
  libavcodec/jfdctint.c
  libavcodec/jni.c
  libavcodec/jrevdct.c
  libavcodec/kbdwin.c
  libavcodec/lcevctab.c
  libavcodec/mathtables.c
  libavcodec/me_cmp.c
  libavcodec/mediacodec.c
  libavcodec/mpeg12framerate.c
  libavcodec/mpeg4audio.c
  libavcodec/mpeg4audio_sample_rates.c
  libavcodec/mpegaudio.c
  libavcodec/mpegaudio_parser.c
  libavcodec/mpegaudiodata.c
  libavcodec/mpegaudiodec_common.c
  libavcodec/mpegaudiodec_float.c
  libavcodec/mpegaudiodecheader.c
  libavcodec/mpegaudiodsp.c
  libavcodec/mpegaudiodsp_data.c
  libavcodec/mpegaudiodsp_fixed.c
  libavcodec/mpegaudiodsp_float.c
  libavcodec/mpegaudiotabs.c
  libavcodec/options.c
  libavcodec/packet.c
  libavcodec/parser.c
  libavcodec/parsers.c
  libavcodec/profiles.c
  libavcodec/pthread.c
  libavcodec/pthread_frame.c
  libavcodec/pthread_slice.c
  libavcodec/qsv_api.c
  libavcodec/raw.c
  libavcodec/sbrdsp.c
  libavcodec/simple_idct.c
  libavcodec/sinewin.c
  libavcodec/startcode.c
  libavcodec/threadprogress.c
  libavcodec/tiff_common.c
  libavcodec/to_upper4.c
  libavcodec/utils.c
  libavcodec/version.c
  libavcodec/videodsp.c
  libavcodec/vlc.c
  libavcodec/vorbis_parser.c
  libavcodec/xiph.c
  libavformat/allformats.c
  libavformat/av1.c
  libavformat/avformat.c
  libavformat/avio.c
  libavformat/aviobuf.c
  libavformat/avlanguage.c
  libavformat/codecstring.c
  libavformat/demux.c
  libavformat/demux_utils.c
  libavformat/dovi_isom.c
  libavformat/dump.c
  libavformat/dv.c
  libavformat/dvdclut.c
  libavformat/flac_picture.c
  libavformat/flacdec.c
  libavformat/format.c
  libavformat/iamf.c
  libavformat/iamf_parse.c
  libavformat/iamf_reader.c
  libavformat/id3v1.c
  libavformat/id3v2.c
  libavformat/isom.c
  libavformat/isom_tags.c
  libavformat/lcevc.c
  libavformat/metadata.c
  libavformat/mov.c
  libavformat/mov_chan.c
  libavformat/mov_esds.c
  libavformat/mp3dec.c
  libavformat/mux.c
  libavformat/mux_utils.c
  libavformat/nal.c
  libavformat/oggparsevorbis.c
  libavformat/options.c
  libavformat/os_support.c
  libavformat/packet_list.c
  libavformat/protocols.c
  libavformat/qtpalette.c
  libavformat/rawdec.c
  libavformat/replaygain.c
  libavformat/riff.c
  libavformat/riffdec.c
  libavformat/sdp.c
  libavformat/seek.c
  libavformat/url.c
  libavformat/urldecode.c
  libavformat/utils.c
  libavformat/version.c
  libavformat/vorbiscomment.c
  libavformat/vpcc.c
  libavutil/adler32.c
  libavutil/aes.c
  libavutil/aes_ctr.c
  libavutil/ambient_viewing_environment.c
  libavutil/audio_fifo.c
  libavutil/avsscanf.c
  libavutil/avstring.c
  libavutil/base64.c
  libavutil/blowfish.c
  libavutil/bprint.c
  libavutil/buffer.c
  libavutil/camellia.c
  libavutil/cast5.c
  libavutil/channel_layout.c
  libavutil/container_fifo.c
  libavutil/cpu.c
  libavutil/crc.c
  libavutil/csp.c
  libavutil/des.c
  libavutil/detection_bbox.c
  libavutil/dict.c
  libavutil/display.c
  libavutil/dovi_meta.c
  libavutil/downmix_info.c
  libavutil/encryption_info.c
  libavutil/error.c
  libavutil/eval.c
  libavutil/executor.c
  libavutil/fifo.c
  libavutil/file.c
  libavutil/file_open.c
  libavutil/film_grain_params.c
  libavutil/fixed_dsp.c
  libavutil/float_dsp.c
  libavutil/float_scalarproduct.c
  libavutil/frame.c
  libavutil/gain_map.c
  libavutil/hash.c
  libavutil/hdr_dynamic_metadata.c
  libavutil/hdr_dynamic_vivid_metadata.c
  libavutil/hmac.c
  libavutil/hwcontext.c
  libavutil/hwcontext_stub.c
  libavutil/iamf.c
  libavutil/imgutils.c
  libavutil/integer.c
  libavutil/intmath.c
  libavutil/lfg.c
  libavutil/lls.c
  libavutil/log.c
  libavutil/log2_tab.c
  libavutil/lzo.c
  libavutil/mastering_display_metadata.c
  libavutil/mathematics.c
  libavutil/md5.c
  libavutil/mem.c
  libavutil/murmur3.c
  libavutil/opt.c
  libavutil/parseutils.c
  libavutil/pixdesc.c
  libavutil/pixelutils.c
  libavutil/random_seed.c
  libavutil/rational.c
  libavutil/raw_color_params.c
  libavutil/rc4.c
  libavutil/refstruct.c
  libavutil/reverse.c
  libavutil/ripemd.c
  libavutil/samplefmt.c
  libavutil/sha.c
  libavutil/sha512.c
  libavutil/side_data.c
  libavutil/slicethread.c
  libavutil/spherical.c
  libavutil/stereo3d.c
  libavutil/tdrdi.c
  libavutil/tea.c
  libavutil/threadmessage.c
  libavutil/time.c
  libavutil/timecode.c
  libavutil/timecode_internal.c
  libavutil/timestamp.c
  libavutil/tree.c
  libavutil/twofish.c
  libavutil/tx.c
  libavutil/tx_double.c
  libavutil/tx_float.c
  libavutil/tx_int32.c
  libavutil/utils.c
  libavutil/uuid.c
  libavutil/version.c
  libavutil/video_enc_params.c
  libavutil/video_hint.c
  libavutil/xga_font_data.c
  libavutil/xtea.c
  libswresample/audioconvert.c
  libswresample/dither.c
  libswresample/dsd2pcm.c
  libswresample/options.c
  libswresample/rematrix.c
  libswresample/resample.c
  libswresample/resample_dsp.c
  libswresample/swresample.c
  libswresample/swresample_frame.c
  libswresample/version.c)
list(TRANSFORM BMS_FFMPEG_SOURCES PREPEND ${BMS_FFMPEG_DIR}/)

if(MSVC)
  get_directory_property(BMS_FFMPEG_OPTIONS COMPILE_OPTIONS)
  list(FILTER BMS_FFMPEG_OPTIONS EXCLUDE REGEX "^/(W[0-4]|permissive-|Zc:__cplusplus)$")
  set_directory_properties(PROPERTIES COMPILE_OPTIONS "${BMS_FFMPEG_OPTIONS}")
  string(REGEX REPLACE "/W[0-4]" "" CMAKE_C_FLAGS "${CMAKE_C_FLAGS}")
  foreach(config DEBUG RELEASE MINSIZEREL RELWITHDEBINFO)
    set(CMAKE_C_FLAGS_${config} "/O2 /Ob2 /Gy /Gw /DNDEBUG")
    set(CMAKE_STATIC_LINKER_FLAGS_${config} "")
  endforeach()
endif()

add_library(ffmpeg STATIC ${BMS_FFMPEG_SOURCES})
target_include_directories(ffmpeg
  PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/common ${BMS_FFMPEG_INCLUDE}
  PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/${BMS_FFMPEG_PLATFORM} ${BMS_FFMPEG_DIR} ${BMS_FFMPEG_DIR}/compat/stdbit)
target_compile_definitions(ffmpeg PRIVATE HAVE_AV_CONFIG_H _ISOC11_SOURCE _FILE_OFFSET_BITS=64 _LARGEFILE_SOURCE)

if(MSVC)
  target_include_directories(ffmpeg PRIVATE ${BMS_FFMPEG_DIR}/compat/atomics ${BMS_FFMPEG_DIR}/compat/atomics/win32)
  target_compile_definitions(ffmpeg PRIVATE WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES _CRT_SECURE_NO_WARNINGS
                                            _CRT_NONSTDC_NO_WARNINGS)
  target_compile_options(ffmpeg PRIVATE /std:c17 /utf-8 /W0)
  target_link_libraries(ffmpeg PUBLIC user32 bcrypt ole32)
else()
  target_compile_definitions(ffmpeg PRIVATE PIC)
  if(APPLE)
    target_include_directories(ffmpeg PRIVATE ${BMS_FFMPEG_DIR}/compat/dispatch_semaphore)
    target_compile_options(ffmpeg PRIVATE -fno-common)
  else()
    target_compile_definitions(ffmpeg PRIVATE _POSIX_C_SOURCE=200112 _XOPEN_SOURCE=600)
  endif()
  target_compile_options(ffmpeg PRIVATE -std=c17 -w -O3 -fno-math-errno -fno-signed-zeros -fomit-frame-pointer)
  find_package(Threads REQUIRED)
  target_link_libraries(ffmpeg PUBLIC Threads::Threads m)
endif()
