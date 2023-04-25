
### Download the project
This project contains multiple submodules. You need to clone recursively: `git clone --recursive <PROJECT-URL>`

Clone the actual mtstudio repo
`git clone --recursive gogs@git.cg.cs.tu-bs.de:Sascha/mtstudio.git`

Go to projects folder
`cd mtstudio/projects`

Clone Rendering and Utils repo to projects folder
    git clone gogs@git.cg.cs.tu-bs.de:Teamprojekte/mtstudio_rendering.git rendering
    git clone gogs@git.cg.cs.tu-bs.de:Teamprojekte/mtstudio_utils.git utils





### Software to be installed
Download and install the [Vulkan SDK](https://www.khronos.org/vulkan/).  
Download and install [CMake](https://cmake.org/download/).

### IDE
*Windows*: We suggest [Visual Studio](https://visualstudio.microsoft.com/de/vs/community/)

### Not included third-party libraries
(GLM, GLFW, Assimp)

*Windows*: Download [ZIP file](https://graphics.tu-bs.de/gospel/download/ftp.php?f=grogorick/ECG/ThirdPartyLibraries_mtstudio_windows.zip) and extract inside the `mtstudio/` directory.
    curl ftp://europa.cg.cs.tu-bs.de/pub/public/people/grogorick/ECG/ThirdPartyLibraries_mtstudio_windows.zip --output ThirdPartyLibraries_mtstudio_windows.zip

*Unix*: Install using your preferred package manager.

### Generate project files
*Windows*
Start `cmake-gui`
- Where is the source code: `<PATH-TO->/mtstudio`
- Where to build the binaries: `<PATH-TO->/mtstudio/build`
- Press `Configure` and select your IDE (i.e. Visual Studio 16 2019)
- If no errors occur, press `Generate` and `Open Project`

*Unix*
- Make build directory inside `mtstudio/` using `mkdir build`
- Go to build directory and create Makefiles using `cmake .. -DCMAKE_BUILD_TYPE=Debug`
- Build mtstudio using `make`

### Resource files
Download [ZIP file](https://graphics.tu-bs.de/gospel/download/ftp.php?f=grogorick/ECG/ECG_Resources.zip) using `wget` and extract 3D models inside the `mtstudio/` directory.
