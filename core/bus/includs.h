#pragma once
// 由 bus/.cc 文件引用

#include "core/config.h"
#include "core/fs.h"
#include "core/singleton.h"
#include "core/script/script.h"
#include "core/screen.h"
#include "core/log.h"
#include "core/gobj.h"
#include "core/resource.h"

#include "concurrentqueue/blockingconcurrentqueue.h"
#include "assimp/scene.h"
#include "SDL3/SDL.h"
#include "angelscript.h"

#include <assert.h>
#include <functional>
#include <thread>
#include <memory>
#include <string>
#include <chrono>
#include <vector>
#include <mutex>
#include <atomic>

namespace cfeg::bus {
}