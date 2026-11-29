#pragma once
// Camada grafica do jogo. Os tipos seguem a forma da API do SFML (que o jogo usava),
// mas sao implementados sobre o raylib em Gfx.cpp, que compila para desktop e para o
// browser (WebAssembly). Este header NAO inclui raylib.h: a logica e os testes nao
// dependem dele, e nao ha conflito de nomes com windows.h.
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace gfx
{
    template <typename T>
    struct Vector2
    {
        T x{}, y{};

        constexpr Vector2() = default;
        constexpr Vector2(T X, T Y) : x(X), y(Y) {}
        template <typename U>
        constexpr explicit Vector2(const Vector2<U> &v) : x(static_cast<T>(v.x)), y(static_cast<T>(v.y)) {}

        Vector2 &operator+=(const Vector2 &o) { x += o.x; y += o.y; return *this; }
        Vector2 &operator-=(const Vector2 &o) { x -= o.x; y -= o.y; return *this; }
        Vector2 &operator*=(T s) { x *= s; y *= s; return *this; }
        Vector2 &operator/=(T s) { x /= s; y /= s; return *this; }

        friend Vector2 operator+(Vector2 a, const Vector2 &b) { return a += b; }
        friend Vector2 operator-(Vector2 a, const Vector2 &b) { return a -= b; }
        friend Vector2 operator*(Vector2 a, T s) { return a *= s; }
        friend Vector2 operator*(T s, Vector2 a) { return a *= s; }
        friend Vector2 operator/(Vector2 a, T s) { return a /= s; }
        friend Vector2 operator-(const Vector2 &a) { return {-a.x, -a.y}; }
        friend bool operator==(const Vector2 &a, const Vector2 &b) { return a.x == b.x && a.y == b.y; }
        friend bool operator!=(const Vector2 &a, const Vector2 &b) { return !(a == b); }
    };
    using Vector2f = Vector2<float>;
    using Vector2u = Vector2<unsigned>;
    using Vector2i = Vector2<int>;

    struct Color
    {
        std::uint8_t r = 0, g = 0, b = 0, a = 255;

        constexpr Color() = default;
        constexpr Color(std::uint8_t R, std::uint8_t G, std::uint8_t B, std::uint8_t A = 255)
            : r(R), g(G), b(B), a(A) {}

        static const Color White, Black, Green, Transparent;

        friend bool operator==(const Color &l, const Color &o) { return l.r == o.r && l.g == o.g && l.b == o.b && l.a == o.a; }
        friend bool operator!=(const Color &l, const Color &o) { return !(l == o); }
    };
    inline const Color Color::White{255, 255, 255, 255};
    inline const Color Color::Black{0, 0, 0, 255};
    inline const Color Color::Green{0, 255, 0, 255};
    inline const Color Color::Transparent{0, 0, 0, 0};

    template <typename T>
    struct Rect
    {
        Vector2<T> position{}, size{};

        constexpr Rect() = default;
        constexpr Rect(Vector2<T> p, Vector2<T> s) : position(p), size(s) {}

        bool contains(Vector2<T> p) const
        {
            return p.x >= position.x && p.x < position.x + size.x &&
                   p.y >= position.y && p.y < position.y + size.y;
        }

        std::optional<Rect> findIntersection(const Rect &o) const
        {
            T l = position.x > o.position.x ? position.x : o.position.x;
            T t = position.y > o.position.y ? position.y : o.position.y;
            T r = position.x + size.x < o.position.x + o.size.x ? position.x + size.x : o.position.x + o.size.x;
            T b = position.y + size.y < o.position.y + o.size.y ? position.y + size.y : o.position.y + o.size.y;
            if (l < r && t < b)
                return Rect{{l, t}, {r - l, b - t}};
            return std::nullopt;
        }
    };
    using FloatRect = Rect<float>;

    // Imagem na memoria da CPU (RGBA), usada para gerar sprites pixel a pixel.
    class Image
    {
    public:
        explicit Image(Vector2u size, Color fill = Color::Black)
            : m_size(size), m_px(std::size_t(size.x) * size.y, fill) {}

        Vector2u getSize() const { return m_size; }
        void setPixel(Vector2u p, Color c) { m_px[std::size_t(p.y) * m_size.x + p.x] = c; }
        Color getPixel(Vector2u p) const { return m_px[std::size_t(p.y) * m_size.x + p.x]; }
        const Color *data() const { return m_px.data(); }

    private:
        Vector2u m_size;
        std::vector<Color> m_px;
    };

    // Textura na GPU. E so um identificador: copiar nao duplica a imagem.
    // ponytail: as texturas vivem ate o fim do programa e nunca sao liberadas (sao ~30 pequenas).
    class Texture
    {
    public:
        bool loadFromFile(const std::string &path);
        bool loadFromImage(const Image &img);
        void setSmooth(bool smooth);
        Vector2u getSize() const { return {m_w, m_h}; }
        unsigned id() const { return m_id; }

    private:
        unsigned m_id = 0, m_w = 0, m_h = 0;
    };

    struct FontCache; // um atlas de glifos por tamanho de letra (definido em Gfx.cpp)

    class Font
    {
    public:
        bool openFromFile(const std::string &path);
        FontCache &cache() const { return *m_cache; }

    private:
        std::shared_ptr<FontCache> m_cache;
    };

    class Transformable
    {
    public:
        void setPosition(Vector2f p) { m_pos = p; }
        void setOrigin(Vector2f o) { m_origin = o; }
        void setScale(Vector2f s) { m_scale = s; }
        Vector2f getPosition() const { return m_pos; }

    protected:
        // canto superior esquerdo na tela, ja aplicando origem e escala
        Vector2f topLeft() const { return {m_pos.x - m_origin.x * m_scale.x, m_pos.y - m_origin.y * m_scale.y}; }

        Vector2f m_pos, m_origin, m_scale{1.f, 1.f};
    };

    class Sprite : public Transformable
    {
    public:
        explicit Sprite(const Texture &tex) : m_tex(&tex) {}
        void setColor(Color c) { m_color = c; }
        void draw() const;

    private:
        const Texture *m_tex;
        Color m_color = Color::White;
    };

    class Text : public Transformable
    {
    public:
        Text(const Font &font, std::string str, unsigned size = 30)
            : m_font(&font), m_str(std::move(str)), m_size(size) {}

        void setFillColor(Color c) { m_fill = c; }
        void setOutlineColor(Color c) { m_outline = c; }
        void setOutlineThickness(float t) { m_thick = t; }
        FloatRect getLocalBounds() const;
        void draw() const;

    private:
        const Font *m_font;
        std::string m_str;
        unsigned m_size;
        Color m_fill = Color::White, m_outline = Color::Black;
        float m_thick = 0.f;
    };

    class Shape : public Transformable
    {
    public:
        void setFillColor(Color c) { m_fill = c; }
        void setOutlineColor(Color c) { m_outline = c; }
        void setOutlineThickness(float t) { m_thick = t; }

    protected:
        Color m_fill = Color::White, m_outline = Color::White;
        float m_thick = 0.f;
    };

    class RectangleShape : public Shape
    {
    public:
        explicit RectangleShape(Vector2f size = {}) : m_size(size) {}
        void setSize(Vector2f s) { m_size = s; }
        Vector2f getSize() const { return m_size; }
        void draw() const;

    private:
        Vector2f m_size;
    };

    class CircleShape : public Shape
    {
    public:
        explicit CircleShape(float radius = 0.f) : m_radius(radius) {}
        void setRadius(float r) { m_radius = r; }
        float getRadius() const { return m_radius; }
        void draw() const;

    private:
        float m_radius;
    };

    // Triangulos soltos (com ou sem textura), para desenhar muitas coisas de uma vez.
    enum class PrimitiveType
    {
        Triangles
    };

    struct Vertex
    {
        Vector2f position;
        Color color = Color::White;
        Vector2f texCoords; // em pixels da textura
    };

    class VertexArray
    {
    public:
        void setPrimitiveType(PrimitiveType) {}
        void resize(std::size_t n) { m_v.resize(n); }
        std::size_t getVertexCount() const { return m_v.size(); }
        Vertex &operator[](std::size_t i) { return m_v[i]; }
        const Vertex &operator[](std::size_t i) const { return m_v[i]; }

    private:
        std::vector<Vertex> m_v;
    };

    struct RenderStates
    {
        const Texture *texture = nullptr;
    };

    // Onde se desenha. Sprites, textos e formas sabem se desenhar; aqui so repassa.
    class RenderTarget
    {
    public:
        template <typename Drawable>
        void draw(const Drawable &d) { d.draw(); }
        void draw(const VertexArray &va, const RenderStates &rs = {});
        void draw(const Vertex *v, std::size_t count, PrimitiveType, const RenderStates &rs = {});
    };

    class View
    {
    public:
        View() = default;
        explicit View(Vector2f center) : m_center(center) {}
        void setCenter(Vector2f c) { m_center = c; }
        Vector2f getCenter() const { return m_center; }

    private:
        Vector2f m_center;
    };

    class Window : public RenderTarget
    {
    public:
        Window(unsigned width, unsigned height, const char *title);
        ~Window();
        Window(const Window &) = delete;
        Window &operator=(const Window &) = delete;

        bool isOpen() const;
        void close() { m_closed = true; }
        void clear(Color c);
        void display();
        void setView(const View &v);
        View getDefaultView() const { return View({m_w / 2.f, m_h / 2.f}); }

    private:
        void applyView();

        float m_w, m_h;
        View m_view;
        bool m_closed = false, m_drawing = false, m_camera = false;
    };

    namespace Keyboard
    {
        // Os valores sao os codigos do raylib (conferidos com static_assert em Gfx.cpp).
        enum class Key
        {
            Space = 32,
            A = 65,
            D = 68,
            L = 76,
            M = 77,
            P = 80,
            R = 82,
            Z = 90,
            Escape = 256,
            Enter = 257,
            Backspace = 259,
            Right = 262,
            Left = 263
        };

        // true enquanto a tecla esta segurada
        bool isKeyPressed(Key k);
    }
}
