# Quick Start - Building OpenTyrian Modern

## Step 0: Install Dependencies (First Time Only)

If you don't have vcpkg and the required libraries:

```powershell
.\install_dependencies.ps1
```

This will:
- ✅ Install vcpkg (if not already installed)
- ✅ Install glm, zlib, nlohmann-json for x64

**Note:** SDL3 is already included at `C:\dev\SDL3` - no additional installation needed!

## Choose Your Build Method

### Option 1: PowerShell Build Script (Recommended)

```powershell
.\build_with_sdl3.ps1
```

**Features:**
- ✅ Auto-finds CMake from Visual Studio 2022
- ✅ Validates SDL3 x64 installation
- ✅ Clean/rebuild options
- ✅ Detailed status output

**Advanced options:**
```powershell
.\build_with_sdl3.ps1 -Clean          # Clean build
.\build_with_sdl3.ps1 -BuildType Debug  # Debug build
.\build_with_sdl3.ps1 -Rebuild        # Full rebuild
```

### Option 2: Batch File (Alternative)

```cmd
build_vs2022.bat
```

**Features:**
- ✅ Uses VS2022 Developer Command Prompt environment
- ✅ Automatically finds Visual Studio 2022
- ✅ Simple one-click build

### Option 3: Visual Studio IDE

1. Open **Visual Studio 2022**
2. Click **Open a local folder**
3. Select `C:\dev`
4. Wait for CMake to configure (check Output window)
5. Select **Release** configuration
6. **Build → Build All** (Ctrl+Shift+B)

The executable will be in: `out\build\x64-Release\`

### Option 4: Manual CMake

**If you have CMake in PATH:**
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DSDL3_DIR="C:/dev/SDL3/cmake"
cmake --build build --config Release
```

**If CMake is NOT in PATH, use VS2022's CMake:**
```powershell
# Community Edition
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -B build -G "Visual Studio 17 2022" -A x64 -DSDL3_DIR="C:/dev/SDL3/cmake"

# Then build
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" --build build --config Release
```

## After Building

### Run the Application

```powershell
cd build\Release
.\OpenTyrian.exe
```

### Verify SDL3 DLL

```powershell
ls build\Release\SDL3.dll   # Should exist
```

## Troubleshooting

### "CMake not found"

**Solution:** Use one of these methods:
1. Run `build_vs2022.bat` (uses VS2022 environment)
2. Run `build_with_sdl3.ps1` (auto-finds CMake)
3. Open in Visual Studio 2022 IDE

### "SDL3 not found"

**Check:** SDL3 should be at `C:\dev\SDL3`

```powershell
ls C:\dev\SDL3\lib\x64\SDL3.dll  # Verify it exists
```

### "Visual Studio 2022 not found"

Install from: https://visualstudio.microsoft.com/vs/
- Select: "Desktop development with C++"
- Include: "CMake tools for Windows"

## Build Output

After successful build:
```
build/Release/
├── OpenTyrian.exe       ← Main executable
├── SDL3.dll             ← Auto-copied from SDL3/lib/x64
├── config/
│   └── features.cfg     ← Runtime configuration
└── assets/              ← Asset directory
```

## Configuration

Edit runtime features in: `build\Release\config\features.cfg`

```ini
[Performance]
multithreading=true      # Enable multi-threaded game loop
simd=true                # Enable AVX-512 optimizations

[Debug]
profiling=true           # Show FPS in console
```

## Next Steps

1. **Build the project** using your preferred method
2. **Run the application** from `build\Release\`
3. **Review documentation:**
   - `BUILD_SDL3.md` - Detailed build instructions
   - `SDL3_X64_CONFIGURATION.md` - SDL3 setup details
   - `SDL3_MIGRATION_COMPLETE.md` - Migration notes

---

**Quick Command:**
```powershell
.\build_with_sdl3.ps1 && cd build\Release && .\OpenTyrian.exe
```

**Status:** ✅ SDL3 x64 Configured and Ready
