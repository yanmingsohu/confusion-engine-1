#include "core/script/api_writer.h"
#include "core/singleton.h"
#include "core/fs.h"

#include "angelscript.h"

namespace cfeg::api {

  static Writer* _gWriter = 0;


  class GWriter : public Writer {
  public:
    GWriter(Str t, Str n) : Writer(t, n) {}

    virtual void add(Str decl, Str value) {
      auto ns = singleton::getScriptEngine().GetDefaultNamespace();
      buf << Tab;
      if (ns[0]) {
        buf << '<' << ns << '>' << Tab;
      }
      buf << decl << Tab << value << End;
    }

    virtual void add(Str decl) {
      auto ns = singleton::getScriptEngine().GetDefaultNamespace();
      buf << Tab;
      if (ns[0]) {
        buf << '<' << ns << '>' << Tab;
      }
      buf << decl << End;
    }
  };


  Writer* globalWriter() {
    return _gWriter;
  }


  GlobalWriterScope::GlobalWriterScope() {
    _gWriter = new GWriter("Function", "global");
  }


  GlobalWriterScope::~GlobalWriterScope() {
    delete _gWriter;
    _gWriter = 0;
  }


  Writer::Writer(Str type, Str name) : filename(name) {
    filename = "__api/" + filename +"."+ type +".api.txt";
    auto ns = singleton::getScriptEngine().GetDefaultNamespace();
    buf << type << sp;
    if (ns && ns[0]) {
      buf << ns << "::";
    }
    buf << name << End;
  }


  Writer::~Writer() {
    auto& fs = singleton::getFilesystem();
    if (!fs.isReadonly()) {
      fs.writeFile(filename, buf.str());
    }
  }


  void Writer::add(Str decl) {
    buf << Tab << decl << End;
  }


  void Writer::add(Str decl, Str value) {
    buf << Tab << decl << Tab << value << End;
  }
  
}