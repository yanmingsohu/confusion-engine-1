#include "core/fs.h"
#include "spdlog/spdlog.h"
#include "assimp/scene.h"

// run on _build
int main() {
  cfeg::FileSystem fs;
  fs.mount("../filament/assets");

  // cfeg::FileSystem bad = fs;

  fs.load3dres("models/torus/torus.obj", [](const aiScene* s){
    spdlog::info("load {} meshes, {} materials", s->mNumMeshes, s->mNumMaterials);
  });
  return 0;
}