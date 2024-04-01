#include "core/resource.h"
#include "core/gobj.h"
#include <string>
#include <stdio.h>
#include <queue>
#include <thread>

class Foo {
private:
  std::string name;

public:
  Foo() : name("Unknow") {
    printf(" - new foo %s\n", name.c_str());
  }
  Foo(std::string s) : name(s) {
    printf(" - new foo %s\n", name.c_str());
  }
  ~Foo() {
    printf(" - delete foo %s\n", name.c_str());
  }
  void print() {
    printf("Foo %s\n", name.c_str());
  }

  std::string indexKey() {
    return name;
  }
};


template<class T> void print(const char *tn, T& t) {
  printf("[%s] ", tn);
  if (t.isEmpty()) {
    printf("empty\n");
  } else {
    t->print();
  }
}


static void tcache() {
  using FooCache = cfeg::ResCache<Foo>;

  FooCache rc;
  FooCache::Handle h4;

  {
    auto h1 = rc.save(new Foo("1"));
    auto h2 = rc.save(new Foo("2"));
    print("save1", h1);
    print("save2", h2);

    auto h3 = rc.get("1");
    print("copy handle", h3);
    h4 = rc.get("2");
  }

  auto hn = rc.get("none");
  print("none", hn);

  auto ho1 = rc.get("1");
  print("1 is", ho1);
  auto ho2 = rc.get("2");
  print("2 is", ho2);
  print("2 is", h4);
}


static void tpool() {
  using FooPool = cfeg::ObjectPool<Foo>;
  FooPool p;
  p.info();
  FooPool::Handle a = p.malloc();
  p.info();
  FooPool::Handle b = a;
  p.info();
  const int size = 10;
  FooPool::Handle c[size];
  
  for (int i=0; i<size; ++i) {
    c[i] = p.malloc();
  }
  p.info();
}


struct Dumi {
  unsigned char d[sizeof(cfeg::GameObject)];

  void init() {
    for (int i = 0; i < sizeof(d); ++i) {
      d[i] = i & 0xFF;
    }
  }
  void check() {
    for (int i = 0; i < sizeof(d); ++i) {
      if (d[i] != (i & 0xFF)) {
        throw std::exception();
      }
    }
  }
};


static void tleak() {
  using Pool = cfeg::ObjectPool<Dumi>;
  constexpr int size = 1000;
  constexpr int threads = 10;

  struct State {
    int cyc = 0;
    int test = 0;
    int quit = 0;
  } state[threads];

  auto tf = [&](State& s) {
    Pool p;
    int cyc = 100;
    for (int x = 0; x < cyc; ++x) {
      Pool::Handle a[size];
      for (int i = 0; i < size; ++i) {
        a[i] = p.malloc();
        a[i]->init();
        s.test = i;
      }
      for (int i = 0; i < size; ++i) {
        a[i]->check();
        s.test = i;
      }
      s.cyc = x;
    }
    s.quit = 1;
  };

  auto chk = [&]() {
    for (;;) {
      int c = threads;
      for (int i=0; i<threads; ++i) {
        printf("(%d %d %d) ", i, state[i].cyc, state[i].test);
        c -= state[i].quit;
      }
      if (c == 0) break;
      printf("\r");
    }
  };

  std::thread t[threads];
  for (int i = 0; i < threads; ++i) {
    t[i] = std::thread(tf, state[i]);
  }
  std::thread ck(chk);

  for (int i = 0; i < threads; ++i) {
    t[i].join();
  }
  ck.join();
}


static void tqueue() {
  class Test {
  public:
    char buf[8];
    Test() {
      p();
    }
    void p() {
      printf("This:%p %p\n", this, buf);
    }
  };
  std::deque<Test> d;
  d.emplace_back();

  Test& t1 = d.back();
  t1.p();
}


int main() {
  // tcache();
  // tpool();
  tqueue();
  // tleak();
  // rc.save(0);
  printf("\n\tbye.\n\n");
  return 0;
}