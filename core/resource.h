#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include <map>
#include <string>
#include <cassert>
#include "core/fs.h"

struct aiScene;
struct aiAABB;


namespace filament {
  class Engine;
  class VertexBuffer;
  class IndexBuffer;
  class Box;
  class RenderableManager;
  class MaterialInstance;
}


namespace cfeg {

  class Screen;


  class Res {
  protected:
    static filament::Engine* engine;
  public:
    static void init(filament::Engine *e) {
      engine = e;
    }

    virtual ~Res() {};
    // virtual const std::string indexKey() = 0;
  };


  class Primitive : public Res {
  public:
    typedef std::shared_ptr<Primitive> Ref;
    typedef filament::VertexBuffer VB;
    typedef filament::IndexBuffer IB;
    typedef filament::MaterialInstance MI;
    typedef void TargetBuilder(uint16_t index, VB*, IB*, MI*);

  private:
    filament::VertexBuffer** vb;
    filament::IndexBuffer** ib;
    filament::MaterialInstance** mi;
    const uint16_t bc;
    filament::Box* aabb;
    ModelData md;

  public:

    Primitive(uint16_t count);
    virtual ~Primitive();
    void set(uint16_t index, VB*, IB*);
    void set(uint16_t index, MI*);
    void merge(aiAABB*);
    // 调用之后 ModelData 为 NULL
    void set(ModelData&);
    uint16_t numMeshes();
    filament::Box& getAabb();
    /**
     * 在每一个顶点缓冲区上调用 TargetBuilder, 
     * 同时应该增加 Primitive 的引用 (比如 share_ptr).
     * VB & IB 一定不是NULL, MI 可能是 NULL
     */
    void to(std::function<TargetBuilder>);
  };


  /**
   * 对对象 T 的指针进行缓存, 当所有实例句柄都被释放的时候释放内存.
   * TODO: thread safe https://en.cppreference.com/w/cpp/container#Iterator_invalidation
   */
  template<class T> class ResCache {
  public:
    struct Wrap;
    typedef std::string Key;
    typedef T* PValue;
    typedef std::map<Key, Wrap> Cache;

  private:
    struct Clearer {
      Cache::iterator pos;
      ResCache& rc;
      PValue v;

      Clearer(ResCache& _rc, PValue _v) : rc(_rc), v(_v) {}

      ~Clearer() {
        delete v;
        v = 0;
        rc.cache.erase(pos);
      }
    };

    struct Wrap {
      std::weak_ptr<Clearer> c;
      PValue v;

      Wrap(std::shared_ptr<Clearer> spc, PValue pv) : c(spc), v(pv) {}
    };

  public:
    /**
     * 用户用这个类的实例保存对被引用对象的内存保持, 当所有句柄
     * 都被释放, 被引用对象也会被释放.
     */
    class Handle {
    private:
      std::shared_ptr<Clearer> ref;
      Handle* operator&() = delete;
      PValue instance;

      Handle(Wrap& w) : ref(w.c.lock()), instance(w.v) {}

    public:
      Handle() : ref(0), instance(0) {}
      Handle(Handle&) = default;
      Handle(const Handle&) = default;
      virtual ~Handle() { instance = 0; }

      Handle& operator=(const Handle&) & = default;
      Handle& operator=(Handle&&) & = default;

      explicit operator bool() const { return instance != 0; }
      PValue operator->() { return instance; }
      bool isEmpty() const { return instance == 0; }
      void reset() { ref.reset(); instance = 0; }

      friend class ResCache<T>;
    };

  private:
    Cache cache;

  public:
    ResCache() {}
    virtual ~ResCache() {}

    /**
     * 无论如何 v 指针的内存管理都会转交给 ResCache.
     */
    Handle save(PValue v) {
      assert(v != 0 && "null pointer");
      std::shared_ptr<Clearer> pc(new Clearer(*this, v));
      if (cache.count(v->indexKey()) > 0) {
        throw std::exception("Is exists index of Value in Cache");
      }

      Wrap w(pc, v);
      typename Cache::value_type pair(v->indexKey(), w);
      auto res = cache.insert(pair);
      if (!res.second) {
        throw std::exception("Is exists index of Value in Cache");
      }
      pc->pos = res.first;
      return Handle(w);
    }

    bool has(const Key k) {
      return cache.count(k) == 1;
    }

    Handle get(const Key k) {
      typename Cache::iterator pos = cache.find(k);
      if (pos == cache.end()) {
        return Handle();
      }
      return Handle(pos->second);
    }
  };


  Primitive::Ref build_3d_model(cfeg::Screen*, ModelData&);
  
}