## SpikeLibraries v1.2.2

Reading this change-log is the recommended way to keep up to date with each libraries capabilities alongside the addition of any new libraries.

Please refer to the [Wiki](https://github.com/D761454/SpikeLibraries/wiki) for details on using each library within your projects.

## Changes in v1.2.2 (since [v1.2.1](https://github.com/D761454/SpikeLibraries/releases/v1.2.1))

This is the final stable library isolation related rleease. Within this update, the asset importer library has been both isolated
and improved with better error handling and support for more of the import flags. Equally, index buffer optimisation has been
implemented, reducing the memory footprint per mesh on gltf and fbx imports (obj had this first).

Ontop of this, many file related methods have had improvements to their handling, that being they no longer return false on eof, and throw on 
errors in read/write appropriately.

Finally, the libraries have been improved through the use of spans, reducing duplicated methods and providing more flexibility on integration
with users code.

## Binaries Info

The pre-built binaries do not have the fbx importer built into the asset importer library. 
This is because Autodesk's license agreement prevents direct automated unauthenticated hotlinking of their installers from scripts. 
If you need the fbx importer, you can download the [fbx sdks](https://aps.autodesk.com/developer/overview/fbx-sdk) and create an 
FBXSDK_ROOT environment variable pointing to the sdks directory. Doing so will allow cmake to locate the sdks and generate the 
asset importer project with the working fbx importer.

**Full Changelog**: https://github.com/D761454/SpikeLibraries/commits/v1.2.2