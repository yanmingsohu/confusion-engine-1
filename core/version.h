#pragma once


#define CONFUSION_ENGINE_VER_MAJ 0
#define CONFUSION_ENGINE_VER_MIN 1


struct ConfusionEngineVersion {
  const int maj;
  const int min;
  const int build;

  ConfusionEngineVersion();
};