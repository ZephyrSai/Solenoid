// Solenoid - draws one frame. The stage fills in a Scene and the game writes its words; the renderer turns them into light.
#pragma once
#include "mesh.hpp"

namespace sol {

enum class Font : uint8_t { Thin, Label, Digits };
struct Scene { Uni u{}; std::vector<Piece> pieces; std::vector<LampQ> lamps; std::vector<Burst> bursts; std::vector<Crowd> crowds; };
struct Renderer {
    virtual ~Renderer() = default; static std::unique_ptr<Renderer> make(void* device, const std::string& lib);
    virtual void configure(int w, int h, bool hdr, float peak, const Settings& s) = 0;
    virtual void load(int table) = 0; virtual bool ready(int table) const = 0; virtual const Mesh* use(int table) = 0;        // getting a table ready takes under a second and happens beside the game
    virtual float width() const = 0;                    // of a page that is 720 high
    virtual void begin() = 0; Scene scene;
    // The page on top: x to the right and y down, 720 high.
    virtual float text(Font f, float size, float x, float y, const std::string& s, Col c, float align = 0, float track = 0) = 0; virtual float measure(Font f, float size, const std::string& s, float track = 0) = 0;
    virtual void quad(V2 a, V2 b, V2 c, V2 d, Col ca, Col cb) = 0; virtual void rect(float x, float y, float w, float h, Col c) = 0; virtual void line(V2 a, V2 b, float w, Col c) = 0;
    virtual void glass(float x, float y, float w, float h, float corner, float much, int kind = 0) = 0;        // under all words, in the order they are given
    virtual void dots(const uint32_t* px, int w, int h) = 0;        // the picture on the dot display; shown by a pane of kind 3
    // Over the table, turned to the eye. Inches.
    virtual void word(Font f, float size, V3 at, const std::string& s, Col c, float track = 0) = 0; virtual void streak(V3 a, V3 b, float wide, Col c, float ca, float cb) = 0;
    virtual void draw(void* drawable, void* texture) = 0; double gpuMs = 0;
};

} // namespace sol
