#define ASIO_NO_SSL
#define ASIO_STANDALONE
#define _CRT_SECURE_NO_WARNINGS
#include "include/crow_all.h"
#include "UserService.h"
#include "ArtworkService.h"
#include "TagService.h"

#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <vector>

#ifdef _WIN32
  #define strcasecmp _stricmp
#endif

static UserService       uSvc;
static ArtworkService    aSvc;
static CollectionService colSvc;
static TagService        tSvc(aSvc);

static std::string esc(const char* s) {
    std::string r;
    for (int i = 0; s[i]; i++) {
        if      (s[i] == '"')  r += "\\\"";
        else if (s[i] == '\\') r += "\\\\";
        else if (s[i] == '\n') r += "\\n";
        else if (s[i] == '\r') r += "\\r";
        else r += s[i];
    }
    return r;
}

static std::string userJson(const User& u) {
    std::ostringstream o;
    o << "{\"id\":"           << u.id
      << ",\"username\":\""   << esc(u.username)   << "\""
      << ",\"email\":\""      << esc(u.email)      << "\""
      << ",\"bio\":\""        << esc(u.bio)        << "\""
      << ",\"avatar\":\""     << esc(u.avatar)     << "\""
      << ",\"role\":\""       << esc(u.role)       << "\""
      << ",\"created_at\":\"" << esc(u.created_at) << "\"}";
    return o.str();
}

static std::string artJson(const Artwork& a) {
    std::ostringstream o;
    o << "{\"id\":"              << a.id
      << ",\"user_id\":"         << a.user_id
      << ",\"author_name\":\""   << esc(a.author_name)  << "\""
      << ",\"title\":\""         << esc(a.title)        << "\""
      << ",\"description\":\""   << esc(a.description)  << "\""
      << ",\"image_url\":\""     << esc(a.image_url)    << "\""
      << ",\"category\":\""      << esc(a.category)     << "\""
      << ",\"tags\":\""          << esc(a.tags)         << "\""
      << ",\"likes_count\":"     << a.likes_count
      << ",\"comments_count\":"  << a.comments_count
      << ",\"is_draft\":"        << (a.is_draft ? "true" : "false")
      << ",\"created_at\":\""    << esc(a.created_at)   << "\"}";
    return o.str();
}

static std::string commentJson(const Comment& c) {
    std::ostringstream o;
    o << "{\"id\":"           << c.id
      << ",\"user_id\":"      << c.user_id
      << ",\"artwork_id\":"   << c.artwork_id
      << ",\"username\":\""   << esc(c.username)   << "\""
      << ",\"content\":\""    << esc(c.content)    << "\""
      << ",\"created_at\":\"" << esc(c.created_at) << "\"}";
    return o.str();
}

static std::string colJson(const Collection& c) {
    std::ostringstream o;
    o << "{\"id\":"            << c.id
      << ",\"user_id\":"       << c.user_id
      << ",\"title\":\""       << esc(c.title)       << "\""
      << ",\"description\":\"" << esc(c.description) << "\""
      << ",\"is_private\":"    << (c.is_private ? "true" : "false")
      << ",\"created_at\":\""  << esc(c.created_at)  << "\"}";
    return o.str();
}

static std::string err(const char* msg) {
    return std::string("{\"error\":\"") + msg + "\"}";
}

static std::string normalizeTags(const std::string& raw, std::string& errOut) {
    errOut = "";
    if (raw.empty()) return "";

    std::vector<std::string> tags;
    std::istringstream ss(raw);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        // trim
        size_t a = tok.find_first_not_of(" \t\r\n");
        size_t b = tok.find_last_not_of(" \t\r\n");
        if (a == std::string::npos) continue; 
        tok = tok.substr(a, b - a + 1);
        if (tok.empty()) continue;
        if (tok.size() > 32) {
            errOut = "Each tag must be 32 characters or less";
            return "";
        }
        for (char ch : tok) {
            if (!isalnum((unsigned char)ch) && ch != ' ' && ch != '-' && ch != '_') {
                errOut = "Tags can only contain letters, numbers, spaces, hyphens";
                return "";
            }
        }
        tags.push_back(tok);
    }
    if (tags.size() > 10) {
        errOut = "Maximum 10 tags allowed";
        return "";
    }
    std::string result;
    for (size_t i = 0; i < tags.size(); i++) {
        if (i) result += ",";
        result += tags[i];
    }
    return result;
}

static crow::response cors(int code, const std::string& body,
                            const std::string& ct = "application/json") {
    crow::response res(code, body);
    res.add_header("Content-Type", ct);
    res.add_header("Access-Control-Allow-Origin",  "*");
    res.add_header("Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS");
    res.add_header("Access-Control-Allow-Headers", "Content-Type,X-User-Id");
    return res;
}

static int getUid(const crow::request& req) {
    auto h = req.get_header_value("X-User-Id");
    if (h.empty()) return 0;
    try { return std::stoi(h); } catch (...) { return 0; }
}

static std::string g_baseDir;

static crow::response staticFile(const std::string& relPath, const std::string& ct) {
    std::string fullPath = g_baseDir + relPath;
    std::ifstream f(fullPath, std::ios::binary);
    if (!f) {
        f.open(relPath, std::ios::binary);
        if (!f) return crow::response(404, "Not found: " + relPath);
    }
    std::string body((std::istreambuf_iterator<char>(f)),
                      std::istreambuf_iterator<char>());
    crow::response res(body);
    res.set_header("Content-Type", ct);
    return res;
}

static std::string getParam(const crow::multipart::message& msg,
                             const std::string& name) {
    for (auto& p : msg.parts) {
        auto it = p.headers.find("Content-Disposition");
        if (it == p.headers.end()) continue;
        auto nit = it->second.params.find("name");
        if (nit == it->second.params.end()) continue;
        if (nit->second == name) return p.body;
    }
    return "";
}

static std::string saveFile(const crow::multipart::message& msg,
                             const std::string& fieldName) {
    for (auto& p : msg.parts) {
        auto it   = p.headers.find("Content-Disposition");
        if (it == p.headers.end()) continue;
        auto nit  = it->second.params.find("name");
        auto fnit = it->second.params.find("filename");
        if (nit  == it->second.params.end()) continue;
        if (fnit == it->second.params.end()) continue;
        if (nit->second != fieldName) continue;
        std::string orig = fnit->second;
        if (orig.empty()) continue;

        std::string safeName;
        for (char ch : orig) {
            if (ch == '/' || ch == '\\' || ch == ':') safeName += '_';
            else safeName += ch;
        }
        std::string fn = std::to_string(time(nullptr)) + "_" + safeName;
        std::string uploadPath = g_baseDir + "uploads/" + fn;

        std::ofstream of(uploadPath, std::ios::binary);
        if (!of) {
            of.open("uploads/" + fn, std::ios::binary);
        }
        of.write(p.body.data(), (std::streamsize)p.body.size());
        return fn;
    }
    return "";
}

static std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    return (a == std::string::npos) ? "" : s.substr(a, b - a + 1);
}

int main(int argc, char* argv[]) {
    if (argc > 0) {
        std::string exePath = argv[0];
        size_t pos = exePath.find_last_of("/\\");
        if (pos != std::string::npos)
            g_baseDir = exePath.substr(0, pos + 1);
        else
            g_baseDir = "";
    }

    std::string dataDir    = g_baseDir + "data";
    std::string uploadsDir = g_baseDir + "uploads";
    std::filesystem::create_directories(dataDir);
    std::filesystem::create_directories(uploadsDir);

    aSvc.init(g_baseDir);
    colSvc.init(g_baseDir);
    tSvc.init(g_baseDir);

    std::cout << "Base directory: " << (g_baseDir.empty() ? "(CWD)" : g_baseDir) << "\n";

    crow::SimpleApp app;

    CROW_ROUTE(app, "/")             ([]{ return staticFile("frontend/index.html",         "text/html"); });
    CROW_ROUTE(app, "/index.html")   ([]{ return staticFile("frontend/index.html",         "text/html"); });
    CROW_ROUTE(app, "/login.html")   ([]{ return staticFile("frontend/login.html",         "text/html"); });
    CROW_ROUTE(app, "/register.html")([]{ return staticFile("frontend/register.html",      "text/html"); });
    CROW_ROUTE(app, "/profile.html") ([]{ return staticFile("frontend/profile.html",       "text/html"); });
    CROW_ROUTE(app, "/upload.html")  ([]{ return staticFile("frontend/upload.html",        "text/html"); });
    CROW_ROUTE(app, "/collections.html")([]{ return staticFile("frontend/collection.html","text/html"); });
    CROW_ROUTE(app, "/admin.html")   ([]{ return staticFile("frontend/admin.html",         "text/html"); });
    CROW_ROUTE(app, "/edit.html")    ([]{ return staticFile("frontend/edit.html",          "text/html"); });

    CROW_ROUTE(app, "/css/style.css")([]{ return staticFile("css/style.css", "text/css"); });
    CROW_ROUTE(app, "/js/app.js")    ([]{ return staticFile("js/app.js",     "application/javascript"); });

    CROW_ROUTE(app, "/uploads/<string>")
    ([](const crow::request&, std::string fn) {
        if (fn.find("..") != std::string::npos || fn.find('/') != std::string::npos)
            return crow::response(400, "Bad filename");
        std::string ext = fn.size() > 4 ? fn.substr(fn.size() - 4) : "";
        std::string ct  = (ext == ".png")  ? "image/png"  :
                          (ext == ".gif")  ? "image/gif"  :
                          (ext == ".webp") ? "image/webp" : "image/jpeg";
        return staticFile("uploads/" + fn, ct);
    });

    CROW_ROUTE(app, "/api/<path>").methods("OPTIONS"_method)(
        [](const crow::request&, std::string){ return cors(200, ""); });

    CROW_ROUTE(app, "/api/register").methods("POST"_method)(
        [](const crow::request& req) {
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            std::string username = trim(std::string(b["username"].s()));
            std::string email    = trim(std::string(b["email"].s()));
            std::string password = std::string(b["password"].s());
            if (username.empty() || username.size() < 2)
                return cors(400, err("Username must be at least 2 characters"));
            if (email.empty() || email.find('@') == std::string::npos)
                return cors(400, err("Invalid email"));
            if (password.size() < 6)
                return cors(400, err("Password must be at least 6 characters"));
            User result;
            if (!uSvc.registerUser(username.c_str(), email.c_str(), password.c_str(), result))
                return cors(409, err("Email already used"));
            return cors(201, userJson(result));
        });

    CROW_ROUTE(app, "/api/login").methods("POST"_method)(
        [](const crow::request& req) {
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            std::string email    = trim(std::string(b["email"].s()));
            std::string password = std::string(b["password"].s());
            if (email.empty() || password.empty())
                return cors(400, err("Email and password required"));
            User result;
            if (!uSvc.login(email.c_str(), password.c_str(), result))
                return cors(401, err("Invalid credentials or account blocked"));
            return cors(200, userJson(result));
        });

    CROW_ROUTE(app, "/api/artworks").methods("GET"_method)(
        [](const crow::request& req) {
            std::string q        = req.url_params.get("q")        ? req.url_params.get("q")        : "";
            std::string tag      = req.url_params.get("tag")      ? req.url_params.get("tag")      : "";
            std::string category = req.url_params.get("category") ? req.url_params.get("category") : "";
            std::string drafts   = req.url_params.get("drafts")   ? req.url_params.get("drafts")   : "";

            tag  = trim(tag);
            q    = trim(q);

            std::vector<Artwork> arts(500); int cnt = 0;

            if (!tag.empty()) {
                cnt = tSvc.searchByTag(tag.c_str(), arts.data(), 500);
            } else if (!q.empty()) {
                cnt = aSvc.searchByTitle(q.c_str(), arts.data(), 500);
            } else {
                cnt = aSvc.getAll(arts.data(), 500);
            }

            if (!category.empty()) {
                int nc = 0;
                for (int i = 0; i < cnt; i++)
                    if (strcasecmp(arts[i].category, category.c_str()) == 0)
                        arts[nc++] = arts[i];
                cnt = nc;
            }

            if (drafts != "1") {
                int nc = 0;
                for (int i = 0; i < cnt; i++)
                    if (!arts[i].is_draft) arts[nc++] = arts[i];
                cnt = nc;
            }

            std::string res = "[";
            for (int i = 0; i < cnt; i++) { if (i) res += ","; res += artJson(arts[i]); }
            return cors(200, res + "]");
        });

    CROW_ROUTE(app, "/api/artworks/<int>").methods("GET"_method)(
        [](const crow::request&, int id) {
            Artwork a;
            if (!aSvc.getById(id, a)) return cors(404, err("Not found"));
            return cors(200, artJson(a));
        });

    CROW_ROUTE(app, "/api/artworks/user/<int>").methods("GET"_method)(
        [](const crow::request& req, int uid) {
            int requester = getUid(req);
            std::vector<Artwork> arts(500); int cnt = aSvc.getByUserId(uid, arts.data(), 500);
            std::string res = "[";
            int c = 0;
            for (int i = 0; i < cnt; i++) {
                if (arts[i].is_draft && requester != uid) continue;
                if (c++) res += ",";
                res += artJson(arts[i]);
            }
            return cors(200, res + "]");
        });

    CROW_ROUTE(app, "/api/artworks").methods("POST"_method)(
        [](const crow::request& req) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            User u;
            if (!uSvc.getProfile(uid, u)) return cors(404, err("User not found"));

            crow::multipart::message msg(req);
            std::string title    = trim(getParam(msg, "title"));
            std::string desc     = trim(getParam(msg, "description"));
            std::string category = trim(getParam(msg, "category"));
            std::string tagsRaw  = getParam(msg, "tags");
            std::string isDraftS = getParam(msg, "is_draft");
            bool isDraft = (isDraftS == "1" || isDraftS == "true");

            if (title.empty())
                return cors(400, err("Title is required"));
            if (title.size() > 255)
                return cors(400, err("Title must be 255 characters or less"));
            if (desc.size() > 2000)
                return cors(400, err("Description must be 2000 characters or less"));

            std::string tagErr;
            std::string tags = normalizeTags(tagsRaw, tagErr);
            if (!tagErr.empty()) return cors(400, err(tagErr.c_str()));

            std::string imgFn = saveFile(msg, "image");

            Artwork result;
            if (!aSvc.createArtwork(uid, u.username, title.c_str(), desc.c_str(),
                                     imgFn.c_str(), category.c_str(), tags.c_str(),
                                     isDraft, result))
                return cors(500, err("Failed to create"));
            if (!tags.empty()) tSvc.saveTags(tags);
            return cors(201, artJson(result));
        });

    CROW_ROUTE(app, "/api/artworks/<int>").methods("PUT"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            User u;
            if (!uSvc.getProfile(uid, u)) return cors(403, err("Forbidden"));
            Artwork a;
            if (!aSvc.getById(id, a)) return cors(404, err("Not found"));
            if (a.user_id != uid && strcmp(u.role, "admin") != 0)
                return cors(403, err("Forbidden"));

            crow::multipart::message msg(req);
            std::string title    = trim(getParam(msg, "title"));
            std::string desc     = trim(getParam(msg, "description"));
            std::string category = trim(getParam(msg, "category"));
            std::string tagsRaw  = getParam(msg, "tags");
            std::string newImg   = saveFile(msg, "image");
            std::string isDraftS = getParam(msg, "is_draft");

            if (title.empty())
                return cors(400, err("Title is required"));
            if (title.size() > 255)
                return cors(400, err("Title must be 255 characters or less"));
            if (desc.size() > 2000)
                return cors(400, err("Description must be 2000 characters or less"));

            std::string tagErr;
            std::string tags = normalizeTags(tagsRaw, tagErr);
            if (!tagErr.empty()) return cors(400, err(tagErr.c_str()));

            strncpy(a.title,       title.c_str(),    255); a.title[255]        = 0;
            strncpy(a.description, desc.c_str(),    2000); a.description[2000] = 0;
            strncpy(a.category,    category.c_str(),  49); a.category[49]      = 0;
            strncpy(a.tags,        tags.c_str(),     499); a.tags[499]         = 0;
            if (!newImg.empty()) {
                strncpy(a.image_url, newImg.c_str(), 255); a.image_url[255] = 0;
            }
            if (!isDraftS.empty())
                a.is_draft = (isDraftS == "1" || isDraftS == "true");

            if (!aSvc.updateArtwork(a)) return cors(500, err("Update failed"));
            if (!tags.empty()) tSvc.saveTags(tags);
            return cors(200, artJson(a));
        });

    CROW_ROUTE(app, "/api/artworks/<int>").methods("DELETE"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            User u;
            if (!uSvc.getProfile(uid, u)) return cors(403, err("Forbidden"));
            Artwork a;
            if (!aSvc.getById(id, a)) return cors(404, err("Not found"));
            if (a.user_id != uid && strcmp(u.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            aSvc.deleteArtwork(id);
            return cors(200, "{\"ok\":true}");
        });

    // ── POST /api/like/:id ────────────────────────────────────
    CROW_ROUTE(app, "/api/like/<int>").methods("POST"_method)(
        [](const crow::request& req, int artId) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            bool liked = false;
            if (!aSvc.toggleLike(uid, artId, liked))
                return cors(404, err("Not found"));
            return cors(200, liked ? "{\"liked\":true}" : "{\"liked\":false}");
        });

    // ── GET /api/liked/:artId/:uid ────────────────────────────
    CROW_ROUTE(app, "/api/liked/<int>/<int>").methods("GET"_method)(
        [](const crow::request&, int artId, int uid) {
            return cors(200, aSvc.isLiked(uid, artId)
                        ? "{\"liked\":true}" : "{\"liked\":false}");
        });

    // ── GET /api/comments/:artId ──────────────────────────────
    CROW_ROUTE(app, "/api/comments/<int>").methods("GET"_method)(
        [](const crow::request&, int artId) {
            std::vector<Comment> comments(200);
            int cnt = aSvc.getComments(artId, comments.data(), 200);
            std::string res = "[";
            for (int i = 0; i < cnt; i++) { if (i) res += ","; res += commentJson(comments[i]); }
            return cors(200, res + "]");
        });

    // ── POST /api/comments/:artId ─────────────────────────────
    CROW_ROUTE(app, "/api/comments/<int>").methods("POST"_method)(
        [](const crow::request& req, int artId) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            User u;
            if (!uSvc.getProfile(uid, u)) return cors(404, err("Not found"));
            std::string content = trim(std::string(b["content"].s()));
            if (content.empty())
                return cors(400, err("Comment cannot be empty"));
            if (content.size() > 1000)
                return cors(400, err("Comment too long (max 1000 chars)"));
            Comment result;
            if (!aSvc.addComment(uid, artId, u.username, content.c_str(), result))
                return cors(400, err("Failed to add comment"));
            return cors(201, commentJson(result));
        });

    // ── DELETE /api/comments/:id ──────────────────────────────
    CROW_ROUTE(app, "/api/comments/<int>").methods("DELETE"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            User u;
            if (!uSvc.getProfile(uid, u)) return cors(403, err("Forbidden"));
            Comment c;
            if (!aSvc.getCommentById(id, c)) return cors(404, err("Not found"));
            if (c.user_id != uid && strcmp(u.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            aSvc.deleteComment(id);
            return cors(200, "{\"ok\":true}");
        });

    // ── GET /api/profile/:id ──────────────────────────────────
    CROW_ROUTE(app, "/api/profile/<int>").methods("GET"_method)(
        [](const crow::request&, int id) {
            User u;
            if (!uSvc.getProfile(id, u)) return cors(404, err("Not found"));
            return cors(200, userJson(u));
        });

    // ── POST /api/profile/:id ─────────────────────────────────
    CROW_ROUTE(app, "/api/profile/<int>").methods("POST"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req);
            if (uid != id) return cors(403, err("Forbidden"));
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            std::string bio    = std::string(b["bio"].s());
            std::string avatar = std::string(b["avatar"].s());
            if (bio.size() > 500)
                return cors(400, err("Bio too long (max 500 chars)"));
            User result;
            uSvc.updateProfile(id, bio.c_str(), avatar.c_str(), result);
            return cors(200, userJson(result));
        });

    // ── POST /api/upload-avatar ───────────────────────────────
    CROW_ROUTE(app, "/api/upload-avatar").methods("POST"_method)(
        [](const crow::request& req) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            crow::multipart::message msg(req);
            std::string fn = saveFile(msg, "avatar");
            if (fn.empty()) return cors(400, err("No file"));
            User result;
            uSvc.updateProfile(uid, "", fn.c_str(), result);
            return cors(200, "{\"avatar\":\"" + fn + "\"}");
        });

    // ── GET /api/collections/:uid ─────────────────────────────
    CROW_ROUTE(app, "/api/collections/<int>").methods("GET"_method)(
        [](const crow::request& req, int uid) {
            int requester = getUid(req);
            std::vector<Collection> cols(100); int cnt = colSvc.getByUserId(uid, cols.data(), 100);
            std::string res = "[";
            int c = 0;
            for (int i = 0; i < cnt; i++) {
                if (cols[i].is_private && requester != uid) continue;
                if (c++) res += ",";
                res += colJson(cols[i]);
            }
            return cors(200, res + "]");
        });

    // ── POST /api/collections ─────────────────────────────────
    CROW_ROUTE(app, "/api/collections").methods("POST"_method)(
        [](const crow::request& req) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            std::string title = trim(std::string(b["title"].s()));
            std::string desc  = std::string(b["description"].s());
            bool priv = b.has("is_private") && (bool)b["is_private"];
            if (title.empty()) return cors(400, err("Title is required"));
            if (title.size() > 255) return cors(400, err("Title too long"));
            Collection result;
            if (!colSvc.createCollection(uid, title.c_str(), desc.c_str(), priv, result))
                return cors(500, err("Failed"));
            return cors(201, colJson(result));
        });

    // ── DELETE /api/collections/:id ───────────────────────────
    CROW_ROUTE(app, "/api/collections/<int>").methods("DELETE"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            Collection c;
            if (!colSvc.getById(id, c)) return cors(404, err("Not found"));
            if (c.user_id != uid) return cors(403, err("Forbidden"));
            colSvc.deleteCollection(id);
            return cors(200, "{\"ok\":true}");
        });

    // ── GET /api/tags ─────────────────────────────────────────
    CROW_ROUTE(app, "/api/tags").methods("GET"_method)(
        [](const crow::request&) {
            char tags[200][64]; int cnt = tSvc.getAllTags(tags, 200);
            std::string res = "[";
            for (int i = 0; i < cnt; i++) {
                if (i) res += ",";
                res += "\""; res += esc(tags[i]); res += "\"";
            }
            return cors(200, res + "]");
        });

    // ── ADMIN: GET /api/admin/users ───────────────────────────
    CROW_ROUTE(app, "/api/admin/users").methods("GET"_method)(
        [](const crow::request& req) {
            int uid = getUid(req); User me;
            if (!uSvc.getProfile(uid, me) || strcmp(me.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            std::vector<User> users(200); int cnt = uSvc.getAllUsers(users.data(), 200);
            std::string res = "[";
            for (int i = 0; i < cnt; i++) { if (i) res += ","; res += userJson(users[i]); }
            return cors(200, res + "]");
        });

    // ── ADMIN: POST /api/admin/block/:id ──────────────────────
    CROW_ROUTE(app, "/api/admin/block/<int>").methods("POST"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req); User me;
            if (!uSvc.getProfile(uid, me) || strcmp(me.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            uSvc.blockUser(id);
            return cors(200, "{\"ok\":true}");
        });

    // ── ADMIN: DELETE /api/admin/users/:id ────────────────────
    CROW_ROUTE(app, "/api/admin/users/<int>").methods("DELETE"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req); User me;
            if (!uSvc.getProfile(uid, me) || strcmp(me.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            uSvc.deleteUser(id);
            return cors(200, "{\"ok\":true}");
        });

    // ── ADMIN: DELETE /api/admin/artworks/:id ─────────────────
    CROW_ROUTE(app, "/api/admin/artworks/<int>").methods("DELETE"_method)(
        [](const crow::request& req, int id) {
            int uid = getUid(req); User me;
            if (!uSvc.getProfile(uid, me) || strcmp(me.role, "admin") != 0)
                return cors(403, err("Forbidden"));
            aSvc.deleteArtwork(id);
            return cors(200, "{\"ok\":true}");
        });


    // ── POST /api/collection-items ────────────────────────────────
    CROW_ROUTE(app, "/api/collection-items").methods("POST"_method)(
        [](const crow::request& req) {
            int uid = getUid(req);
            if (!uid) return cors(401, err("Unauthorized"));
            auto b = crow::json::load(req.body);
            if (!b) return cors(400, err("Bad JSON"));
            int colId = (int)b["collection_id"].i();
            int artId = (int)b["artwork_id"].i();
            if (!colId || !artId) return cors(400, err("Invalid ids"));

            Collection c;
            if (!colSvc.getById(colId, c)) return cors(404, err("Collection not found"));
            if (c.user_id != uid) return cors(403, err("Forbidden"));

            Artwork a;
            if (!aSvc.getById(artId, a)) return cors(404, err("Artwork not found"));

            std::string itemFile = g_baseDir + "data/col_items.txt";
            std::ifstream fin(itemFile);
            std::string line;
            while (std::getline(fin, line)) {
                if (line == std::to_string(colId) + ":" + std::to_string(artId))
                    return cors(200, "{\"ok\":true,\"duplicate\":true}");
            }
            fin.close();

            std::ofstream fout(itemFile, std::ios::app);
            if (!fout) return cors(500, err("Failed to save"));
            fout << colId << ":" << artId << "\n";
            return cors(201, "{\"ok\":true}");
        });

    CROW_ROUTE(app, "/api/collection-items/<int>").methods("GET"_method)(
        [](const crow::request& req, int colId) {
            int uid = getUid(req);
            Collection c;
            if (!colSvc.getById(colId, c)) return cors(404, err("Not found"));
            if (c.is_private && c.user_id != uid) return cors(403, err("Forbidden"));

            std::string itemFile = g_baseDir + "data/col_items.txt";
            std::ifstream fin(itemFile);
            if (!fin) return cors(200, "[]");

            std::vector<int> artIds;
            std::string line;
            while (std::getline(fin, line)) {
                auto pos = line.find(':');
                if (pos == std::string::npos) continue;
                int cid = std::stoi(line.substr(0, pos));
                int aid = std::stoi(line.substr(pos + 1));
                if (cid == colId) artIds.push_back(aid);
            }

            std::string res = "[";
            int cnt = 0;
            for (int aid : artIds) {
                Artwork a;
                if (!aSvc.getById(aid, a)) continue;
                if (cnt++) res += ",";
                res += artJson(a);
            }
            return cors(200, res + "]");
        });

    std::cout << "ArtGallery running -> http://localhost:8080\n";
    app.port(8080).multithreaded().run();
    return 0;
}
