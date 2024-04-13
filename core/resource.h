#pragma once
#include <memory>
#include <stdint.h>
#include <functional>
#include <unordered_map>
#include <string>
#include <cassert>
#include <deque>
#include <mutex>
#include "core/fs.h"


namespace cfeg {

  class Screen;
  class MaterialFactory;


  class Res {
  public:
    virtual ~Res() {};
    // virtual const std::string indexKey() = 0;
  };


  /**
   * 对对象 T 的指针进行缓存, 当所有实例句柄都被释放的时候释放内存.
   * T 必须有 `std::string indexKey()` 实例方法, 用于唯一的区分一个实例.
   * TODO: thread safe https://en.cppreference.com/w/cpp/container#Iterator_invalidation
   */
  template<class T> class ResCache {
  private:
    struct Wrap;
  public:
    using Key     = std::string;
    using PValue  = T*;
    using Cache   = std::unordered_map<Key, Wrap>;
    using Guard   = std::lock_guard<std::mutex>;

  private:
    struct Clearer {
      ResCache& rc;
      PValue v;

      Clearer(ResCache& _rc, PValue _v) : rc(_rc), v(_v) {}

      ~Clearer() {
        rc.erase(v);
        delete v;
        v = 0;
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
    std::mutex lock;

    void erase(PValue v) {
      Guard guard(lock);
      cache.erase(v->indexKey());
    }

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
        throw std::invalid_argument("Is exists index of Value in Cache");
      }

      Guard guard(lock);
      Wrap w(pc, v);
      typename Cache::value_type pair(v->indexKey(), w);
      auto res = cache.insert(pair);
      if (!res.second) {
        throw std::invalid_argument("Is exists index of Value in Cache");
      }
      return Handle(w);
    }

    bool has(const Key k) {
      return cache.count(k) == 1;
    }

    Handle get(const Key k) {
      Guard guard(lock);
      typename Cache::iterator pos = cache.find(k);
      if (pos == cache.end()) {
        return Handle();
      }
      return Handle(pos->second);
    }
  };


  /**
   * 缓存友好的对象池,
   * 需要对 block_size 各种情况进行性能测试
   */
  template<class T, int BlockSize = 1024> class ObjectPool {
  private:
    using This  = ObjectPool<T>*;
    using Guard = std::lock_guard<std::mutex>;
    using Index = unsigned short;
    struct Pos;

    static_assert(sizeof(Index) >= 2);
    static_assert(BlockSize < 0xFFFF);

    struct Item {
      Pos pos;
      char obj[sizeof(T)];

      Item() {}

      inline void _new() {
        new (obj) T();
      }
      inline void _free() {
        ((T*)(obj))->~T();
      }
    };

    struct ItemDeleter {
      This root;
      
      ItemDeleter(This r) : root(r) {}

      void operator()(Item* i) const {
        i->_free();
        {
          Guard guard(root->lock);
          root->push(i->pos);
        }
      }
    };

  public:
    static const int block_size = BlockSize;

    class Handle {
      friend class ObjectPool<T>;
    private:
      std::shared_ptr<Item> item;

      Handle(Item *i, ItemDeleter idel) 
      : item(i, idel) {
        i->_new();
      }
      
    public:
      Handle() {}
      virtual ~Handle() {}
      inline T* operator->() {
        return reinterpret_cast<T*>(&item->obj);
      }
      explicit operator bool() const { return static_cast<bool>(item); }
    };

  private:
    struct Block;
    struct Pos {
      Block* block_index = 0;
      Index array_index = 0;

      inline Item *get() {
        return block_index->get(array_index);
      }
    };

    using Frees = std::deque<Pos>;
    std::mutex lock;
    Frees frees;

    struct Block {
      Item items[block_size];

      Block(This root) {
        for (Index i=0; i<block_size; ++i) {
          items[i].pos = Pos{this, i};
          root->push(items[i].pos);
        }
      }

      inline Item* get(Index i) {
        return &items[i];
      }
    };

    using Blocks = std::deque<Block>;
    Blocks blocks;

    Handle findFree() {
      Item *item = 0;
      {
        Guard guard(lock);
        if (frees.size() <= 0) {
          blocks.emplace_back(this);
        }

        item = frees.back().get();
        frees.pop_back();
      }
      return Handle(item, ItemDeleter(this));
    }

    inline void push(Pos& f) {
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

  
}