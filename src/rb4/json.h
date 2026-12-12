// A small JSON reader for Red Ball 4's level files (tools/rb4/convert.py writes them): a tree of values.
#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace rb4 {

struct Json {
	enum Type { NUL, BOOL, NUM, STR, ARR, OBJ };
	Type type = NUL;
	double num = 0;
	std::string str;
	std::vector<Json> arr;
	std::vector<std::pair<std::string, Json>> obj; // in the file's order

	bool is_null() const { return type == NUL; }
	bool is_obj() const { return type == OBJ; }
	bool is_arr() const { return type == ARR; }
	bool is_num() const { return type == NUM || type == BOOL; }
	size_t size() const { return type == ARR ? arr.size() : type == OBJ ? obj.size() : 0; }
	const Json &operator[](size_t i) const { return i < arr.size() ? arr[i] : null(); }
	const Json &operator[](const char *k) const;
	const Json &operator[](const std::string &k) const { return (*this)[k.c_str()]; }
	bool has(const char *k) const;
	float f(float d = 0) const { return is_num() ? (float)num : d; }
	int i(int d = 0) const { return is_num() ? (int)num : d; }
	bool b(bool d = false) const { return is_num() ? num != 0 : d; }
	const std::string &s() const { return str; }
	// a field of an object, as a number (d when missing)
	float f(const char *k, float d) const { return (*this)[k].f(d); }
	int i(const char *k, int d) const { return (*this)[k].i(d); }

	static const Json &null();
	static bool parse(const std::string &text, Json &out);
};

} // namespace rb4
