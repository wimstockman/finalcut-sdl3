// Prepares Android for a FINAL CUT program and then calls its main().
// The program itself needs no changes.

#include <SDL3/SDL.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdlib>
#include <sstream>
#include <string>

// main() of the program. It is called SDL_main if the program includes
// <SDL3/SDL_main.h>. The other name keeps the compiler happy: C++ does not
// allow a call of main().
extern "C" int SDL_main (int, char*[]) __attribute__((weak));
extern "C" int program_main (int, char*[]) __asm__("main") __attribute__((weak));

namespace
{

//----------------------------------------------------------------------
auto readAsset (const std::string& name) -> std::string
{
  std::size_t size{0};
  void* data = SDL_LoadFile(name.c_str(), &size);

  if ( ! data )
    return {};

  std::string content (static_cast<const char*>(data), size);
  SDL_free (data);
  return content;
}

//----------------------------------------------------------------------
auto unpack (const std::string& asset, const std::string& target) -> bool
{
  const auto content = readAsset(asset);

  if ( SDL_SaveFile(target.c_str(), content.data(), content.size()) )
    return true;

  SDL_Log ("Cannot write %s: %s", target.c_str(), SDL_GetError());
  return false;
}

//----------------------------------------------------------------------
void unpackData (const std::string& home)
{
  // The files of android/data; a file that already exists is kept, because
  // the program or the user may have changed it
  std::istringstream list{readAsset("data.txt")};
  std::string name{};

  while ( std::getline(list, name) )
  {
    for (auto pos = name.find('/'); pos != std::string::npos; pos = name.find('/', pos + 1))
      ::mkdir ((home + "/" + name.substr(0, pos)).c_str(), 0700);

    const auto target = home + "/" + name;

    if ( ! name.empty() && ::access(target.c_str(), F_OK) != 0 )
      unpack ("data/" + name, target);
  }
}

}  // namespace

//----------------------------------------------------------------------
extern "C" __attribute__((visibility("default")))
int finalcut_android_main (int argc, char* argv[])
{
  const char* dir = SDL_GetAndroidInternalStoragePath();

  if ( ! dir )
  {
    SDL_Log ("No storage for the app: %s", SDL_GetError());
    return EXIT_FAILURE;
  }

  const std::string home{dir};

  // FINAL CUT opens fonts as normal files: copy them out of the APK
  const auto font = home + "/.font.ttf";
  const auto font_bold = home + "/.font-bold.ttf";
  unpack ("DejaVuSansMono.ttf", font);
  unpack ("DejaVuSansMono-Bold.ttf", font_bold);
  unpackData (home);

  if ( ::chdir(home.c_str()) != 0 )
    SDL_Log ("Cannot open %s", home.c_str());

  if ( *APP_ORIENTATION )
    SDL_SetHint (SDL_HINT_ORIENTATIONS, APP_ORIENTATION);

  SDL_SetHint (SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");  // Works as Escape
  setenv ("FINALCUT_BACKEND", "sdl3", 1);
  setenv ("FINALCUT_SDL_FONT", font.c_str(), 1);
  setenv ("FINALCUT_SDL_FONT_BOLD", font_bold.c_str(), 1);
  setenv ("FINALCUT_SDL_FONT_SIZE", APP_FONT_SIZE, 1);
  setenv ("HOME", home.c_str(), 1);
  setenv ("TERM", "xterm-256color", 1);
  setenv ("LC_ALL", "C.UTF-8", 1);  // For the width of Unicode characters

  return SDL_main ? SDL_main(argc, argv) : program_main(argc, argv);
}
