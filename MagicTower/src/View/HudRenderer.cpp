#include "HudRenderer.hpp"

#include "Layout.hpp"

#include <string>
#include <string_view>

namespace mt {
namespace {

sf::String toSf(std::string_view text)
{
    return sf::String::fromUtf8(text.begin(), text.end());
}

void drawLabel(sf::RenderTarget& target,
               const sf::Font&   font,
               std::string_view  text,
               unsigned int      size,
               sf::Vector2f      position,
               sf::Color         color)
{
    sf::Text label(font, toSf(text), size);
    label.setPosition(position);
    label.setFillColor(color);
    target.draw(label);
}

}  // namespace

bool HudRenderer::loadFont(const std::filesystem::path& fontPath)
{
    hasFont_ = font_.openFromFile(fontPath);
    return hasFont_;
}

void HudRenderer::draw(sf::RenderTarget& target,
                       const Player&     player,
                       int               floor,
                       std::string_view  message) const
{
    // Title.
    if (hasFont_)
    {
        drawLabel(target, font_, "魔塔 50 层", 30, {layout::kMapOriginX, layout::kTitleY - 26.f},
                  layout::palette::kAccent);
        drawLabel(target, font_, "Magic Tower / M1", 14,
                  {layout::kMapOriginX + layout::kMapWidth - 96.f, layout::kTitleY - 6.f},
                  layout::palette::kTextDim);
    }
    else
    {
        // Missing font must be visible, never a silent blank screen.
        sf::RectangleShape warning({layout::kMapWidth, 4.f});
        warning.setPosition({layout::kMapOriginX, layout::kTitleY});
        warning.setFillColor({0xC0, 0x39, 0x39});
        target.draw(warning);
    }

    // Panel plate.
    sf::RectangleShape panel({layout::kPanelWidth, layout::kPanelHeight});
    panel.setPosition({layout::kPanelX, layout::kPanelY});
    panel.setFillColor(layout::palette::kPanel);
    panel.setOutlineThickness(1.f);
    panel.setOutlineColor(layout::palette::kPanelEdge);
    target.draw(panel);

    if (!hasFont_)
        return;

    const float x      = layout::kPanelX + 20.f;
    float       cursor = layout::kPanelY + 18.f;

    drawLabel(target, font_, "勇者", 20, {x, cursor}, layout::palette::kTextDim);
    cursor += 34.f;

    const auto row = [&](std::string_view name, int value) {
        drawLabel(target, font_, name, 18, {x, cursor}, layout::palette::kTextDim);
        drawLabel(target, font_, std::to_string(value), 20, {x + 96.f, cursor},
                  layout::palette::kTextPrimary);
        cursor += 30.f;
    };

    row("生命", player.hp);
    row("攻击", player.atk);
    row("防御", player.def);
    row("金币", player.gold);

    cursor += 8.f;
    drawLabel(target, font_, "钥匙", 18, {x, cursor}, layout::palette::kTextDim);
    cursor += 26.f;

    const auto keyRow = [&](std::string_view name, int count, sf::Color color) {
        sf::RectangleShape swatch({10.f, 16.f});
        swatch.setPosition({x + 4.f, cursor + 3.f});
        swatch.setFillColor(color);
        target.draw(swatch);
        drawLabel(target, font_, name, 16, {x + 22.f, cursor}, layout::palette::kTextPrimary);
        drawLabel(target, font_, "x " + std::to_string(count), 16, {x + 96.f, cursor},
                  layout::palette::kTextPrimary);
        cursor += 26.f;
    };

    keyRow("黄", player.keys.yellow, {0xD8, 0xB4, 0x4A});
    keyRow("蓝", player.keys.blue, {0x4A, 0x86, 0xD8});
    keyRow("红", player.keys.red, {0xD8, 0x4A, 0x4A});

    cursor += 10.f;
    drawLabel(target, font_, "楼层", 18, {x, cursor}, layout::palette::kTextDim);
    drawLabel(target, font_, "第 " + std::to_string(floor) + " 层", 18, {x + 96.f, cursor},
              layout::palette::kTextPrimary);

    // Footer hint.
    drawLabel(target, font_, "方向键 / WASD 移动    F5 存档    F9 读档    Esc 退出", 15,
              {layout::kMapOriginX, layout::kHintY}, layout::palette::kTextDim);
    const std::string coords = "坐标 " + std::to_string(player.position.x) + ", " +
                               std::to_string(player.position.y);
    drawLabel(target, font_, coords, 15,
              {layout::kPanelX + layout::kPanelWidth - 96.f, layout::kHintY},
              layout::palette::kTextDim);

    if (!message.empty())
    {
        drawLabel(target, font_, message, 17, {layout::kMapOriginX, layout::kHintY + 26.f},
                  layout::palette::kAccent);
    }
}

}  // namespace mt