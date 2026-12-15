#include "library.h"
#include "gfx.h"
#include "platform.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <thread>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#include "stb_image.h"

Matrix Matrix::operator*(const Matrix &m) const {
	Matrix r;
	r.a = a * m.a + c * m.b;
	r.b = b * m.a + d * m.b;
	r.c = a * m.c + c * m.d;
	r.d = b * m.c + d * m.d;
	r.tx = a * m.tx + c * m.ty + tx;
	r.ty = b * m.tx + d * m.ty + ty;
	return r;
}

Matrix Matrix::inverse() const {
	Matrix r;
	float det = a * d - b * c;
	if (det == 0) return r;
	float id = 1.0f / det;
	r.a = d * id;
	r.b = -b * id;
	r.c = -c * id;
	r.d = a * id;
	r.tx = -(r.a * tx + r.c * ty);
	r.ty = -(r.b * tx + r.d * ty);
	return r;
}

bool decode_png(const std::vector<uint8_t> &file, int &w, int &h, std::vector<uint8_t> &rgba) {
	int n = 0;
	unsigned char *px = stbi_load_from_memory(file.data(), (int)file.size(), &w, &h, &n, 4);
	if (!px) return false;
	rgba.assign(px, px + (size_t)w * h * 4);
	stbi_image_free(px);
	return true;
}

bool load_png(const std::string &path, int &w, int &h, std::vector<uint8_t> &rgba) {
	std::vector<uint8_t> file;
	return plat::read_file(path, file) && decode_png(file, w, h, rgba);
}

static std::vector<std::string> split(const std::string &s) {
	std::vector<std::string> out;
	std::istringstream is(s);
	std::string t;
	while (is >> t) out.push_back(t);
	return out;
}

bool Library::load(const std::string &dir) {
	unload();
	dir_ = dir;
	std::vector<uint8_t> text;
	if (!plat::read_file(dir + "/scene.txt", text)) {
		plat::log("library: no %s/scene.txt", dir.c_str());
		return false;
	}
	std::string all(text.begin(), text.end());
	std::istringstream lines(all);
	std::string line;
	int pages = 0, page_size = 2048;
	Symbol *cur = nullptr;
	int frame_hint = 0;
	struct ImgKey { int cid, frame; Image *img; };
	std::vector<ImgKey> imgs;
	while (std::getline(lines, line)) {
		auto f = split(line);
		if (f.empty()) continue;
		if (f[0] == "PAGES") {
			pages = atoi(f[1].c_str());
			page_size = atoi(f[2].c_str());
		} else if (f[0] == "IMG") {
			auto im = std::make_unique<Image>();
			int cid = atoi(f[1].c_str()), frame = atoi(f[2].c_str());
			im->page = atoi(f[3].c_str());
			im->px = atoi(f[4].c_str());
			im->py = atoi(f[5].c_str());
			im->pw = atoi(f[6].c_str());
			im->ph = atoi(f[7].c_str());
			im->ox = (float)atof(f[8].c_str());
			im->oy = (float)atof(f[9].c_str());
			im->zoom = (float)atof(f[10].c_str());
			// texture coordinates once the page's size is known (pages of big images have their own)
			imgs.push_back({cid, frame, im.get()});
			images_.push_back(std::move(im));
		} else if (f[0] == "SYM") {
			Symbol &s = symbols_[atoi(f[1].c_str())];
			s.id = atoi(f[1].c_str());
			s.container = f[2] == "C";
			s.frames = atoi(f[3].c_str());
			s.bounds = {(float)atof(f[4].c_str()), (float)atof(f[5].c_str()), (float)atof(f[6].c_str()), (float)atof(f[7].c_str())};
			s.cls = f[8] == "-" ? "" : f[8];
			if (!s.cls.empty()) classes_[s.cls] = s.id;
			s.images.assign(s.frames, nullptr);
			if (s.container) s.display.resize(s.frames);
			s.labels.resize(s.frames);
			cur = &s;
		} else if (f[0] == "FRAME" && cur) {
			int fi = atoi(f[1].c_str());
			// (a label can have spaces, as Red Ball 3's "up start")
			std::string label = f.size() > 2 ? f[2] : "-";
			for (size_t i = 3; i < f.size(); i++) label += " " + f[i];
			if (fi < (int)cur->labels.size()) cur->labels[fi] = label == "-" ? "" : label;
		} else if (f[0] == "CHILD" && cur && cur->container && f.size() >= 12) {
			Placement p;
			p.depth = atoi(f[1].c_str());
			p.character = atoi(f[2].c_str());
			p.ratio = atoi(f[3].c_str());
			p.m.a = (float)atof(f[4].c_str());
			p.m.b = (float)atof(f[5].c_str());
			p.m.c = (float)atof(f[6].c_str());
			p.m.d = (float)atof(f[7].c_str());
			p.m.tx = (float)atof(f[8].c_str());
			p.m.ty = (float)atof(f[9].c_str());
			p.name = f[10] == "-" ? "" : f[10];
			if (f[11] != "-") {
				int v[8] = {256, 256, 256, 256, 0, 0, 0, 0};
				sscanf(f[11].c_str(), "%d,%d,%d,%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5], &v[6], &v[7]);
				p.has_cx = true;
				for (int i = 0; i < 4; i++) {
					p.mul[i] = v[i] / 256.0f;
					p.add[i] = v[4 + i] / 255.0f;
				}
			}
			// the last FRAME line names the frame these belong to
			if (frame_hint < (int)cur->display.size()) cur->display[frame_hint].push_back(p);
		} else if (f[0] == "MASK" && f.size() >= 8) {
			// MASK sym depth clip x0 y0 x1 y1 (after the symbols)
			auto it = symbols_.find(atoi(f[1].c_str()));
			if (it != symbols_.end())
				it->second.masks.push_back({atoi(f[2].c_str()), atoi(f[3].c_str()),
					{(float)atof(f[4].c_str()), (float)atof(f[5].c_str()), (float)atof(f[6].c_str()), (float)atof(f[7].c_str())}});
		} else if (f[0] == "CLASS") {
			classes_[f[1]] = atoi(f[2].c_str());
		}
		if (f[0] == "FRAME") frame_hint = atoi(f[1].c_str());
		if (f[0] == "SYM") frame_hint = 0;
	}
	// attach images to symbols
	for (auto &k : imgs) {
		auto it = symbols_.find(k.cid);
		if (it == symbols_.end()) continue;
		Symbol &s = it->second;
		if (k.frame < (int)s.images.size()) s.images[k.frame] = k.img;
		s.ratio_images[k.frame] = k.img;
	}
	// pages: decoding the PNGs is most of the time a game takes to start, so they're decoded a few at a time on
	// as many threads (on the Xbox each on a core of its own), and turned into textures here as each batch is done.
	// A batch at a time keeps the decoded pages in memory to a few.
	struct Decoded {
		int w = 0, h = 0;
		std::vector<uint8_t> px;
		bool ok = false;
	};
	const int kWorkers = 3;
	for (int first = 0; first < pages; first += kWorkers) {
		int n = std::min(kWorkers, pages - first);
		std::vector<Decoded> batch(n);
		// the files are read here, one after another (the disk is no faster in parallel); only the decoding is
		// spread
		std::vector<std::vector<uint8_t>> files(n);
		for (int k = 0; k < n; k++) {
			char name[64];
			snprintf(name, sizeof name, "/atlas%d.png", first + k);
			plat::read_file(dir + name, files[k]);
		}
		auto decode = [&](int k) {
			batch[k].ok = !files[k].empty() && decode_png(files[k], batch[k].w, batch[k].h, batch[k].px);
			files[k] = std::vector<uint8_t>();
		};
		std::vector<std::thread> threads;
		for (int k = 1; k < n; k++)
			threads.emplace_back([&, k] {
				plat::use_core(k);
				decode(k);
			});
		decode(0);
		for (auto &t : threads) t.join();
		for (int k = 0; k < n; k++) {
			int p = first + k, w = batch[k].w, h = batch[k].h;
			const std::vector<uint8_t> &px = batch[k].px;
			if (!batch[k].ok) {
				plat::log("library: can't read %s/atlas%d.png", dir.c_str(), p);
				textures_.push_back(0);
				continue;
			}
			for (auto &ik : imgs) {
				Image *im = ik.img;
				if (im->page != p) continue;
				im->u0 = im->px / (float)w;
				im->v0 = im->py / (float)h;
				im->u1 = (im->px + im->pw) / (float)w;
				im->v1 = (im->py + im->ph) / (float)h;
				// alpha masks of small images, for hit tests against the shape
				if ((size_t)im->pw * im->ph > 300 * 300) continue;
				im->mask.resize((size_t)im->pw * im->ph);
				for (int y = 0; y < im->ph; y++)
					for (int x = 0; x < im->pw; x++)
						im->mask[(size_t)y * im->pw + x] = px[((size_t)(im->py + y) * w + im->px + x) * 4 + 3];
			}
			textures_.push_back(gfx::create_texture(w, h, px.data()));
			batch[k].px = std::vector<uint8_t>(); // free it before the next batch
		}
	}
	load_texts();
	plat::log("library %s: %d symbols, %d images, %d pages", dir.c_str(), (int)symbols_.size(), (int)images_.size(), pages);
	return true;
}

// TEXT id align size leading x0 y0 x1 y1 rrggbb wrap, then "pt ...", "en ...", "es ..." lines
void Library::load_texts() {
	std::vector<uint8_t> data;
	has_font_ = plat::read_file(dir_ + "/textfont.txt", data) && font_.load(dir_ + "/textfont");
	if (!plat::read_file(dir_ + "/texts.txt", data)) return;
	std::istringstream lines(std::string(data.begin(), data.end()));
	std::string line;
	TextField *cur = nullptr;
	static const char *langs[3] = {"pt ", "en ", "es "};
	while (std::getline(lines, line)) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.compare(0, 5, "TEXT ") == 0) {
			TextField t;
			int id, wrap, fit = 0;
			unsigned rgb;
			if (sscanf(line.c_str() + 5, "%d %d %f %f %f %f %f %f %x %d %d", &id, &t.align, &t.size, &t.leading, &t.box.x0,
					&t.box.y0, &t.box.x1, &t.box.y1, &rgb, &wrap, &fit) < 10) {
				cur = nullptr;
				continue;
			}
			t.rgb = rgb;
			t.wrap = wrap != 0;
			t.fit = fit != 0;
			cur = &(texts_[id] = t);
			continue;
		}
		for (int l = 0; l < 3 && cur; l++) {
			if (line.compare(0, 3, langs[l]) != 0) continue;
			std::string s = line.substr(3);
			for (size_t p; (p = s.find("\\n")) != std::string::npos;) s.replace(p, 2, "\n");
			cur->has[l] = true;
			cur->text[l] = s;
		}
	}
}

void Library::unload() {
	for (int t : textures_)
		if (t) gfx::destroy_texture(t);
	textures_.clear();
	images_.clear();
	symbols_.clear();
	classes_.clear();
	texts_.clear();
	if (has_font_) font_.unload();
	has_font_ = false;
}

Symbol *Library::symbol(int id) {
	auto it = symbols_.find(id);
	return it == symbols_.end() ? nullptr : &it->second;
}

Symbol *Library::by_class(const std::string &cls) {
	auto it = classes_.find(cls);
	return it == classes_.end() ? nullptr : symbol(it->second);
}
