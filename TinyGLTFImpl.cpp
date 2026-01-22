// TinyGLTFImpl.cpp

#define TINYGLTF_NO_INCLUDE_JSON
#define TINYGLTF_NO_STB_IMAGE_WRITE

// Implement stb_image ONLY through tinygltf include
#define STB_IMAGE_IMPLEMENTATION

#define TINYGLTF_IMPLEMENTATION
#include "tiny_gltf.h"
