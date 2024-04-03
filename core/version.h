#pragma once
#include "core/version_auto.h"


#define CONFUSION_ENGINE_VER_MAJ 0
#define CONFUSION_ENGINE_VER_MIN 1


#ifndef CONFUSION_ENGINE_VER_BUILD
  // version_auto.h has one line:
  // #define CONFUSION_ENGINE_VER_BUILD x
  #error File "version_auto.h" is damaged
#endif


struct ConfusionEngineVersion {
  const int maj;
  const int min;
  const int build;

  ConfusionEngineVersion() 
  :  maj(_maj()), min(_min()), build(_build())
  {
  }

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
};