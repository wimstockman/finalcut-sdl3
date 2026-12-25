# Settings of the app. Paths start at the folder above this one.

set(APP_SOURCES
@SOURCES@)

set(APP_INCLUDES@INCLUDES@)      # Folders with your own header files
set(APP_DEFINES)       # For example: WITH_SOUND=1
set(APP_LIBRARIES)     # Libraries of Android itself, for example: OpenSLES
set(APP_AUDIO OFF)     # ON for the sound of SDL; needs the official NDK
set(APP_CXX_STANDARD 14)

set(APP_FONT_SIZE @FONT_SIZE@)
set(APP_ORIENTATION "@ORIENTATION@")  # Portrait, LandscapeLeft or empty (turns along)
