
### Download the project
This project contains multiple submodules. You need to clone recursively: `git clone --recursive <PROJECT-URL>`


### Software to be installed
Download and install the [Vulkan SDK](https://www.khronos.org/vulkan/).  
Download and install [CMake](https://cmake.org/download/).

### IDE
*Windows*: We suggest [Visual Studio](https://visualstudio.microsoft.com/de/vs/community/)

### Not included third-party libraries
(GLM, GLFW, Assimp)

*Windows*: Download [ZIP file](https://graphics.tu-bs.de/gospel/download/ftp.php?f=grogorick/ECG/ThirdPartyLibraries_mtstudio_windows.zip) and extract inside the `mtstudio/` directory.

*Unix*: Install using your preferred package manager.

### Generate project files
Start `cmake-gui`
- Where is the source code: `<PATH-TO->/mtstudio`
- Where to build the binaries: `<PATH-TO->/mtstudio/build`
- Press `Configure` and select your IDE (i.e. Visual Studio 16 2019)
- If no errors occur, press `Generate` and `Open Project`

### Resource files
Download [ZIP file](https://graphics.tu-bs.de/gospel/download/ftp.php?f=grogorick/ECG/ECG_Resources.zip) and extract 3D models inside the `ecg_exercises00/` directory.
