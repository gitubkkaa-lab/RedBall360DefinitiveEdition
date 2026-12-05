// The loose arrays Red Ball 2's level code passes around (bodyParams, geomParams, a controller's params), as
// ActionScript has them: numbers, booleans, nested arrays, clips and bodies, and "undefined" past the end.
#pragma once
#include <utility>
#include <vector>

class DisplayObject;
class b2Body;

namespace rb2 {

struct V {
	enum Kind { UNDEF, NUM, BOOL, ARR, CLIP, BODY };
	Kind k = UNDEF;
	double n = 0;
	void *p = nullptr;
	std::vector<V> a;

	V() {}
	V(double x) : k(NUM), n(x) {}
	V(int x) : k(NUM), n(x) {}
	V(bool b) : k(BOOL), n(b ? 1 : 0) {}
	V(DisplayObject *c) : k(CLIP), p(c) {}
	V(b2Body *b) : k(BODY), p(b) {}
	static V arr() {
		V v;
		v.k = ARR;
		return v;
	}

	bool is_arr() const { return k == ARR; }
	bool undef() const { return k == UNDEF; }
	double num() const { return k == NUM || k == BOOL ? n : 0; }
	bool truthy() const { return (k == NUM || k == BOOL) ? n != 0 : k != UNDEF; }
	int size() const { return k == ARR ? (int)a.size() : 0; }
	DisplayObject *clip() const { return k == CLIP ? (DisplayObject *)p : nullptr; }
	b2Body *body() const { return k == BODY ? (b2Body *)p : nullptr; }
	const V &operator[](int i) const {
		static const V none;
		return k == ARR && i >= 0 && i < (int)a.size() ? a[i] : none;
	}
	// writing past the end grows the array, as in ActionScript
	V &at(int i) {
		if (k != ARR) {
			k = ARR;
			a.clear();
		}
		if (i >= (int)a.size()) a.resize(i + 1);
		return a[i];
	}
};

// An array: A(1, 2, A(3, 4)). (Not V{...}: compilers disagree on what V{v} with one V makes.)
template <class... T> V A(T &&...xs) {
	V v = V::arr();
	v.a.reserve(sizeof...(xs));
	(v.a.push_back(V(std::forward<T>(xs))), ...);
	return v;
}

} // namespace rb2
