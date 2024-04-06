#pragma once
#include <string>
#include <sstream>

namespace cfeg::api {

  class Writer {
  public:
    using Str = const char*;
    constexpr static const char sp = ' ';
    constexpr static const char End = '\n';
    constexpr static const char Tab = '\t';

  private:
    std::stringstream buf;
    std::string filename;

  public:
    Writer(Str type, Str name);
    ~Writer();

    void add(Str decl, Str value);
    void add(Str decl);
  };


  class GlobalWriterScope {
  public:
    GlobalWriterScope();
    ~GlobalWriterScope();
  };


  Writer* globalWriter();

}