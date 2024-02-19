#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include <map>
#include <string>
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


  //TODO: thread safe https://en.cppreference.com/w/cpp/container#Iterator_invalidation
  template<class T> class ResCache {
  public:
    struct Wrap;
    typedef std::string Key;
    typedef T* PValue;
    typedef std::map<Key, Wrap> Cache;

  private:
    class Clearer {
      Cache::iterator& pos;
      ResCache& rc;

      Clearer(ResCache& _rc, Cache::iterator& i) : rc(_rc), pos(i) {
      }

      ~Clearer() {
        Wrap w = pos->second;
        delete w->v;
        w.c.reset();
        rc.cache.erase(pos);
      }
    };

    struct Wrap {
      std::weak_ptr<Clearer> c;
      PValue v;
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

      Handle(Wrap& w) : ref(w.c), instance(w.v) {}
      Handle() : ref(0), instance(0) {}

    public:
      Handle(Handle&) = default;
      Handle(const Handle&) = default;
      virtual ~Handle() { instance = 0; }

      Handle& operator=(const Handle&) & = default;
      Handle& operator=(Handle&&) & = default;

      explicit operator bool() const { return instance != 0; }
      PValue operator->() { return instance; }
      bool isEmpty() const { return instance == 0; }
      void reset() { ref.reset(); instance = 0; }
    };

  private:
    Cache cache;

  public:
    ResCache() {}
    virtual ~ResCache() {}

    /**
     * v 指针的内存管理转交给 ResCache.
     */
    Handle& save(PValue v) {
      if (cache.count(v->indexKey()) > 0) {
        throw std::exception("Is exists index of Value in Cache");
      }
      Wrap w = { new Clearer(*this), v };
      typename Cache::value_type pair(v->indexKey(), w);
      w.c->pos = cache.insert(pair);
      return Handle(w);
    }

    bool has(const Key k) {
      return cache.count(k) == 1;
    }

    Handle& get(const Key k) {
      typename Cache::iterator pos = cache.find(k);
      if (pos == cache.end()) {
        return Handle();
      }
      return Handle(pos->second);
    }
  };


  Primitive::Ref build_3d_model(cfeg::Screen*, ModelData&);
  
}