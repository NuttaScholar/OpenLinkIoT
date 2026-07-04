#pragma once

#include "ComponentCatalog.h"

class BuiltInComponentCatalog {
public:
  static void writeJson(JsonArray props) {
    ComponentCatalog catalog;
    catalog.addDefaultComponents();
    catalog.writeJson(props);
  }
};
