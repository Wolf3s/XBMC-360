# Xodi source backport for Xbox 360

## Scope and baselines

- The baseline is the existing VS2010 Xbox 360 solution at XBMC-360 commit `62b94b90ad448d554847cb74ee7169186b9e259b`.
- The application comes from the Xodi working tree at `36ac65512267d38a93f7d17bc08a909d9094ba4b`. Its existing local change in `filesystem/PluginDirectory.cpp` and six generated Python binding translation units are included as found. The six intermediate SWIG XML files are omitted.
- Paths in the change inventory are relative to `xbmc360/`. The comparison uses the source tree on disk, matches names case-insensitively for the Windows project, and compares file bytes. **1,737 files match Xodi byte for byte.** The following inventory accounts for all 114 patched Xodi files. The retained player trees and the stub loader are accounted for separately.
- The 360 build defines `TARGET_X360`, `_XBOX` and `WORDS_BIGENDIAN`. Shared Xbox code still sees `_XBOX`. The application keeps Original Xbox branches in place. The excluded loader and replacement playback directories are platform-specific source selections. Building the Original Xbox variant still requires its own project and corresponding source directories.

## Build and dependency selection

- `xbmc360.sln` keeps the original project reference. `xbmc360/xbmc360.vcxproj` and its filters list the source tree, with 939 active translation units. All seven configurations use the platform definitions, static library paths, Boost headers and RTTI. C inputs compile as C. Files sharing a basename have distinct object paths. The project retains the XEX configuration and uses the existing XDK libraries.
- `Build.bat` omits MilkDrop. For libsmb2 and SQLite it selects `xbmc360/xbox/Microsoft.Cpp.Xbox 360.user.props` through the existing UserRootDir import. The target removes the obsolete XBLibSmb2 and SQLite C++ wrapper inputs before compilation. They depend on the previous application headers. Xodi provides its own wrappers for both C APIs. Use the batch entry point for these library builds.
- `libraries/boost/` is a copy of Xodi's `lib/boost/` including the version file. All 10,484 copied files matched the source byte for byte. The application uses Boost smart pointers. Existing library sources and projects are unchanged.
- `contrib/jsoncpp`, `contrib/tinyxml` and `contrib/fribidi` use Xodi library sources because the original application dependencies are unavailable as 360 libraries. `contrib/taglib` follows Xodi's TagLib Xbox project source list, with public headers at its include root and UTF-8 headers in `contrib/utf8-cpp`. These compile into the application to supply the parser, text and music metadata APIs. The existing Xodi `contrib/kissfft` source is retained.
- `contrib/pcre` supplies the static regular expression code. The local Xodi checkout only has the old Xbox PCRE binaries and headers. The matching PCRE 7.4 C sources came from `lib/libpcre/src` in Xodi commit `581d48e22ed4756a215f5b608a2278aeb9196a6f`, using the generic config and public headers and the distributed character tables. The project enables UTF-8 and Unicode properties.
- `svn_rev.h` uses the Xodi template, the imported revision, a local 0.0.0 version and the compiler build date. `utils/StdString.h`, `utils/stdafx.h` and `guilib/GraphicContext.h` provide includes and service access for the retained 360 code. `utils/minilzo.cpp` and `utils/minilzo.h` retain the 360 texture decompressor.
- Xodi's `cores/DllLoader` is excluded. `cores/DllLoader/LibraryLoader.h` only supplies a failed export lookup. All 12 files under `cores/DllLoader/exports` came unchanged from XBMC-360's `xbox/socket_emu`. The original socket header path forwards to the moved header for libsmb2. No external screensaver or visualisation implementation is linked.

## Changes to Xodi

### Startup and console hardware

Start and stop the static FFmpeg threading and XAudio2 services, propagate player-open failure and omit x86 library pragmas and DLL environment setup. Original Xbox fan, LCD, idle thread, optical polling, memory unit, disk spin-down, karaoke and XBE services have no equivalent in the retained port. Their callbacks, settings fillers and commands stay inactive on the 360.

`application/Application.cpp`, `application/ApplicationXbox.cpp`, `application/ApplicationXbox.h`, `interfaces/builtins/Builtins.cpp`, `settings/Settings.cpp`

### Settings and home directory

Use writable Q for home, logs and userdata, with a cache directory below it. Select no music visualisation and the built-in dim screensaver when loading settings. Include Boost.Bind relative to the supplied Boost root.

`settings/DisplaySettings.cpp`, `settings/SettingsComponent.cpp`

### SDK and compiler headers

Use the 360 XDK headers, native timers, VS2010 nullptr and common guards for platform types. Avoid Original Xbox keyboard, voice and XBApp dependencies.

`platform/xbox/PlatformDefs.h`, `platform/xbox/Undocumented.h`, `platform/xbox/custom_launch_params.h`, `platform/xbox/stdafx.h`, `system.h`

### PowerPC and threading

Use interlocked operations, a scheduler yield, portable memory and math operations, and explicit little-endian swaps. Use the 360 tick counter, initialize and expose thread handles to the player and save the XDK current-thread call before Xodi undefines the macro.

`platform/xbox/atomic.h`, `platform/xbox/utils/memutil.cpp`, `threads/Atomics.cpp`, `threads/LockFree.h`, `threads/SystemClock.cpp`, `threads/Thread.h`, `threads/platform/win/ThreadImpl.cpp`, `threads/platform/win/ThreadImpl.h`, `utils/EndianSwap.h`, `utils/MathUtils.h`

### Compiler diagnostics

Provide forwarding overloads for temporaries passed to mutable-reference functions. The Clang MSVC compatibility pass rejected those calls. Undefine the SDK compatibility GetFileType macro when it collides with the URL method.

`URL.h`, `messaging/ApplicationMessenger.h`, `video/VideoInfoTag.h`

### Loader and static libraries

Treat XEX sections as resident and reject binary DLL loads. DllAddon retains its original interface. Use the supplied SQLite header and connect Xodi video metadata and scaling calls to the static FFmpeg 4 entry points.

`DynamicDll.cpp`, `SectionLoader.cpp`, `cores/DVDPlayer/Codecs/DllSwScale.h`, `dbwrappers/sqlitedataset.h`, `video/tags/VideoTagLoaderFFmpeg.h`

### Python

Use the linked Python 3.4, its file-open and shutdown APIs and `game:\system\python\lib`. Avoid the Python DLL loader and include the tray constants for the xbmc module.

`interfaces/legacy/ModuleXbmc.cpp`, `interfaces/python/PythonInvoker.cpp`, `interfaces/python/XBPython.cpp`, `interfaces/python/XBPython.h`, `interfaces/python/swig.h`

### File and music providers

Omit providers requiring the Original Xbox memory unit, soundtrack, RAR, ISO, CDDA, CDDB, ripping and DLL codec APIs. Retain ZIP and the available tag and player providers.

`filesystem/DirectoryFactory.cpp`, `filesystem/FileDirectoryFactory.cpp`, `filesystem/FileFactory.cpp`, `filesystem/VirtualDirectory.cpp`, `music/MusicDatabase.cpp`, `music/tags/MusicInfoTagLoaderFactory.cpp`, `music/windows/GUIWindowMusicBase.cpp`

### Optical drive and executables

Detect a disc through Dvd and the 360 tray API. Use the network service for the local IP. Disable Original Xbox DVD auto-launch, XBE metadata, launching, trainers, gamma ramp, flash and screenshot paths that depend on the old hardware or D3D8.

`Util.cpp`, `programs/dialogs/GUIDialogProgramSettings.cpp`, `programs/launchers/XBELauncher.cpp`, `storage/DetectDVDType.h`

### Controllers

Read the 360 connection, digital face buttons, triggers and keyboard keystrokes. Map the shoulder buttons to the original white and black actions. Remove the dependency on the Original Xbox IR receiver in the 360 path.

`input/InputManager.cpp`, `input/InputManager.h`, `platform/xbox/input/XboxKeyboard.cpp`, `platform/xbox/input/XboxKeyboard.h`, `platform/xbox/utils/DelayController.cpp`

### Drives and filesystem

Mount the XEX directory as Q and its cache as Z. Expose Hdd1, Dvd and Usb0 through Usb2, with E through H aliases for the hard disk and USB drives. Preserve multi-letter device paths. Use XDK file attributes and combine high and low words explicitly for file sizes and timestamps.

`filesystem/HDDirectory.cpp`, `filesystem/HDFile.cpp`, `platform/xbox/main.cpp`, `platform/xbox/stat_utf8.cpp`, `storage/MediaManager.cpp`, `utils/URIUtils.cpp`

### SMB2

Use the existing static libsmb2 C API with independent streams and the necessary open flags. The adapter accepts direct `smb://host/share` paths. Host and workgroup discovery are unavailable.

`filesystem/SMBDirectory.cpp`, `filesystem/SMBDirectory.h`, `filesystem/SmbFile.cpp`, `filesystem/SmbFile.h`

### XNet and time

Initialize XNet using the 360 startup options and obtain the address and DHCP state without the Original Xbox configuration API. Read the dashboard time zone and pass 64-bit values to NtSetSystemTime. The FileZilla FTP server backend is unavailable.

`network/Network.cpp`, `network/NetworkServices.cpp`, `platform/xbox/XBTimeZone.cpp`, `utils/Sntp.cpp`

### HTTP

Bind curl functions directly to the static library, track its lifetime and use XNet select with a sleep for empty descriptor sets. This curl version uses HTTP/1.1 and rejects unsupported HTTPS proxies. HTTPS destinations remain distinct from proxy selection.

`filesystem/CurlFile.cpp`, `filesystem/DllLibCurl.cpp`, `filesystem/DllLibCurl.h`

### UPnP

Adapt to the installed Platinum and Neptune headers, timers, virtual server and renderer callbacks, file serving, DIDL, MIME and metadata fields. Neptune supplies its own filesystem implementation, so NptXbmcFile.cpp is excluded. Select the highest-priority resource without the newer list sort API. The older API lacks custom log forwarding, UpdateObject, SetNextAVTransportURI and some artwork, season, rating, resume and play-history fields.

`filesystem/UPnPDirectory.cpp`, `network/upnp/UPnP.cpp`, `network/upnp/UPnPInternal.cpp`, `network/upnp/UPnPInternal.h`, `network/upnp/UPnPRenderer.cpp`, `network/upnp/UPnPRenderer.h`, `network/upnp/UPnPServer.cpp`, `network/upnp/UPnPServer.h`

### Dashboard and system information

Read XGetVideoMode, select a 720p HD or 480/576-line SD buffer, and use decoded PCM. Report 360 CPU, Xenos, DirectX 9, network, tray and drive data without counting aliases twice. Skip Original Xbox EEPROM, BIOS, fan and LCD queries.

`guilib/guiinfo/SystemGUIInfo.cpp`, `platform/xbox/XBAudioConfig.cpp`, `platform/xbox/XBVideoConfig.cpp`, `platform/xbox/XBVideoConfig.h`, `utils/SystemInfo.cpp`, `utils/SystemInfo.h`, `windows/GUIWindowSystemInfo.cpp`

### D3D9 device and windowing

Use XDK D3D9 headers, device setup, presentation, shader lifetime, camera transform, scissor and sampler states. Track nested device ownership when passing rendering between threads. Avoid the Original Xbox debug allocation shim.

`guilib/gui3d.h`, `guilib/include.h`, `rendering/xbox/RenderSystemXbox.cpp`, `rendering/xbox/RenderSystemXbox.h`, `windowing/GraphicContext.cpp`, `windowing/GraphicContext.h`, `windowing/xbox/WinSystemXbox.cpp`

### GUI shaders and fonts

Replace D3D8 fixed-function drawing on the 360 with shared shaders and a vertex layout for solid, textured, diffuse, slide and text draws. Use the existing 360 FreeType build, a linear ARGB atlas, XDK surface uploads, normalized texture coordinates and batched glyphs.

`guilib/GUIFontTTF.cpp`, `guilib/GUIFontTTF.h`, `guilib/GUITextureD3D.cpp`, `guilib/GUITextureD3D.h`, `pictures/SlideShowPictureDX.cpp`

### Textures and pictures

Use D3DX image loading, managed textures, pitched ARGB uploads and the 360 XPR5 index and miniLZO payload format. Avoid unaligned accesses, x86 assembly and D3D8-only palette and registration code. Bind the static JPEG aliases, retain EXIF orientation, use FFmpeg swscale and zlib for thumbnails, and handle PowerPC pixel order. Animated bundles, GIF and APNG playback remain unsupported.

`guilib/AnimatedGif.cpp`, `guilib/Texture.cpp`, `guilib/Texture.h`, `guilib/TextureBundle.cpp`, `guilib/TextureBundle.h`, `guilib/TextureManager.cpp`, `pictures/Picture.cpp`, `utils/JpegIO.cpp`, `utils/JpegIO.h`

### Sound

Manage XAudio2 master and source voices, translate application volume to millibels, and read PCM WAV data through Xodi file APIs. Convert little-endian headers and 16-bit samples for PowerPC and bound chunk reads by the file length.

`guilib/AudioContext.cpp`, `guilib/AudioContext.h`, `guilib/GUISound.cpp`, `guilib/GUISound.h`

### Player selection and metadata

Map DVDPlayer XML rules to VideoPlayer and route formats unsupported by PAPlayer to the video player. Use TagLib for MP3 tags and ReplayGain, open subtitle streams through the 360 input factory, expose the render-method settings interface and hide unsupported automatic cropping. The Xodi SAMI helper and subtitle stream header are unchanged.

`cores/DVDPlayer/DVDSubtitles/DVDSubtitleStream.cpp`, `cores/VideoRenderers/XBoxRenderer.h`, `cores/playercorefactory/PlayerCoreFactory.cpp`, `cores/playercorefactory/PlayerSelectionRule.cpp`, `music/tags/MusicInfoTagLoaderMP3.cpp`, `video/dialogs/GUIDialogVideoSettings.cpp`

## Modifications to retained XBMC-360 sources

### Player interfaces and timing

Match Xodi IPlayer, callback and service interfaces, types, clock, thread and log APIs. Translate milliseconds, offsets, chapter selection, cache state, volume and mute. Keep the original 360 decode and output pipelines.

`cores/DVDPlayer/DVDClock.cpp`, `cores/DVDPlayer/DVDClock.h`, `cores/DVDPlayer/DVDMessageQueue.cpp`, `cores/DVDPlayer/DVDMessageQueue.h`, `cores/DVDPlayer/DVDPlayer.cpp`, `cores/DVDPlayer/DVDPlayer.h`, `cores/DVDPlayer/DVDPlayerAudio.cpp`, `cores/DVDPlayer/DVDPlayerAudio.h`, `cores/DVDPlayer/DVDPlayerVideo.cpp`, `cores/DVDPlayer/DVDPlayerVideo.h`, `cores/DVDPlayer/Edl.cpp`, `cores/PAPlayer/AudioDecoder.cpp`, `cores/PAPlayer/AudioDecoder.h`, `cores/PAPlayer/PAPlayer.cpp`, `cores/PAPlayer/PAPlayer.h`

### FFmpeg and input

Use Xodi headers, log levels, exception reporting, settings, file and path APIs and platform types in DVD navigation. Preserve the FFmpeg 4 static calls, pthread initialization, libdvdnav and the XBFS C interface. The retained port has no HTSP input.

`cores/DVDPlayer/DVDCodecs/Audio/DVDAudioCodecFFmpeg.cpp`, `cores/DVDPlayer/DVDCodecs/Video/DVDVideoCodecFFmpeg.cpp`, `cores/DVDPlayer/DVDDemuxers/DVDDemuxFFmpeg.cpp`, `cores/DVDPlayer/DVDDemuxers/DVDFactoryDemuxer.cpp`, `cores/DVDPlayer/DVDInputStreams/DVDFactoryInputStream.cpp`, `cores/DVDPlayer/DVDInputStreams/DVDInputStream.h`, `cores/DVDPlayer/DVDInputStreams/DVDInputStreamFile.cpp`, `cores/DVDPlayer/DVDInputStreams/DVDInputStreamNavigator.cpp`, `cores/DVDPlayer/DVDInputStreams/DVDInputStreamNavigator.h`, `cores/DVDPlayer/DVDInputStreams/DVDInputStreamSMB.cpp`, `cores/DVDPlayer/DVDInputStreams/DVDStateSerializer.cpp`, `cores/DVDPlayer/DVDInputStreams/DllDvdNav.h`, `cores/FFmpegThreading.cpp`, `filesystem/XBFS_Wrap/XBFS_Wrap.cpp`

### Movie information

Supply Xodi duration, metadata and thumbnail entry points through the 360 input, demux, decoder and scaler APIs. Use the combined duration for stacks and 360 ARGB pixel order for thumbnails.

`cores/DVDPlayer/DVDFileInfo.cpp`, `cores/DVDPlayer/DVDFileInfo.h`

### Playback audio

Use the Xodi callback type and application volume. Leave the old byte-based visualisation callbacks inactive.

`cores/AudioRenderers/IAudioCallback.h`, `cores/AudioRenderers/NullSound.cpp`, `cores/AudioRenderers/XAudio2.cpp`, `cores/DVDPlayer/DVDAudio.cpp`, `cores/DVDPlayer/DVDAudio.h`

### Video presentation

Expose Xodi resolution, view, render-method and fullscreen messaging APIs to both 360 shaders. Preserve dialog rendering with subtitles off, reset GUI render state and hand device ownership back across locks.

`cores/VideoRenderers/BaseRenderer.h`, `cores/VideoRenderers/PixelShaderRenderer.cpp`, `cores/VideoRenderers/PixelShaderRendererXenos.cpp`, `cores/VideoRenderers/RenderManager.cpp`, `cores/VideoRenderers/RenderManager.h`

### 360 support

Map kernel device names and tray operations to Xodi storage, and update the controller deadzone, type guards and header paths. Keep the libsmb2 socket include path and use the VS2010 CRT length function for its asprintf helper.

`utils/asprintf.c`, `utils/stdafx.h`, `xbox/IoSupport.cpp`, `xbox/XBInput.cpp`, `xbox/XBInput.h`, `xbox/XBKernalExports.h`, `xbox/socket_emu/xb_emu_socket.h`

## Runtime requirements

This source import leaves the existing XBMC-360 runtime directories untouched. The legacy data tree lacks Xodi's required settings and add-on manifests. For a console test use a separate writable XEX directory with Xodi's `system`, `addons`, `media` and starter `userdata` resources. Include the Xbox settings, keymaps, keyboard layouts, player rules and all required add-on descriptors. The Xodi tree contains all 35 required add-on manifests. Use loose Estuary media or a 360 XPR5 bundle. Keep XBMC-360’s `system/python/lib` for the static Python 3.4.10 runtime. Xodi’s Python 3.15 archive targets a different interpreter. The old Xbox DLLs cannot load on this target.

## Verification and limits

- The XDK 360 compiler, libraries, MSBuild targets and console were unavailable. **No native VS2010 compile, XEX link or console run was verified.**
- Clang with `_MSC_VER=1600` (VS2010 compatibility mode) produced i686 COFF objects for all 939 active translation units in both Debug and Release using project include paths and definitions. The test used local VC7 and Original Xbox headers with temporary declarations for missing 360, Direct3D, XAudio2 and CRT APIs. It modeled legacy `__cplusplus`, used the JSON reader's `auto_ptr` branch for the old host headers, and renamed the XDK `void main` entry point in the probe. This checks source compatibility with those declarations. It cannot establish the real ABI or PowerPC code generation.
- A diagnostic link of each set of application objects without the external libraries found no duplicate definitions. It stopped at unresolved SDK, runtime and static library references. Selected SMB2, SQLite and Python C sources passed separate syntax checks. The SMB2 socket probe required `time.h`, the ANSI declaration set and the CRT `_strdup` alias to handle differences in the substitute headers. These probe flags are local to the test. The library projects and batch build still require the real toolchain.
- A host C++03 test linked the actual DllAddon, DynamicDll and SectionLoader code with stand-ins for platform, logging and lock dependencies. It verified failed DLL loads and export lookups, safe unload and resident sections.
- Isolated preprocessing of the 114 patched Xodi files, with Original Xbox feature flags selected and include directives compared without expanding headers, matched the original after whitespace normalization. This verifies source selection only. The 72 whitespace findings from `git diff --check` trace to Xodi and were kept for source fidelity.
- The texture test decompressed all 1,387 entries in the four supplied 360 skin bundles. Dimension, pitch and bounds checks passed for 1,355 static textures. The other 32 entries are animated.
- Big-endian PowerPC tests under QEMU covered the 16-, 32- and 64-bit endian helpers, an extracted XPR5 texture with miniLZO, JPEG pixel order, padded PNG rows and alpha, and the GUI WAV reader with six Xodi UI sounds, padding and truncation. Host tests covered interlocked operations, spinlock release, controller and keyboard events, large-file metadata, device path handling, drive totals, UPnP resource priority and nested graphics ownership. Mock file, hardware or GPU interfaces were used where necessary. Actual shader compilation, audio, playback, networking and startup still need console validation.
