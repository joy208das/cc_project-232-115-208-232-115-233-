#ifndef LOWER_H
#define LOWER_H
#include "ir.h"
#include <string>

class Lower {
public:
    std::string lower(const IRProgram& ir);
private:
    std::string emitFunc(const IRFunc& f);
};
#endif