#include "core/version.h"
#include "core/version_auto.h"


#ifndef CONFUSION_ENGINE_VER_BUILD
  // version_auto.h has one line:
  // #define CONFUSION_ENGINE_VER_BUILD x
  #error File "version_auto.h" is damaged
#endif


inline static int _maj() {
  return CONFUSION_ENGINE_VER_MAJ + 
    int((CONFUSION_ENGINE_VER_MIN 
      + int(CONFUSION_ENGINE_VER_BUILD/1000)) / 100);
}

inline static int _min() {
  return (CONFUSION_ENGINE_VER_MIN 
    + int(CONFUSION_ENGINE_VER_BUILD/1000)) % 100;
}

inline static int _build() {
  return CONFUSION_ENGINE_VER_BUILD%1000;
}


ConfusionEngineVersion::ConfusionEngineVersion() 
  :  maj(_maj()), min(_min()), build(_build())
{
}