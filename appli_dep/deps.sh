set -e
export PATH=/c/msys64/mingw64/bin:/c/msys64/usr/bin:$PATH
D="$PWD"; O="$(cygpath -u -F 40)/appli_lib"; W="$(cygpath -m "$O")"; mkdir -p $O/lib $O/include $O/src
# chemins sans espace pour cmake et configure
get() { [ -f $O/src/$2 ] || curl -sL -o $O/src/$2 "$1"; }
get https://github.com/libsndfile/libsamplerate/releases/download/0.1.9/libsamplerate-0.1.9.tar.gz sr.tgz
get https://github.com/facebook/zstd/releases/download/v1.5.6/zstd-1.5.6.tar.gz zstd.tgz
get https://github.com/libarchive/libarchive/releases/download/v3.7.7/libarchive-3.7.7.tar.gz la.tgz
echo "0a7eb168e2f21353fb6d84da152e4512126f7dc48ccb0be80578c565413444c1 $O/src/sr.tgz" | sha256sum -c
cd $O/src; for f in sr zstd la; do tar xzf $f.tgz --exclude="*/tests/*" --exclude="*/test/*" || true; done
cp -r "$D/glew-2.2.0" "$D/jansson-2.12" . ; for x in glfw rtaudio rtmidi speexdsp nanovg nanosvg oui-blendish osdialog pffft fuzzysearchdatabase filesystem tinyexpr simde; do [ -d $x ] || cp -r "$D/Rack/dep/$x" .; done
CM="cmake -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 -DCMAKE_INSTALL_PREFIX=$W -DCMAKE_C_FLAGS=-march=x86-64-v3 -DCMAKE_CXX_FLAGS=-march=x86-64-v3 -DBUILD_SHARED_LIBS=OFF"
b() { local s=$1; shift; $CM -S $s -B bld_$(echo $s | tr / _) "$@" >/dev/null; cmake --build bld_$(echo $s | tr / _) -j3 >/dev/null; cmake --install bld_$(echo $s | tr / _) >/dev/null; echo "fait $s"; }
b glew-2.2.0/build/cmake
b jansson-2.12 -DJANSSON_BUILD_DOCS=OFF -DJANSSON_WITHOUT_TESTS=ON
b glfw -DGLFW_BUILD_EXAMPLES=OFF -DGLFW_BUILD_TESTS=OFF -DGLFW_BUILD_DOCS=OFF
b zstd-1.5.6/build/cmake -DZSTD_BUILD_PROGRAMS=OFF -DZSTD_BUILD_SHARED=OFF
b libarchive-3.7.7 -DENABLE_ACL=OFF -DENABLE_BZip2=OFF -DENABLE_CAT=OFF -DENABLE_CNG=OFF -DENABLE_CPIO=OFF -DENABLE_EXPAT=OFF -DENABLE_ICONV=OFF -DENABLE_LIBB2=OFF -DENABLE_LIBXML2=OFF -DENABLE_LZ4=OFF -DENABLE_LZMA=OFF -DENABLE_LZO=OFF -DENABLE_OPENSSL=OFF -DENABLE_TAR=OFF -DENABLE_TEST=OFF -DENABLE_UNZIP=OFF -DENABLE_WERROR=OFF -DENABLE_ZLIB=OFF -DENABLE_ZSTD=ON -DZSTD_INCLUDE_DIR=$W/include -DZSTD_LIBRARY=$W/lib/libzstd.a
CXXFLAGS="-DUNICODE -D_UNICODE" b rtaudio -DRTAUDIO_API_DS=ON -DRTAUDIO_API_WASAPI=ON -DRTAUDIO_API_ASIO=ON -DRTAUDIO_BUILD_TESTING=OFF -DCMAKE_CXX_FLAGS="-march=x86-64-v3 -DUNICODE -D_UNICODE"
gcc -O2 -march=x86-64-v3 -c libsamplerate-0.1.9/src/src_*.c libsamplerate-0.1.9/src/samplerate.c -Ilibsamplerate-0.1.9/Win32 -Ilibsamplerate-0.1.9/src 2>/dev/null || echo "samplerate a revoir"
gcc -O2 -march=x86-64-v3 -DFLOATING_POINT -DUSE_SMALLFT -DEXPORT= -c speexdsp/libspeexdsp/resample.c -Ispeexdsp/include 2>&1 | tail -2 || echo "speex a revoir"
g++ -O2 -march=x86-64-v3 -D__WINDOWS_MM__ -c rtmidi/RtMidi.cpp && ar rcs $O/lib/librtmidi.a RtMidi.o; echo fait rtmidi
[ -f src_sinc.o ] && ar rcs $O/lib/libsamplerate.a src_*.o samplerate.o; [ -f resample.o ] && ar rcs $O/lib/libspeexdsp.a resample.o
I=$O/include; cp nanovg/src/*.h nanovg/example/stb_image_write.h nanosvg/src/*.h oui-blendish/*.h osdialog/*.h pffft/*.h fuzzysearchdatabase/src/*.hpp tinyexpr/*.h libsamplerate-0.1.9/src/samplerate.h rtmidi/*.h $I/ ; cp -r filesystem/include/ghc $I/; cp -r speexdsp/include/speex $I/; cp -r simde/simde $I/
ls $O/lib
