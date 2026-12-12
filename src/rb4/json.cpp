#include "json.h"
#include <cstdlib>
#include <cstring>

namespace rb4 {

const Json &Json::null() {
	static Json n;
	return n;
}

const Json &Json::operator[](const char *k) const {
	if (type != OBJ) return null();
	for (auto &kv : obj)
		if (kv.first == k) return kv.second;
	return null();
}

bool Json::has(const char *k) const {
	if (type != OBJ) return false;
	for (auto &kv : obj)
		if (kv.first == k) return true;
	return false;
}

namespace {

struct Parser {
	const char *p, *end;
	void ws() {
		while (p < end && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
	}
	static void utf8(std::string &s, unsigned c) {
		if (c < 0x80) s += (char)c;
		else if (c < 0x800) {
			s += (char)(0xC0 | (c >> 6));
			s += (char)(0x80 | (c & 63));
		} else {
			s += (char)(0xE0 | (c >> 12));
			s += (char)(0x80 | ((c >> 6) & 63));
			s += (char)(0x80 | (c & 63));
		}
	}
	bool string(std::string &s) {
		if (p >= end || *p != '"') return false;
		p++;
		while (p < end && *p != '"') {
			if (*p == '\\' && p + 1 < end) {
				p++;
				char e = *p++;
				switch (e) {
				case 'n': s += '\n'; break;
				case 't': s += '\t'; break;
				case 'r': s += '\r'; break;
				case 'b': s += '\b'; break;
				case 'f': s += '\f'; break;
				case 'u':
					if (p + 4 <= end) {
						char h[5] = {p[0], p[1], p[2], p[3], 0};
						utf8(s, (unsigned)strtoul(h, nullptr, 16));
						p += 4;
					}
					break;
				default: s += e;
				}
			} else
				s += *p++;
		}
		if (p >= end) return false;
		p++;
		return true;
	}
	bool value(Json &v) {
		ws();
		if (p >= end) return false;
		char c = *p;
		if (c == '{') {
			v.type = Json::OBJ;
			p++;
			ws();
			if (p < end && *p == '}') {
				p++;
				return true;
			}
			while (true) {
				ws();
				std::string k;
				if (!string(k)) return false;
				ws();
				if (p >= end || *p != ':') return false;
				p++;
				v.obj.emplace_back(std::move(k), Json());
				if (!value(v.obj.back().second)) return false;
				ws();
				if (p < end && *p == ',') {
					p++;
					continue;
				}
				if (p < end && *p == '}') {
					p++;
					return true;
				}
				return false;
			}
		}
		if (c == '[') {
			v.type = Json::ARR;
			p++;
			ws();
			if (p < end && *p == ']') {
				p++;
				return true;
			}
			while (true) {
				v.arr.emplace_back();
				if (!value(v.arr.back())) return false;
				ws();
				if (p < end && *p == ',') {
					p++;
					continue;
				}
				if (p < end && *p == ']') {
					p++;
					return true;
				}
				return false;
			}
		}
		if (c == '"') {
			v.type = Json::STR;
			return string(v.str);
		}
		if (c == 't' && end - p >= 4 && !strncmp(p, "true", 4)) {
			v.type = Json::BOOL;
			v.num = 1;
			p += 4;
			return true;
		}
		if (c == 'f' && end - p >= 5 && !strncmp(p, "false", 5)) {
			v.type = Json::BOOL;
			v.num = 0;
			p += 5;
			return true;
		}
		if (c == 'n' && end - p >= 4 && !strncmp(p, "null", 4)) {
			v.type = Json::NUL;
			p += 4;
			return true;
		}
		char *e = nullptr;
		v.num = strtod(p, &e);
		if (e == p) return false;
		v.type = Json::NUM;
		p = e;
		return true;
	}
};

} // namespace

bool Json::parse(const std::string &text, Json &out) {
	Parser ps{text.data(), text.data() + text.size()};
	out = Json();
	return ps.value(out);
}

} // namespace rb4
