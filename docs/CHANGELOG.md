## SpikeLibraries v1.2.3

Reading this change-log is the recommended way to keep up to date with each libraries capabilities alongside the addition of any new libraries.

Please refer to the [Wiki](https://github.com/D761454/SpikeLibraries/wiki) for details on using each library within your projects.

## Changes in v1.2.3 (since [v1.2.2](https://github.com/D761454/SpikeLibraries/releases/v1.2.2))

This release contains a new import management library, making use of glfw with custom input mapping contexts to 
enable users to handle inputs.

Both M&K and Controller support is included, with the ability to handle single, doublt-tap, hold, chord, axis and scalar inputs.

The Mapping Contexts may be saved to file and loaded in from file, with the input manager providing functionality 
to dynamically enable / disable contexts during runtime.

Apart from this, all libraries have had their single spike header dependencies reduced, meaning all libraries only rely on the 
error.hpp header and/or the external headers for uuid or stb image. This should make integration into user projects cleaner without
the fallthrough aliases defined in both def_aliases.h and stb_aliases.h.

## Binaries Info

The pre-built binaries do not have the fbx importer built into the asset importer library. 
This is because Autodesk's license agreement prevents direct automated unauthenticated hotlinking of their installers from scripts. 
If you need the fbx importer, you can download the [fbx sdks](https://aps.autodesk.com/developer/overview/fbx-sdk) and create an 
FBXSDK_ROOT environment variable pointing to the sdks directory. Doing so will allow cmake to locate the sdks and generate the 
asset importer project with the working fbx importer.

**Full Changelog**: https://github.com/D761454/SpikeLibraries/commits/v1.2.3