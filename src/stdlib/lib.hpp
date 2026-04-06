#pragma once
#include <vector>
#include <functional>
#include <string>
#include "../../lib/interpreter.h"

class StandardLibrary {
public:
	static void Functions(ScriptInterpreter& interpreter);
};