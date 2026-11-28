#include <render_document.hpp>
#include <font.hpp>
#include <paint_executor.hpp>
#include <software_surface.hpp>
#include <text_layout.hpp>

#include <layout.hpp>
#include <functional>
#include <string>
#include <cmath>
#include <cstdlib>
#include <iostream>

using namespace aetheris::rendering;

static void require(bool condition, char const* message)
{
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

int main()
{
    require(TextLayout::collapse_whitespace("  hello \n\t world  ") == "hello world", "collapse whitespace");

    // UTF-8 decoding. Text used to be iterated a byte at a time, so every non-ASCII character was
    // measured and drawn as two to four Latin-1 glyphs.
    {
        struct DecodeCase {
            char const* text;
            uint32_t expected;
            std::size_t consumed;
        };
        DecodeCase const cases[] {
            { "a", 'a', 1 },
            { "\xC3\xA9", 0x00E9, 2 },        // é, two bytes
            { "\xE2\x82\xB9", 0x20B9, 3 },   // ₹, three bytes
            { "\xE6\x97\xA5", 0x65E5, 3 },   // 日
            { "\xF0\x9F\x98\x80", 0x1F600, 4 }, // 😀, four bytes
        };
        for (auto const& test : cases) {
            std::string_view const text(test.text);
            std::size_t index = 0;
            auto const code_point = utf8_next(text, index);
            require(code_point == test.expected, "a code point decodes to itself");
            require(index == test.consumed, "the decoder consumes exactly its bytes");
        }
        // Malformed and truncated input substitutes U+FFFD and always advances.
        {
            std::string_view const truncated("\xC3");
            std::size_t index = 0;
            require(utf8_next(truncated, index) == 0xFFFD, "a truncated sequence is U+FFFD");
            require(index == truncated.size(), "a truncated sequence still advances");
            std::string_view const malformed("\xC3(");
            index = 0;
            require(utf8_next(malformed, index) == 0xFFFD, "a bad continuation is U+FFFD");
            require(index == 1, "a bad continuation advances past one byte");
        }
    }

    // Measurement counts code points, not bytes: two é are two glyphs.
    {
        StyleProperties style;
        style.set("font-size", "16px");
        auto const width_of_two_e_acute = TextLayout::measure_text("\xC3\xA9\xC3\xA9", 1000.0f, style);
        auto const width_of_one_e_acute = TextLayout::measure_text("\xC3\xA9", 1000.0f, style);
        auto const width_of_four_ascii = TextLayout::measure_text("aaaa", 1000.0f, style);
        require(width_of_one_e_acute > 0.0f, "a non-ASCII character has a width");
        require(std::abs(width_of_two_e_acute - 2.0f * width_of_one_e_acute) < 0.01f,
            "two code points measure as twice one");
        // The discriminating assertion: four bytes of UTF-8 must not measure like four characters.
        require(width_of_two_e_acute < width_of_four_ascii,
            "two é measure narrower than four ASCII characters");
    }

    StyleProperties style;
    style.set("font-size", "10px");
    style.set("line-height", "2");
    auto fragments = TextLayout::layout("one two three four five", 0, 0, 25, style);
    require(fragments.size() >= 5, "word fragments");
    require(fragments[1].rect.y >= fragments[0].rect.y, "ordered lines");

    auto rendered = RenderDocument::create(
        "<div>Hello wonderful rendering engine world</div>",
        "div { width: 60px; font-size: 10px; line-height: 2; }",
        200);

    size_t text_commands = 0;
    for (auto const& command : rendered.render_tree().commands()) {
        if (command.type == PaintCommand::Type::DrawText) {
            ++text_commands;
            require(!command.text.empty(), "painted text");
            require(command.baseline >= command.rect.y, "baseline");
        }
    }
    require(text_commands > 1, "wrapped text creates fragments");
// Row 3i: when there is no break opportunity the text overflows rather than wrapping. The row claimed the
    // opposite ("ours never overflows"); measured, the engine already does what the spec asks, so these
    // assertions pin it rather than change it. The bitmap fallback makes the widths exact: 10 px per character.
    {
        StyleProperties style;
        style.set("font-size", "16px");

        auto const too_narrow = TextLayout::layout("aaa", 0, 0, 25, style);
        require(too_narrow.size() == 1, "one word with no opportunity stays on one line");
        require(too_narrow[0].rect.width > 25, "and it overflows the line rather than being squeezed");

        auto const long_word = TextLayout::layout("aaaaaaaa", 0, 0, 30, style);
        require(long_word.size() == 1, "a word wider than the line is not broken");
        require(long_word[0].rect.width > 30, "it overflows");

        auto const at_the_space = TextLayout::layout("aaa bbb", 0, 0, 30, style);
        require(at_the_space.size() == 2, "a space is a break opportunity, so the second word wraps");
        require(at_the_space[1].rect.y > at_the_space[0].rect.y, "onto the next line");

        // The same rule for inline boxes: no whitespace between them means no opportunity, so they stay on one
        // line and overflow, and a space between them is an opportunity and moves the second one down.
        auto spans = [](std::string const& separator) {
            return "<div style='width:100px'>"
                   "<span style='display:inline-block;width:60px;height:10px'>a</span>" + separator
                + "<span style='display:inline-block;width:60px;height:10px'>b</span></div>";
        };
        auto inline_rows = [](std::string const& html) {
            auto document = RenderDocument::create(html, "", 400);
            std::vector<float> ys;
            std::function<void(LayoutNode const&)> walk = [&](LayoutNode const& node) {
                if (node.display == LayoutDisplay::InlineBlock && node.dom_node && node.dom_node->name == "span")
                    ys.push_back(node.rect.y);
                for (auto const& child : node.children)
                    walk(*child);
            };
            walk(document.layout_root());
            return ys;
        };
        auto const without_space = inline_rows(spans(""));
        require(without_space.size() == 2, "two inline boxes are laid out");
        require(std::abs(without_space[0] - without_space[1]) < 0.01f,
            "no whitespace between them: no opportunity, so both stay on one line and overflow");
        auto const with_space = inline_rows(spans(" "));
        require(with_space.size() == 2, "two inline boxes are laid out with a space too");
        require(with_space[1] > with_space[0], "a space between them is an opportunity, so the second wraps");
    }

// Row 3b: `position: sticky`. The box is in normal flow and is shifted at paint time, so it sticks to the
    // scrollport without a relayout, and stops at its containing block's edge.
    {
        std::string const html =
            "<div style='height:60px;background:#eee'></div>"
            "<div style='height:100px;background:#ddd'>"
            "  <div style='height:20px;background:#ff00ff'></div>"
            "  <div style='height:80px;background:#ccc'></div>"
            "</div>"
            "<div style='height:300px;background:#bbb'></div>";
        std::string const css = "div div:first-child { position: sticky; top: 10px; }";
        auto document = RenderDocument::create(html, css, 200);
        require(document.render_tree().sticky_regions().size() == 1, "the sticky box is recorded for paint");

        auto magenta_row = [&](float scroll) {
            auto surface = document.render_to_surface(200, 120, Color { 255, 255, 255, 255 }, PaintOffset { 0, scroll });
            for (int y = 0; y < surface.height(); ++y)
                for (int x = 0; x < surface.width(); ++x) {
                    auto const color = surface.pixel(x, y);
                    if (color.red > 200 && color.green < 100 && color.blue > 200)
                        return y;
                }
            return -1;
        };
        require(magenta_row(0) == 60, "at the top of the page the box sits where the flow put it");
        require(magenta_row(60) == 10, "scrolled past it, the box sticks 10 px below the scrollport's top");
        require(magenta_row(100) == 10, "and keeps sticking");
        require(magenta_row(140) == 0, "until its containing block's bottom pushes it out, which is the clamp");

        // A page without one pays nothing: the region list is empty and paint takes the old path.
        auto plain = RenderDocument::create("<div style='height:50px'></div>", "", 200);
        require(plain.render_tree().sticky_regions().empty(), "no sticky box, no region");
    }

// Row 3a3: a generated box paints its background *and* its text, and it is content-sized. Both were wrong:
    // the box commands sat in the `else` of the text branch, so the one node kind that carries its own text and
    // its own background painted only one of them, and without a parent shrink-to-fit pass the box took the
    // whole line.
    {
        auto magenta_span = [](SoftwareSurface const& surface) {
            int min_x = 9999, max_x = -1;
            for (int y = 0; y < surface.height(); ++y)
                for (int x = 0; x < surface.width(); ++x) {
                    auto const color = surface.pixel(x, y);
                    if (color.red > 200 && color.green < 100 && color.blue > 200) {
                        min_x = std::min(min_x, x);
                        max_x = std::max(max_x, x);
                    }
                }
            return max_x < 0 ? 0 : max_x - min_x + 1;
        };

        auto document = RenderDocument::create("<div style='width:200px'>body</div>",
            "div::before { content: 'X'; background: #ff00ff; display: inline-block; }", 200);
        auto surface = document.render_to_surface(200, 60, Color { 255, 255, 255, 255 });
        require(magenta_span(surface) > 0, "a generated box with text paints its background");
        require(magenta_span(surface) < 200, "and it is content-sized, not a full-width band");
        int dark = 0;
        for (int y = 0; y < surface.height(); ++y)
            for (int x = 0; x < 200; ++x) {
                auto const color = surface.pixel(x, y);
                if (color.red < 100 && color.green < 100 && color.blue < 100)
                    ++dark;
            }
        require(dark > 0, "the glyph is painted over that background");

        // The same box as a normal inline-block, for scale: the two must agree.
        auto plain = RenderDocument::create("<div style='width:200px'><span class='b'>X</span></div>",
            ".b { display: inline-block; background: #ff00ff; }", 200);
        auto plain_surface = plain.render_to_surface(200, 60, Color { 255, 255, 255, 255 });
        require(magenta_span(surface) == magenta_span(plain_surface),
            "a generated inline-block is as wide as a real one holding the same text");
    }

    // Row 0.26: `line-height` with a unit is that length; a bare number is a multiplier of the font size.
    // Reading the number out and returning it for any unit made `1.4em` a 1.4px line height, so a figure
    // caption came out as eight lines of 1.4px stacked on each other instead of three lines of 19.8px.
    {
        StyleProperties style;
        style.set("font-size", "16px");

        style.set("line-height", "1.4em");
        require(std::abs(TextLayout::line_height(style) - 22.4f) < 0.1f,
            "1.4em is 22.4px at a 16px font, not 1.4px");
        style.set("line-height", "1.4");
        require(std::abs(TextLayout::line_height(style) - 22.4f) < 0.1f,
            "a bare 1.4 is the same multiplier");
        style.set("line-height", "150%");
        require(std::abs(TextLayout::line_height(style) - 24.0f) < 0.1f,
            "150% is 24px at a 16px font");
        style.set("line-height", "20px");
        require(std::abs(TextLayout::line_height(style) - 20.0f) < 0.1f,
            "20px is 20px");
        style.set("line-height", "normal");
        require(std::abs(TextLayout::line_height(style) - 19.2f) < 0.1f,
            "normal is 1.2x the font size");
    }

    return 0;
}
