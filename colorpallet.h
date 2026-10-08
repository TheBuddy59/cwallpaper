#include "readwrite.h"
#include <string>

bool createColorPallet(const std::string &path, const std::string &name);

bool applyColorPallet(const State &name);

bool deleteColorPallet(const std::string &name);

void purgeSandboxFolder();
