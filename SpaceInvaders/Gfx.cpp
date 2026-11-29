#include "Gfx.h"
#include <raylib.h>
#include <rlgl.h>
#include <map>
#include <utility>

static_assert(sizeof(gfx::Color) == 4, "Image::data() e passado direto ao raylib como RGBA");
static_assert(int(gfx::Keyboard::Key::Space) == KEY_SPACE && int(gfx::Keyboard::Key::A) == KEY_A &&
              int(gfx::Keyboard::Key::D) == KEY_D && int(gfx::Keyboard::Key::L) == KEY_L &&
              int(gfx::Keyboard::Key::M) == KEY_M && int(gfx::Keyboard::Key::P) == KEY_P &&
              int(gfx::Keyboard::Key::R) == KEY_R && int(gfx::Keyboard::Key::Z) == KEY_Z &&
              int(gfx::Keyboard::Key::Escape) == KEY_ESCAPE && int(gfx::Keyboard::Key::Enter) == KEY_ENTER &&
              int(gfx::Keyboard::Key::Backspace) == KEY_BACKSPACE &&
              int(gfx::Keyboard::Key::Right) == KEY_RIGHT && int(gfx::Keyboard::Key::Left) == KEY_LEFT,
              "codigos de tecla diferentes dos do raylib");

namespace
{
    ::Color rl(gfx::Color c) { return {c.r, c.g, c.b, c.a}; }

    ::Texture2D rl(const gfx::Texture &t)
    {
        auto sz = t.getSize();
        return {t.id(), int(sz.x), int(sz.y), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
    }
}

namespace gfx
{
    // ---------- Texture ----------

    bool Texture::loadFromFile(const std::string &path)
    {
        if (!FileExists(path.c_str()))
            return false;
        ::Texture2D t = LoadTexture(path.c_str());
        if (t.id == 0)
            return false;
        m_id = t.id;
        m_w = unsigned(t.width);
        m_h = unsigned(t.height);
        return true;
    }

    bool Texture::loadFromImage(const Image &img)
    {
        auto sz = img.getSize();
        ::Image im{const_cast<Color *>(img.data()), int(sz.x), int(sz.y), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
        ::Texture2D t = LoadTextureFromImage(im);
        if (t.id == 0)
            return false;
        m_id = t.id;
        m_w = sz.x;
        m_h = sz.y;
        return true;
    }

    void Texture::setSmooth(bool smooth)
    {
        if (m_id)
            SetTextureFilter(rl(*this), smooth ? TEXTURE_FILTER_BILINEAR : TEXTURE_FILTER_POINT);
    }

    // ---------- Font / Text ----------

    struct FontCache
    {
        std::string path;
        std::map<unsigned, ::Font> bySize;

        // ponytail: um atlas por tamanho, carregado no primeiro uso e nunca liberado (o jogo usa ~17 tamanhos)
        const ::Font &get(unsigned size)
        {
            auto it = bySize.find(size);
            if (it != bySize.end())
                return it->second;
            ::Font f = LoadFontEx(path.c_str(), int(size), nullptr, 0);
            SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
            return bySize.emplace(size, f).first->second;
        }
    };

    bool Font::openFromFile(const std::string &path)
    {
        if (!FileExists(path.c_str()))
            return false;
        m_cache = std::make_shared<FontCache>();
        m_cache->path = path;
        return true;
    }

    FloatRect Text::getLocalBounds() const
    {
        const ::Font &f = m_font->cache().get(m_size);
        ::Vector2 sz = MeasureTextEx(f, m_str.c_str(), float(m_size), 0.f);
        return {{0.f, 0.f}, {sz.x, sz.y}};
    }

    void Text::draw() const
    {
        const ::Font &f = m_font->cache().get(m_size);
        Vector2f tl = topLeft();
        float size = float(m_size) * m_scale.y;

        // o raylib nao tem contorno de texto: desenha o texto deslocado em 8 direcoes por baixo
        if (m_thick > 0.f && m_outline.a > 0)
        {
            const float d = m_thick * m_scale.y, k = d * 0.7071f;
            const ::Vector2 offs[8] = {{d, 0}, {-d, 0}, {0, d}, {0, -d}, {k, k}, {-k, k}, {k, -k}, {-k, -k}};
            for (const auto &o : offs)
                DrawTextEx(f, m_str.c_str(), {tl.x + o.x, tl.y + o.y}, size, 0.f, rl(m_outline));
        }
        DrawTextEx(f, m_str.c_str(), {tl.x, tl.y}, size, 0.f, rl(m_fill));
    }

    // ---------- Sprite e formas ----------

    void Sprite::draw() const
    {
        if (!m_tex || m_tex->id() == 0)
            return;
        auto sz = m_tex->getSize();
        float w = float(sz.x), h = float(sz.y);
        DrawTexturePro(rl(*m_tex), {0.f, 0.f, w, h},
                       {m_pos.x, m_pos.y, w * m_scale.x, h * m_scale.y},
                       {m_origin.x * m_scale.x, m_origin.y * m_scale.y}, 0.f, rl(m_color));
    }

    void RectangleShape::draw() const
    {
        Vector2f tl = topLeft();
        ::Rectangle r{tl.x, tl.y, m_size.x * m_scale.x, m_size.y * m_scale.y};
        if (m_fill.a > 0)
            DrawRectangleRec(r, rl(m_fill));
        if (m_thick > 0.f && m_outline.a > 0) // como no SFML, o contorno fica do lado de fora
            DrawRectangleLinesEx({r.x - m_thick, r.y - m_thick, r.width + 2 * m_thick, r.height + 2 * m_thick},
                                 m_thick, rl(m_outline));
    }

    void CircleShape::draw() const
    {
        Vector2f tl = topLeft();
        float r = m_radius * m_scale.x;
        ::Vector2 c{tl.x + r, tl.y + r};
        if (m_fill.a > 0)
            DrawCircleV(c, r, rl(m_fill));
        if (m_thick > 0.f && m_outline.a > 0)
            DrawRing(c, r, r + m_thick, 0.f, 360.f, 48, rl(m_outline));
    }

    // ---------- Triangulos ----------

    void RenderTarget::draw(const VertexArray &va, const RenderStates &rs)
    {
        if (va.getVertexCount() > 0)
            draw(&va[0], va.getVertexCount(), PrimitiveType::Triangles, rs);
    }

    void RenderTarget::draw(const Vertex *v, std::size_t count, PrimitiveType, const RenderStates &rs)
    {
        const Texture *tex = rs.texture;
        float iw = 0.f, ih = 0.f;
        if (tex && tex->id())
        {
            iw = 1.f / float(tex->getSize().x);
            ih = 1.f / float(tex->getSize().y);
        }

        // Cada triangulo vai como um quad com o ultimo vertice repetido: no rlgl, trocar de
        // RL_QUADS (que o raylib usa nos sprites) para RL_TRIANGLES descarta a textura escolhida.
        rlSetTexture(tex && tex->id() ? tex->id() : rlGetTextureIdDefault());
        rlBegin(RL_QUADS);
        for (std::size_t i = 0; i + 2 < count; i += 3)
        {
            const Vertex *tri[4] = {&v[i], &v[i + 1], &v[i + 2], &v[i + 2]};
            // o raylib descarta triangulos no sentido horario (na tela, com y para baixo);
            // o codigo do jogo monta os quads nesse sentido, entao inverte quando preciso
            Vector2f a = tri[1]->position - tri[0]->position, b = tri[2]->position - tri[0]->position;
            if (a.x * b.y - a.y * b.x > 0.f)
                std::swap(tri[1], tri[2]), tri[3] = tri[2];
            for (const Vertex *p : tri)
            {
                rlColor4ub(p->color.r, p->color.g, p->color.b, p->color.a);
                rlTexCoord2f(p->texCoords.x * iw, p->texCoords.y * ih);
                rlVertex2f(p->position.x, p->position.y);
            }
        }
        rlEnd();
        rlSetTexture(0);
    }

    // ---------- Janela ----------

    Window::Window(unsigned width, unsigned height, const char *title)
        : m_w(float(width)), m_h(float(height)), m_view(getDefaultView())
    {
        SetConfigFlags(FLAG_VSYNC_HINT);
        InitWindow(int(width), int(height), title);
        SetExitKey(KEY_NULL); // ESC e do jogo (pausa), nao fecha a janela
#ifndef __EMSCRIPTEN__
        SetTargetFPS(60); // no browser quem dita o ritmo e o requestAnimationFrame
#endif
    }

    Window::~Window()
    {
        CloseWindow();
    }

    bool Window::isOpen() const
    {
        return !m_closed && !WindowShouldClose();
    }

    void Window::clear(Color c)
    {
        BeginDrawing();
        ClearBackground(rl(c));
        m_drawing = true;
        applyView();
    }

    void Window::display()
    {
        if (m_camera)
            EndMode2D();
        m_camera = false;
        EndDrawing();
        m_drawing = false;
    }

    void Window::setView(const View &v)
    {
        m_view = v;
        if (m_drawing)
            applyView();
    }

    void Window::applyView()
    {
        if (m_camera)
            EndMode2D();
        m_camera = m_view.getCenter() != getDefaultView().getCenter();
        if (!m_camera)
            return;
        Camera2D cam{};
        cam.offset = {m_w / 2.f, m_h / 2.f};
        cam.target = {m_view.getCenter().x, m_view.getCenter().y};
        cam.zoom = 1.f;
        BeginMode2D(cam);
    }

    bool Keyboard::isKeyPressed(Key k)
    {
        return IsKeyDown(int(k));
    }
}
