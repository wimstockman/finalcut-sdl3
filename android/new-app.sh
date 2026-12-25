#!/bin/sh
# Makes the Android files for a program that uses FINAL CUT.
#
#   cd my-program
#   /path/to/finalcut-sdl3/android/new-app.sh -n "My Program" src/*.cpp
#   sh android/build.sh
#
# Options:
#   -n name         name below the icon         (default: from the first file)
#   -i id           unique id of the app        (default: org.example.<name>)
#   -s icon.png     icon, square, 192x192 or more
#   -I folder       folder with your header files, may be repeated
#   -p permission   for example INTERNET, may be repeated
#   -o orientation  portrait or landscape       (default: turns along)
#   -f size         font size                   (default: 14)
set -eu
template=$(cd "$(dirname "$0")" && pwd)/template
finalcut=$(cd "$(dirname "$0")/.." && pwd)

die() { echo "Error: $*" >&2; exit 1; }
usage() { sed -n '2,/^set -eu/{/^#/s/^# \{0,1\}//p;}' "$0"; exit "$1"; }

name= id= icon= includes= permissions= orientation= size=14
nl='
'
while getopts n:i:s:I:p:o:f:h opt; do
  case $opt in
    n) name=$OPTARG ;;
    i) id=$OPTARG ;;
    s) icon=$OPTARG ;;
    I) [ -d "$OPTARG" ] || die "there is no folder $OPTARG"
       includes="$includes${nl}  \"$OPTARG\"" ;;
    p) case $OPTARG in *[!A-Za-z0-9_.]*|'') die "wrong permission: $OPTARG" ;; esac
       case $OPTARG in *.*) p=$OPTARG ;; *) p=android.permission.$OPTARG ;; esac
       permissions="$permissions${permissions:+$nl}  <uses-permission android:name=\"$p\"/>" ;;
    o) case $OPTARG in
         portrait) orientation=Portrait ;;
         landscape) orientation="LandscapeLeft LandscapeRight" ;;
         *) die "-o is portrait or landscape" ;;
       esac ;;
    f) size=$OPTARG
       case $size in *[!0-9]*|'') die "-f needs a number" ;; esac ;;
    h) usage 0 ;;
    *) usage 1 >&2 ;;
  esac
done
shift $((OPTIND - 1))
[ $# -gt 0 ] || usage 1 >&2
[ ! -e android ] || die "there is already a folder android here"

sources=
for f do
  [ -f "$f" ] || die "there is no file $f"
  case $f in *[\"\\\;\$]*) die "this file name is not possible: $f" ;; esac
  sources="$sources${sources:+$nl}  \"$f\""
done
grep -qE '(^|[^A-Za-z0-9_])main[[:space:]]*\(' "$@" || die "there is no main() in these files"

[ -n "$name" ] || { name=$(basename "$1"); name=${name%.*}; }
if [ -z "$id" ]; then
  id=$(printf %s "$name" | tr 'A-Z' 'a-z' | tr -cd 'a-z0-9')
  case $id in [a-z]*) ;; *) id=app$id ;; esac
  id=org.example.$id
fi
printf '%s\n' "$id" | grep -qE '^[a-zA-Z][a-zA-Z0-9_]*(\.[a-zA-Z][a-zA-Z0-9_]*)+$' \
  || die "wrong id: $id (example: org.example.myapp)"
if [ -n "$icon" ]; then
  [ "$(dd if="$icon" bs=1 skip=1 count=3 2>/dev/null)" = PNG ] || die "$icon is not a PNG file"
fi
case $name in *"$nl"*) die "the name must be one line" ;; esac
# Android wants a backslash before quotes, XML has its own signs
xml_name=$(printf %s "$name" | sed "s/['\"]/\\\\&/g; s/&/\\&amp;/g; s/</\\&lt;/g; s/>/\\&gt;/g; s/\"/\\&quot;/g")

fill()  # file: replaces the @WORDS@
{
  NAME=$xml_name ID=$id SOURCES=$sources INCLUDES=$includes PERMISSIONS=$permissions \
  ORIENTATION=$orientation FONT_SIZE=$size TARGET_SDK=34 awk '
    { line = $0; out = ""
      while ( match(line, /@[A-Z_]+@/) ) {
        out = out substr(line, 1, RSTART - 1) ENVIRON[substr(line, RSTART + 1, RLENGTH - 2)]
        line = substr(line, RSTART + RLENGTH)
      }
      out = out line
      if ( out != "" || $0 == "" ) print out }' "$template/$1" > "android/$1"
}

mkdir android
cp -R "$template/assets" "$template/java" "$template/res" android/
cp "$template/CMakeLists.txt" "$template/android_main.cpp" "$template/build.sh" android/
chmod +x android/build.sh
fill AndroidManifest.xml
fill app.cmake
[ -z "$icon" ] || cp "$icon" android/res/mipmap-xxxhdpi/ic_launcher.png
printf '%s\n' "$finalcut" > android/finalcut.path
printf 'build/\nfinalcut.path\n*.keystore\n' > android/.gitignore

echo "Made the folder android for \"$name\" ($id)"
echo "  app.cmake             source files, font size, orientation"
echo "  AndroidManifest.xml   name, version, permissions"
echo "  data/                 make this folder for files that your program reads"
case $id in org.example.*) echo "Choose your own id with -i before you give the app to others" ;; esac
echo "Now run: sh android/build.sh"
