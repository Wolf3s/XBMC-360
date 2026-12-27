#pragma once

class LibraryLoader
{
public:
  bool ResolveExport(const char*, void** address, bool = true)
  {
    *address = 0;
    return false;
  }
};
