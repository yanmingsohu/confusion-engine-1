#include "core/script/api_writer.h"
#include "core/singleton.h"
#include "core/fs.h"

#include "angelscript.h"

namespace cfeg::api {

  static Writer* _gWriter = 0;


  Writer* globalWriter() {
    return _gWriter;
  }


  GlobalWriterScope::GlobalWriterScope() {
    _gWriter = new Writer("Function", "global");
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