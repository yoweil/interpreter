#include "lib.hpp"

#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <ctime>

static double expect_number(const Value& v, const char* msg) {
	if (auto pd = std::get_if<double>(&v)) return *pd;
	throw std::runtime_error(msg);
}

void StandardLibrary::Functions(ScriptInterpreter& interpreter) {
	interpreter.registerFunction("print", [&interpreter](const std::vector<Value>& args) -> Value {
		auto& out = interpreter.getOutput();
		if (args.size() > 0) {
			out << ValueOperations::toString(args[0]);
		}
		return nullptr;
	});
	interpreter.registerFunction("println", [&interpreter](const std::vector<Value>& args) -> Value {
		auto& out = interpreter.getOutput();
		if (args.size() > 0) {
			out << ValueOperations::toString(args[0]);
		}
		out << '\n';
		return nullptr;
	});
	interpreter.registerFunction("abs", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) {
            throw std::runtime_error("abs() takes exactly 1 argument");
        }
		return std::abs(expect_number(args[0], "abs requires number"));
	});
	interpreter.registerFunction("sqrt", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) {
            throw std::runtime_error("sqrt() takes exactly 1 argument");
        }
		double v = expect_number(args[0], "sqrt requires number");
		if (v < 0) {
            throw std::runtime_error("sqrt of negative number");
        }
		return std::sqrt(v);
	});
	interpreter.registerFunction("ceil", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) {
            throw std::runtime_error("ceil() takes exactly 1 argument");
        }
		return std::ceil(expect_number(args[0], "ceil requires number"));
	});
	interpreter.registerFunction("floor", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) {
            throw std::runtime_error("floor() takes exactly 1 argument");
        }
		return std::floor(expect_number(args[0], "floor requires number"));
	});

	interpreter.registerFunction("range", [](const std::vector<Value>& args) -> Value {
		auto as_number = [](const Value& v, const char* msg)->double {
			if (auto pd = std::get_if<double>(&v)) return *pd;
			throw std::runtime_error(msg);
		};
		double start = 0, end = 0, step = 1;
		if (args.size() == 1) {
			end = as_number(args[0], "range() argument must be number");
		} else if (args.size() == 2) {
			start = as_number(args[0], "range() arguments must be numbers");
			end = as_number(args[1], "range() arguments must be numbers");
		} else if (args.size() == 3) {
			start = as_number(args[0], "range() arguments must be numbers");
			end = as_number(args[1], "range() arguments must be numbers");
			step = as_number(args[2], "range() arguments must be numbers");
		} else {
			throw std::runtime_error("range() takes 1, 2 or 3 arguments");
		}
		if (step == 0) throw std::runtime_error("range() step cannot be 0");
		auto list = std::make_shared<ValueList>();
		if (step > 0) {
			for (double v = start; v < end; v += step) {
                list->elements.push_back(v);
            }
		} else {
			for (double v = start; v > end; v += step) {
                list->elements.push_back(v);
            }
		}
		return list;
	});

	interpreter.registerFunction("to_string", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("to_string() takes exactly 1 argument");
		return ValueOperations::toString(args[0]);
	});

	interpreter.registerFunction("len", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("len() takes exactly 1 argument");
		const Value& v = args[0];
		return std::visit(overload{
			[](const std::string& s) -> Value { return static_cast<double>(s.size()); },
			[](const std::shared_ptr<ValueList>& list) -> Value { return list ? static_cast<double>(list->elements.size()) : 0.0; },
			[](auto const&) -> Value { throw std::runtime_error("len() argument must be string or list"); }
		}, v);
	});

	interpreter.registerFunction("parse_num", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("parse_num() takes exactly 1 argument");
		return std::visit(overload{
			[](const std::string& s) -> Value {
				try {
					size_t idx = 0;
					double d = std::stod(s, &idx);
					if (idx != s.size()) throw std::runtime_error("parse_num(): invalid numeric string");
					return d;
				} catch (...) {
					throw std::runtime_error("parse_num(): invalid numeric string");
				}
			},
			[](double d) -> Value { return d; },
			[](auto const&) -> Value { throw std::runtime_error("parse_num() argument must be string or number"); }
		}, args[0]);
	});

	interpreter.registerFunction("lower", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("lower() takes exactly 1 argument");
		return std::visit(overload{
			[](const std::string& s) -> Value {
				auto copy = s;
				std::transform(copy.begin(), copy.end(), copy.begin(), ::tolower);
				return copy;
			},
			[](auto const&) -> Value { throw std::runtime_error("lower() argument must be a string"); }
		}, args[0]);
	});

	interpreter.registerFunction("upper", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("upper() takes exactly 1 argument");
		return std::visit(overload{
			[](const std::string& s) -> Value {
				auto copy = s;
				std::transform(copy.begin(), copy.end(), copy.begin(), ::toupper);
				return copy;
			},
			[](auto const&) -> Value { throw std::runtime_error("upper() argument must be a string"); }
		}, args[0]);
	});

	interpreter.registerFunction("replace", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 3) throw std::runtime_error("replace() takes exactly 3 arguments");
		return std::visit(overload{
			[](const std::string& s, const std::string& oldStr, const std::string& newStr) -> Value {
				if (oldStr.empty()) return s;
				auto out = s;
				size_t pos = 0;
				while ((pos = out.find(oldStr, pos)) != std::string::npos) {
					out.replace(pos, oldStr.size(), newStr);
					pos += newStr.size();
				}
				return out;
			},
			[](auto const&, auto const&, auto const&) -> Value { throw std::runtime_error("replace() arguments must be strings"); }
		}, args[0], args[1], args[2]);
	});

	interpreter.registerFunction("split", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 2) throw std::runtime_error("split() takes exactly 2 arguments");
		return std::visit(overload{
			[&](const std::string& s, const std::string& delim) -> Value {
				auto list = std::make_shared<ValueList>();
				if (delim.empty()) {
					for (char c : s) list->elements.emplace_back(std::string(1, c));
				} else {
					size_t start = 0;
					while (true) {
						size_t pos = s.find(delim, start);
						if (pos == std::string::npos) {
							list->elements.emplace_back(s.substr(start));
							break;
						}
						list->elements.emplace_back(s.substr(start, pos - start));
						start = pos + delim.size();
					}
				}
				return list;
			},
			[](auto const&, auto const&) -> Value { throw std::runtime_error("split() arguments must be strings"); }
		}, args[0], args[1]);
	});

	interpreter.registerFunction("join", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 2) throw std::runtime_error("join() takes exactly 2 arguments");
		return std::visit(overload{
			[](const std::shared_ptr<ValueList>& list, const std::string& delim) -> Value {
				if (!list) return std::string("");
				std::string out;
				for (size_t i = 0; i < list->elements.size(); ++i) {
					if (i > 0) out += delim;
					out += ValueOperations::toString(list->elements[i]);
				}
				return out;
			},
			[](auto const&, auto const&) -> Value { throw std::runtime_error("join() arguments must be (list, string)"); }
		}, args[0], args[1]);
	});

	interpreter.registerFunction("push", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 2) throw std::runtime_error("push() takes exactly 2 arguments");
		return std::visit(overload{
			[](const std::shared_ptr<ValueList>& list, auto const& val) -> Value {
				if (!list) throw std::runtime_error("push() target list is null");
				list->elements.emplace_back(val);
				return nullptr;
			},
			[](auto const&, auto const&) -> Value { throw std::runtime_error("push() first arg must be a list"); }
		}, args[0], args[1]);
	});

	interpreter.registerFunction("pop", [](const std::vector<Value>& args) -> Value {
		if (args.size() < 1 || args.size() > 2) throw std::runtime_error("pop() takes 1 or 2 arguments");
		if (args.size() == 1) {
			return std::visit(overload{
				[](const std::shared_ptr<ValueList>& list) -> Value {
					if (!list || list->elements.empty()) throw std::runtime_error("pop() on empty list");
					int idx = static_cast<int>(list->elements.size()) - 1;
					Value v = list->elements[idx];
					list->elements.erase(list->elements.begin() + idx);
					return v;
				},
				[](auto const&) -> Value { throw std::runtime_error("pop() first arg must be a list"); }
			}, args[0]);
		}
		return std::visit(overload{
			[&](const std::shared_ptr<ValueList>& list, double idxD) -> Value {
				if (!list || list->elements.empty()) throw std::runtime_error("pop() on empty list");
				int i = static_cast<int>(idxD);
				if (i < 0) i = static_cast<int>(list->elements.size()) + i;
				if (i < 0 || static_cast<size_t>(i) >= list->elements.size()) throw std::runtime_error("pop() index out of range");
				Value v = list->elements[i];
				list->elements.erase(list->elements.begin() + i);
				return v;
			},
			[](auto const&, auto const&) -> Value { throw std::runtime_error("pop() first arg must be a list"); }
		}, args[0], args[1]);
	});

	interpreter.registerFunction("insert", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 3) throw std::runtime_error("insert() takes exactly 3 arguments");
		return std::visit(overload{
			[&](const std::shared_ptr<ValueList>& list, double idx) -> Value {
				if (!list) throw std::runtime_error("insert() target list is null");
				int i = static_cast<int>(idx);
				if (i < 0) i = static_cast<int>(list->elements.size()) + i;
				if (i < 0 || static_cast<size_t>(i) > list->elements.size()) throw std::runtime_error("insert() index out of range");
				list->elements.insert(list->elements.begin() + i, args[2]);
				return nullptr;
			},
			[](auto const&, auto const&) -> Value { throw std::runtime_error("insert() args must be (list, index, value)"); }
		}, args[0], args[1]);
	});

	interpreter.registerFunction("remove", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 2) throw std::runtime_error("remove() takes exactly 2 arguments");
		if (auto plist = std::get_if<std::shared_ptr<ValueList>>(&args[0])) {
			auto list = *plist;
			if (!list) throw std::runtime_error("remove() target list is null");
			const Value& what = args[1];
			for (size_t i = 0; i < list->elements.size(); ++i) {
				if (ValueOperations::areEqual(list->elements[i], what)) {
					list->elements.erase(list->elements.begin() + i);
					return nullptr;
				}
			}
			return nullptr;
		}
		throw std::runtime_error("remove() first arg must be a list");
	});

	interpreter.registerFunction("sort", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("sort() takes exactly 1 argument");
		return std::visit(overload{
			[&](const std::shared_ptr<ValueList>& list) -> Value {
				if (!list) throw std::runtime_error("sort() target list is null");
				bool all_numbers = true;
				bool all_strings = true;
				for (auto &e : list->elements) {
					bool is_num = false, is_str = false;
					std::visit(overload{
						[&](double) { is_num = true; },
						[&](const std::string&) { is_str = true; },
						[&](auto const&) {}
					}, e);
					if (!is_num) all_numbers = false;
					if (!is_str) all_strings = false;
				}
				if (!all_numbers && !all_strings) throw std::runtime_error("sort() list must be all numbers or all strings");
				if (all_numbers) {
					std::sort(list->elements.begin(), list->elements.end(), [](const Value& a, const Value& b){
						return std::visit(overload{
							[](double da, double db) { return da < db; },
							[](auto const&, auto const&) -> bool { throw std::runtime_error("sort() comparison error"); }
						}, a, b);
					});
				} else {
					std::sort(list->elements.begin(), list->elements.end(), [](const Value& a, const Value& b){
						return std::visit(overload{
							[](const std::string& sa, const std::string& sb) { return sa < sb; },
							[](auto const&, auto const&) -> bool { throw std::runtime_error("sort() comparison error"); }
						}, a, b);
					});
				}
				return nullptr;
			},
			[](auto const&) -> Value { throw std::runtime_error("sort() argument must be a list"); }
		}, args[0]);
	});

	interpreter.registerFunction("round", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("round() takes exactly 1 argument");
		return std::visit(overload{
			[](double d) -> Value { return std::round(d); },
			[](auto const&) -> Value { throw std::runtime_error("round() argument must be a number"); }
		}, args[0]);
	});

	interpreter.registerFunction("typeof", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("typeof() takes exactly 1 argument");
		return std::visit(overload{
			[](double) -> Value { return std::string("number"); },
			[](const std::string&) -> Value { return std::string("string"); },
			[](bool) -> Value { return std::string("bool"); },
			[](const std::shared_ptr<ValueList>&) -> Value { return std::string("list"); },
			[](const std::shared_ptr<UserFunction>&) -> Value { return std::string("function"); },
			[](const std::shared_ptr<UserType>&) -> Value { return std::string("type"); },
			[](const std::shared_ptr<UserObject>& obj) -> Value {
				if (!obj || !obj->type) return std::string("object");
				return obj->type->name;
			},
			[](std::nullptr_t) -> Value { return std::string("nil"); },
			[](auto const&) -> Value { return std::string("unknown"); }
		}, args[0]);
	});

	static bool rnd_seeded = false;
	interpreter.registerFunction("rnd", [](const std::vector<Value>& args) -> Value {
		if (args.size() != 1) throw std::runtime_error("rnd(n) takes exactly 1 numeric argument");
		return std::visit(overload{
			[&](double dn) -> Value {
				int n = static_cast<int>(dn);
				if (n <= 0) throw std::runtime_error("rnd(n): n must be > 0");
				if (!rnd_seeded) {
					std::srand(static_cast<unsigned int>(std::time(nullptr)));
					rnd_seeded = true;
				}
				int r = std::rand();
				return static_cast<double>(r % n);
			},
			[](auto const&) -> Value { throw std::runtime_error("rnd(n) takes exactly 1 numeric argument"); }
		}, args[0]);
	});

	interpreter.registerFunction("stacktrace", [&interpreter](const std::vector<Value>& args) -> Value {
		if (!args.empty()) throw std::runtime_error("stacktrace() takes no arguments");
		const auto &cs = interpreter.getCallStack();
		std::string out;
		for (size_t i = 0; i < cs.size(); ++i) {
			if (i) out += " -> ";
			out += cs[i];
		}
		return out;
	});
}