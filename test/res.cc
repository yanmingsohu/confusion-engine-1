#include "core/resource.h"
#include <string>
#include <stdio.h>

class Foo {
private:
  std::string name;

public:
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


int main() {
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

  // rc.save(0);

  return 0;
}