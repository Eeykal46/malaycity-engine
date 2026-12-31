// C++17, platform/pc/setup/setup_page.cpp, Windows (PC). Lihat setup_page.h.
#include "setup_page.h"

#include "resource.h"

#include "mc_system.h"

#include <dwrite_3.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <map>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace setup
{
namespace
{
constexpr unsigned Red = 0xff2e4d, White = 0xffffff, Muted = 0xa2a0a8, Night = 0x08050a;
constexpr float Cut = 9;  // bucu butang yang dipotong

constexpr Box CloseBox{851, 13, 885, 47}, FolderBox{41, 333, 729, 379}, ChangeBox{741, 333, 859, 379}, TickBox{41, 421, 63, 443},
    InstallBox{579, 395, 859, 469}, PlayBox{691, 395, 859, 469}, Bar{41, 423, 859, 445};

D2D1_COLOR_F color(unsigned rgb, float alpha)
{
    return D2D1::ColorF(rgb, alpha);
}

struct Resource
{
    const void *data = nullptr;
    DWORD size = 0;

    explicit Resource(int id)
    {
        const HINSTANCE module = GetModuleHandleW(nullptr);
        const HRSRC found = FindResourceW(module, MAKEINTRESOURCEW(id), (LPCWSTR)RT_RCDATA);
        if (!found)
            return;
        data = LockResource(LoadResource(module, found));
        size = SizeofResource(module, found);
    }
};

struct Picture  // BGRA, alfa dah didarab
{
    UINT width = 0, height = 0;
    std::vector<BYTE> pixels;
};

// Dikecilkan dengan purata kawasan: Direct2D sendiri hanya membaca empat titik, jadi gambar yang dikecilkan banyak akan berbintik.
// Satu arah sahaja; dipanggil dua kali, hasilnya terbaring (lebar jadi tinggi)
Picture shrink_across(const Picture &from, UINT width)
{
    Picture out{from.height, width, std::vector<BYTE>((size_t)from.height * width * 4)};
    const double step = (double)from.width / width;
    for (UINT x = 0; x < width; ++x)
    {
        const double begin = x * step, end = std::min<double>(from.width, begin + step);
        for (UINT y = 0; y < from.height; ++y)
        {
            double sum[4] = {}, weight = 0;
            for (UINT at = (UINT)begin; at < from.width && at < end; ++at)
            {
                const double w = std::min<double>(at + 1, end) - std::max<double>(at, begin);
                const BYTE *const pixel = &from.pixels[((size_t)y * from.width + at) * 4];
                for (int c = 0; c < 4; ++c)
                    sum[c] += pixel[c] * w;
                weight += w;
            }
            for (int c = 0; c < 4; ++c)
                out.pixels[((size_t)x * from.height + y) * 4 + c] = (BYTE)std::lround(sum[c] / weight);
        }
    }
    return out;
}

// Bandar di belakang halaman: 55% atas warna malam, dan digelapkan ke kiri (92% sampai 30% lebar, kemudian turun ke 45%)
void darken(Picture &city)
{
    const double night[3] = {Night & 255, Night >> 8 & 255, Night >> 16};  // B G R
    for (UINT x = 0; x < city.width; ++x)
    {
        const double at = (x + .5) / city.width, shade = at < .3 ? .92 : .92 - (at - .3) / .7 * (.92 - .45), seen = .55 * (1 - shade);
        for (UINT y = 0; y < city.height; ++y)
            for (int c = 0; c < 3; ++c)
            {
                BYTE &v = city.pixels[((size_t)y * city.width + x) * 4 + c];
                v = (BYTE)std::lround(v * seen + night[c] * (1 - seen));
            }
    }
}

using Shape = std::vector<D2D1_POINT_2F>;

// Bahagian bentuk cembung di sebelah kiri (atau kanan) garis tegak x
Shape beside(const Shape &shape, float x, bool left)
{
    Shape out;
    for (size_t i = 0; i < shape.size(); ++i)
    {
        const D2D1_POINT_2F a = shape[i], b = shape[(i + 1) % shape.size()];
        const bool in = left ? a.x <= x : a.x >= x, next = left ? b.x <= x : b.x >= x;
        if (in)
            out.push_back(a);
        if (in != next)
            out.push_back({x, a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x)});
    }
    return out;
}

enum Font
{
    Title,
    Text,
    Strong,
    Button,
    Path,
    Fonts
};
const wchar_t *const Families[Fonts] = {L"MALAYCITY title", L"MALAYCITY text", L"MALAYCITY strong", L"MALAYCITY button", L"MALAYCITY path"};
const int FontFiles[Fonts] = {IDR_TITLE, IDR_TEXT, IDR_STRONG, IDR_BUTTON, IDR_PATH};
}  // namespace

Box box_of(Control control, Step step)
{
    switch (control)
    {
    case Control::Close: return CloseBox;
    case Control::Change: return step == Step::Start ? ChangeBox : Box{};
    case Control::Shortcut: return step == Step::Start ? Box{35, 413, 213, 451} : Box{};  // petak dan tulisannya
    case Control::Main: return step == Step::Start ? InstallBox : step == Step::Ready ? PlayBox : Box{};
    default: return {};
    }
}

Control control_at(Step step, float x, float y)
{
    for (const Control c : {Control::Change, Control::Shortcut, Control::Main, Control::Close})
        if (box_of(c, step).has(x, y))
            return c;
    return Control::None;
}

struct Page::Paint
{
    ComPtr<ID2D1Factory> factory;
    ComPtr<IDWriteFactory> write;
    ComPtr<IDWriteInMemoryFontFileLoader> font_loader;
    ComPtr<IDWriteFontCollection> fonts;  // tiada = fon Windows
    ComPtr<IWICImagingFactory> pictures;
    Picture city, logo;  // saiz asal
    // untuk satu sasaran dan satu skala
    ComPtr<ID2D1Bitmap> city_now, logo_now;
    ComPtr<ID2D1SolidColorBrush> brush;
    ID2D1RenderTarget *target = nullptr;
    float scale = 0;

    ~Paint()
    {
        if (font_loader && write)
            write->UnregisterFontFileLoader(font_loader.Get());
    }

    // ---- sekali sahaja

    bool load_fonts()
    {
        ComPtr<IDWriteFactory5> modern;  // Windows 10 1703 ke atas; WebView2 pun perlukannya
        ComPtr<IDWriteFontSetBuilder1> set;
        ComPtr<IDWriteFontSet> all;
        ComPtr<IDWriteFontCollection1> collection;
        if (FAILED(write.As(&modern)) || FAILED(modern->CreateInMemoryFontFileLoader(&font_loader)) ||
            FAILED(modern->RegisterFontFileLoader(font_loader.Get())) || FAILED(modern->CreateFontSetBuilder(&set)))
            return false;
        for (const int id : FontFiles)
        {
            const Resource file(id);
            ComPtr<IDWriteFontFile> font;
            if (!file.data || FAILED(font_loader->CreateInMemoryFontFileReference(modern.Get(), file.data, file.size, nullptr, &font)) ||
                FAILED(set->AddFontFile(font.Get())))
                return false;
        }
        return SUCCEEDED(set->CreateFontSet(&all)) && SUCCEEDED(modern->CreateFontCollectionFromFontSet(all.Get(), &collection)) &&
               SUCCEEDED(collection.As(&fonts));
    }

    bool load_picture(int id, Picture &out)
    {
        const Resource file(id);
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmapDecoder> decoder;
        ComPtr<IWICBitmapFrameDecode> frame;
        ComPtr<IWICFormatConverter> pixels;
        return file.data && SUCCEEDED(pictures->CreateStream(&stream)) &&
               SUCCEEDED(stream->InitializeFromMemory((BYTE *)file.data, file.size)) &&
               SUCCEEDED(pictures->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnLoad, &decoder)) &&
               SUCCEEDED(decoder->GetFrame(0, &frame)) && SUCCEEDED(pictures->CreateFormatConverter(&pixels)) &&
               SUCCEEDED(pixels->Initialize(frame.Get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) &&
               SUCCEEDED(pixels->GetSize(&out.width, &out.height)) && (out.pixels.resize((size_t)out.width * out.height * 4), true) &&
               SUCCEEDED(pixels->CopyPixels(nullptr, out.width * 4, (UINT)out.pixels.size(), out.pixels.data()));
    }

    // ---- untuk sasaran ni

    void fit(const Picture &whole, float width, bool background, ComPtr<ID2D1Bitmap> &out)
    {
        if (whole.pixels.empty())
            return;
        const UINT w = std::max(1u, (UINT)std::lround(width * scale)), h = std::max(1u, (UINT)std::lround((double)width * scale * whole.height / whole.width));
        Picture now = w < whole.width ? shrink_across(shrink_across(whole, w), h) : whole;
        if (background)
            darken(now);
        target->CreateBitmap({now.width, now.height}, now.pixels.data(), now.width * 4,
                             D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), &out);
    }

    void use(ID2D1RenderTarget *t, float s)
    {
        if (t == target && s == scale)
            return;
        forget();
        target = t;
        scale = s;
        target->CreateSolidColorBrush(color(White, 1), &brush);
        fit(city, PageWidth - 2, true, city_now);
        fit(logo, 44, false, logo_now);
    }

    void forget()
    {
        target = nullptr;
        city_now.Reset();
        logo_now.Reset();
        brush.Reset();
    }

    // ---- melukis, dalam piksel halaman

    float edge(float v) const { return std::round(v * scale); }  // tepi kotak kena pada piksel skrin: garis sentiasa tajam
    float line() const { return std::max(1.0f, std::floor(scale)); }

    ID2D1Brush *paint(unsigned rgb, float alpha)
    {
        brush->SetColor(color(rgb, alpha));
        return brush.Get();
    }

    void fill(const Box &b, unsigned rgb, float alpha)
    {
        target->FillRectangle(D2D1::RectF(edge(b.left), edge(b.top), edge(b.right), edge(b.bottom)), paint(rgb, alpha));
    }

    // cut: bucu kiri atas dan kanan bawah dipotong, tanpa garis di situ (clip-path halaman)
    void frame(const Box &b, unsigned rgb, float alpha, float cut = 0)
    {
        const float l = edge(b.left), t = edge(b.top), r = edge(b.right), d = edge(b.bottom), w = line(), c = std::round(cut * scale);
        ID2D1Brush *const ink = paint(rgb, alpha);
        target->FillRectangle(D2D1::RectF(l + c, t, r, t + w), ink);
        target->FillRectangle(D2D1::RectF(l, d - w, r - c, d), ink);
        target->FillRectangle(D2D1::RectF(l, t + std::max(c, w), l + w, d - w), ink);
        target->FillRectangle(D2D1::RectF(r - w, t + w, r, d - std::max(c, w)), ink);
    }

    ComPtr<ID2D1PathGeometry> shape(const Shape &points)
    {
        ComPtr<ID2D1PathGeometry> out;
        ComPtr<ID2D1GeometrySink> sink;
        if (FAILED(factory->CreatePathGeometry(&out)) || FAILED(out->Open(&sink)))
            return nullptr;
        sink->BeginFigure(points[0], D2D1_FIGURE_BEGIN_FILLED);
        sink->AddLines(points.data() + 1, (UINT32)points.size() - 1);
        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
        sink->Close();
        return out;
    }

    void fill(const Shape &points, ID2D1Brush *ink)
    {
        if (points.size() < 3)
            return;
        if (const auto s = shape(points); s && ink)
            target->FillGeometry(s.Get(), ink);
    }

    Shape cut_box(const Box &b, float cut, float grow = 0) const
    {
        const float l = edge(b.left - grow), t = edge(b.top - grow), r = edge(b.right + grow), d = edge(b.bottom + grow), c = std::round(cut * scale);
        return {{l + c, t}, {r, t}, {r, d - c}, {r - c, d}, {l, d}, {l, t + c}};
    }

    ComPtr<ID2D1LinearGradientBrush> across(float from, float to, const std::vector<D2D1_GRADIENT_STOP> &stops)
    {
        ComPtr<ID2D1GradientStopCollection> all;
        ComPtr<ID2D1LinearGradientBrush> out;
        if (SUCCEEDED(target->CreateGradientStopCollection(stops.data(), (UINT32)stops.size(), &all)))
            target->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties({edge(from), 0}, {edge(to), 0}), all.Get(), &out);
        return out;
    }

    ComPtr<IDWriteTextLayout> words(const std::wstring &text, Font font, float size, float spacing = 0)
    {
        ComPtr<IDWriteTextFormat> format;
        ComPtr<IDWriteTextLayout> out;
        ComPtr<IDWriteTextLayout1> more;
        const DWRITE_FONT_WEIGHT weight = fonts ? DWRITE_FONT_WEIGHT_NORMAL : font == Title ? DWRITE_FONT_WEIGHT_BLACK : font == Text || font == Path ? DWRITE_FONT_WEIGHT_NORMAL : DWRITE_FONT_WEIGHT_SEMI_BOLD;
        if (FAILED(write->CreateTextFormat(fonts ? Families[font] : font == Path ? L"Consolas" : L"Segoe UI", fonts.Get(), weight, DWRITE_FONT_STYLE_NORMAL,
                                           DWRITE_FONT_STRETCH_NORMAL, size * scale, L"en-us", &format)) ||
            FAILED(write->CreateTextLayout(text.c_str(), (UINT32)text.size(), format.Get(), 100000, 10000, &out)))
            return nullptr;
        out->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        if (SUCCEEDED(out.As(&more)))
        {
            const DWRITE_TEXT_RANGE whole = {0, (UINT32)text.size()};
            more->SetPairKerning(TRUE, whole);
            if (spacing > 0)
                more->SetCharacterSpacing(0, spacing * scale, 0, whole);
        }
        return out;
    }

    float width(const ComPtr<IDWriteTextLayout> &t) const
    {
        DWRITE_TEXT_METRICS m;
        return t && SUCCEEDED(t->GetMetrics(&m)) ? m.widthIncludingTrailingWhitespace / scale : 0;
    }

    // baseline = garis kaki huruf
    void say(const ComPtr<IDWriteTextLayout> &t, float x, float baseline, unsigned rgb, float alpha = 1)
    {
        DWRITE_LINE_METRICS m;
        UINT32 lines = 0;
        if (t && SUCCEEDED(t->GetLineMetrics(&m, 1, &lines)) && lines)
            target->DrawTextLayout({x * scale, std::round(baseline * scale) - m.baseline}, t.Get(), paint(rgb, alpha));
    }

    void say(const std::wstring &text, Font font, float size, float x, float baseline, unsigned rgb) { say(words(text, font, size), x, baseline, rgb); }

    // "C:\...\Programs\MALAYCITY": hujung laluan lebih penting daripada tengahnya
    ComPtr<IDWriteTextLayout> folder_words(const std::wstring &folder, float room)
    {
        ComPtr<IDWriteTextLayout> t = words(folder, Path, 16);
        if (width(t) <= room)
            return t;
        const size_t root = folder.find(L'\\');
        const std::wstring head = (root == std::wstring::npos ? L"" : folder.substr(0, root + 1)) + L"...";
        for (size_t at = root == std::wstring::npos ? root : folder.find(L'\\', root + 1); at != std::wstring::npos; at = folder.find(L'\\', at + 1))
            if (width(t = words(head + folder.substr(at), Path, 16)) <= room)
                return t;
        for (size_t cut = folder.rfind(L'\\') + 2; cut < folder.size(); ++cut)  // satu nama yang sangat panjang
            if (width(t = words(head + folder.substr(cut), Path, 16)) <= room)
                break;
        return t;
    }

    // ---- bahagian halaman

    // Ditekan: mengecil sedikit, macam butang launcher
    template <class F> void button(Control c, const View &v, F &&what)
    {
        const Box b = box_of(c, v.step);
        const bool down = v.pressed == c && v.under == c;
        if (down)
            target->SetTransform(D2D1::Matrix3x2F::Scale(.96f, .96f, {(b.left + b.right) / 2 * scale, (b.top + b.bottom) / 2 * scale}));
        what(b, v.under == c);
        if (down)
            target->SetTransform(D2D1::Matrix3x2F::Identity());
        if (v.focus != c)
            return;
        if (const auto ring = shape(cut_box(b, c == Control::Main || c == Control::Change ? Cut + 2 : 0, 4)))
            target->DrawGeometry(ring.Get(), paint(White, .9f), 1.5f * scale);
    }

    void big_button(const View &v, const wchar_t *text)
    {
        button(Control::Main, v, [&](const Box &b, bool under) {
            fill(cut_box(b, Cut), paint(under ? 0xff4761 : Red, 1));
            const auto t = words(text, Title, 34, 3.06f);
            say(t, (b.left + b.right - width(t)) / 2, b.top + 49, White);
        });
    }

    void card(const View &v)
    {
        fill({0, 0, PageWidth, PageHeight}, Night, 1);
        if (city_now)
        {
            const float high = (PageWidth - 2) * 9 / 16, top = 1 + (PageHeight - 2 - high) / 2;
            target->PushAxisAlignedClip(D2D1::RectF(edge(1), edge(1), edge(PageWidth - 1), edge(PageHeight - 1)), D2D1_ANTIALIAS_MODE_ALIASED);
            target->DrawBitmap(city_now.Get(), D2D1::RectF(edge(1), edge(top), edge(PageWidth - 1), edge(top + high)), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            target->PopAxisAlignedClip();
        }
        frame({0, 0, PageWidth, PageHeight}, Red, .55f);

        if (logo_now)
            target->DrawBitmap(logo_now.Get(), D2D1::RectF(edge(41), edge(31), edge(85), edge(75)), 1, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        const auto malay = words(L"MALAY", Title, 30), city_word = words(L"CITY", Title, 30);
        say(malay, 97, 63.5f, White);
        const float left = 97 + width(malay) + 12, right = left + width(city_word) + 28, slant = (right - left) * .08f;
        fill({{(left + slant) * scale, 32.5f * scale}, {right * scale, 32.5f * scale}, {(right - slant) * scale, 73.5f * scale}, {left * scale, 73.5f * scale}},
             paint(Red, 1));
        say(city_word, left + 14, 64.5f, 0);

        button(Control::Close, v, [&](const Box &b, bool under) {
            fill(b, 0, .4f);
            frame(b, under ? Red : White, under ? 1 : .22f);
            const float x = (b.left + b.right) / 2 * scale, y = (b.top + b.bottom) / 2 * scale, r = 5 * scale;
            target->DrawLine({x - r, y - r}, {x + r, y + r}, paint(0xdddddd, 1), 2.1f * scale);
            target->DrawLine({x - r, y + r}, {x + r, y - r}, paint(0xdddddd, 1), 2.1f * scale);
        });
    }

    void start(const View &v)
    {
        say(L"INSTALL.", Title, 62, 41, 181, White);
        say(L"THEN PLAY.", Title, 62, 41, 243, Red);

        fill(FolderBox, 0, .45f);
        frame(FolderBox, White, .18f);
        say(folder_words(v.folder, FolderBox.right - FolderBox.left - 30), FolderBox.left + 15, 361, 0xd9d9de);
        button(Control::Change, v, [&](const Box &b, bool under) {
            fill(cut_box(b, Cut), paint(White, .05f));
            frame(b, under ? Red : White, under ? 1 : .25f, Cut);
            const auto t = words(L"Change", Button, 17, .51f);
            say(t, (b.left + b.right - width(t)) / 2, 362, White);
        });

        const bool under = v.under == Control::Shortcut;
        if (v.shortcut)
        {
            fill(TickBox, Red, 1);
            const D2D1_POINT_2F a = {(TickBox.left + 6.2f) * scale, (TickBox.top + 11.4f) * scale}, b = {(TickBox.left + 9.6f) * scale, (TickBox.top + 14.8f) * scale},
                                c = {(TickBox.left + 15.8f) * scale, (TickBox.top + 7.6f) * scale};
            target->DrawLine(a, b, paint(White, 1), 2 * scale);
            target->DrawLine(b, c, paint(White, 1), 2 * scale);
        }
        else
            frame(TickBox, White, under ? .7f : .35f);
        button(Control::Shortcut, v, [&](const Box &, bool) { say(L"Desktop shortcut", Strong, 16, 73, 438, White); });
        say(v.size, Text, 16, 232.4f, 438, Muted);
        big_button(v, L"INSTALL");
    }

    void installing(const View &v)
    {
        const float part = (float)std::clamp(v.part, 0.0, 1.0), end = Bar.left + (Bar.right - Bar.left) * part;
        say(L"INSTALLING...", Title, 56, 41, 198, White);
        say(v.doing, Text, 21, 41, 390, Muted);
        const auto percent = words(std::to_wstring((int)(part * 100)) + L"%", Title, 30);
        say(percent, Bar.right - width(percent), 400, White);

        const float end_at = end * scale;
        const Shape bar = {{edge(Bar.left) + 6 * scale, edge(Bar.top)}, {edge(Bar.right), edge(Bar.top)}, {edge(Bar.right) - 6 * scale, edge(Bar.bottom)}, {edge(Bar.left), edge(Bar.bottom)}};
        fill(bar, paint(White, .10f));
        if (part <= 0)
            return;
        // cahaya 20 piksel di hadapan bahagian yang siap (box-shadow halaman: separuh di tepi, hilang di hujung), kemudian bahagian tu
        for (float x = 0; x < 20 * scale; ++x)
        {
            const float left = 1 - (x + .5f) / (20 * scale);
            fill(beside(beside(bar, end_at + x, false), end_at + x + 1, true), paint(Red, .5f * left * left));
        }
        const auto ink = across(Bar.left, std::max(end, Bar.left + 1), {{0, color(0xa30f2a, 1)}, {1, color(Red, 1)}});
        fill(beside(bar, end_at, true), ink.Get());
    }

    void ready(const View &v)
    {
        say(L"READY.", Title, 56, 41, 198, White);
        say(v.ready, Text, 21, 41, 243, Muted);
        big_button(v, L"PLAY");
    }
};

Page::Page() : paint_(new Paint) {}
Page::~Page() = default;

bool Page::open()
{
    Paint &p = *paint_;
    HRESULT r = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, IID_PPV_ARGS(&p.factory));
    if (SUCCEEDED(r))
        r = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown **>(p.write.GetAddressOf()));
    if (FAILED(r))
    {
        mc_log("setup page: no Direct2D or DirectWrite, error %#lx", r);
        return false;
    }
    if (!p.load_fonts())
    {
        p.fonts.Reset();
        mc_log("setup page: the own fonts cannot be used, the fonts of Windows are");
    }
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&p.pictures))) || !p.load_picture(IDR_CITY, p.city) ||
        !p.load_picture(IDR_LOGO, p.logo))
        mc_log("setup page: a picture cannot be read");
    return true;
}

ID2D1Factory *Page::factory() const
{
    return paint_->factory.Get();
}

void Page::forget()
{
    paint_->forget();
}

void Page::draw(ID2D1RenderTarget *target, float scale, const View &view)
{
    Paint &p = *paint_;
    p.use(target, scale);
    if (!p.brush)
        return;
    target->SetTransform(D2D1::Matrix3x2F::Identity());
    target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    p.card(view);
    if (view.step == Step::Start)
        p.start(view);
    else if (view.step == Step::Installing)
        p.installing(view);
    else
        p.ready(view);
}
}  // namespace setup
