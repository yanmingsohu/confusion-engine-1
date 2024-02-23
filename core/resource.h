#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include <map>
#include <string>
#include <cassert>
#include <vector>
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
  class MaterialFactory;


  class Res {
  public:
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
   * T 必须有 `std::string indexKey()` 实例方法, 用于唯一的区分一个实例.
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


  /**
   * 缓存友好的对象池, 线程不安全
   * 需要对 block_size 各种情况进行性能测试
   */
  template<class T> class ObjectPool {
  private:
    using This = ObjectPool<T>*;
    struct Free;

    struct Item {
      bool isFree;
      Free pos;
      char obj[sizeof(T)];

      Item() {}
      void _new() {
        new (obj) T();
        isFree = false;
      }
      void _free() {
        ((T*)(obj))->~T();
        isFree = true;
      }
    };

    void recycle(Item* i) {
      i->_free();
      this->push(i->pos);
    }

  public:
    static const int block_size = 1024;

    class Handle {
    private:
      std::shared_ptr<Item> item;
      Handle(This root, Item *i) : item(i, [&](Item* i) { root->recycle(i); }) {
        i->_new();
      }
      friend class ObjectPool<T>;
      
    public:
      Handle() {}
      virtual ~Handle() {}
      T* operator->() {
        return &(item->obj);
      }
      explicit operator bool() const { return static_cast<bool>(item); }
    };

  private:
    struct Free {
      int block_index = 0;
      int array_index = 0;
    };

    using Frees = std::vector<Free>;
    Frees frees;

    struct Block {
      Item items[block_size];
      int block_index;

      Block(This root, int bi) : block_index(bi) {
        for (int i=0; i<block_size; ++i) {
          items[i].pos = Free{block_index, i};
          items[i].isFree = true;
          root->push(items[i].pos);
        }
      }
    };

    using Blocks = std::vector<Block>;
    Blocks blocks;

    Handle findFree() {
      if (frees.size() <= 0) {
        int bi = blocks.size();
        blocks.push_back(std::move(Block(this, bi)));
      }

      Free &f = frees.back();
      Item &i = blocks[f.block_index].items[f.array_index];
      Handle h(this, &i);
      frees.pop_back();
      return h;
    }

    void push(Free& f) {
      frees.push_back(std::move(f));
    }

  public:
    ObjectPool() {}
    virtual ~ObjectPool() {}

    Handle malloc() {
      return findFree();
    }

    void info() {
      printf("%d blocks, %d free\n", blocks.size(), frees.size());
    }
  };


  Primitive::Ref build_3d_model(MaterialFactory &mf, cfeg::Screen*, ModelData&);
  
}