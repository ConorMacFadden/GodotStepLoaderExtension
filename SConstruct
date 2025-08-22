#!/usr/bin/env python
import os
import sys

# This line should now work since godot-cpp exists
env = SConscript("godot-cpp/SConstruct")

# IMPORTANT: Enable exceptions for OCCT
env.Append(CXXFLAGS=['-fexceptions'])

# Add your project name
project_name = "step_loader"

# Add OCCT paths
occt_path = "thirdparty/occt"
env.Append(CPPPATH=[
    "src/",
    occt_path + "/include/opencascade",
])

env.Append(LIBPATH=[occt_path + "/lib"])

# Add OCCT libraries - Based on your actual library listing
occt_libs = [
    # Core libraries (essential)
    "TKernel", "TKMath", 
    # Geometry libraries
    "TKG2d", "TKG3d", "TKGeomBase", "TKGeomAlgo",
    # Topology libraries  
    "TKBRep", "TKTopAlgo", "TKPrim", "TKBool", "TKBO", "TKFillet", "TKOffset",
    # Mesh libraries
    "TKMesh", "TKShHealing",
    # CAF (Application Framework) libraries
    "TKCAF", "TKLCAF", "TKCDF", "TKBinL", "TKXmlL", "TKStdL",
    # XCAF (Extended CAF) libraries  
    "TKXCAF", "TKXmlXCAF", "TKBinXCAF",
    # Data Exchange Base
    "TKXSBase", 
    # STEP support - Modern OCCT uses TKDESTEP instead of separate STEP libraries
    "TKDESTEP",
    # Additional DE (Data Exchange) libraries that might be needed
    "TKDE",
    # Visualization
    "TKV3d", "TKService",
    # Express (for STEP file format support)
    "TKExpress"
]

env.Append(LIBS=occt_libs)

# Add system libraries that OCCT might need
if env["platform"] == "linux":
    env.Append(LIBS=["dl", "pthread"])
elif env["platform"] == "windows":
    env.Append(LIBS=["advapi32", "user32", "gdi32"])

# Add register_types files
sources = [
    "src/register_types.cpp",
    "src/step_loader.cpp"
]

# Create shared library
if env["platform"] == "macos":
    library = env.SharedLibrary(
        "gdextension/bin/lib{}.{}.{}.framework/lib{}.{}.{}".format(
            project_name, env["platform"], env["target"], 
            project_name, env["platform"], env["target"]
        ),
        source=sources
    )
else:
    library = env.SharedLibrary(
        "gdextension/bin/lib{}{}{}".format(project_name, env["suffix"], env["SHLIBSUFFIX"]),
        source=sources
    )

Default(library)