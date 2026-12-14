#include "StageDraw.h"
#include "PuzzleConstants.h"

namespace
{
    // ワールド座標を画面座標へ変換する
    float ScreenX(const StageDraw::StageView& view, float worldX)
    {
        return view.offsetX + (worldX - view.cameraX) * view.scale;
    }

    float ScreenY(const StageDraw::StageView& view, float worldY)
    {
        return view.offsetY + worldY * view.scale;
    }
}

namespace StageDraw
{
    bool RectsOverlap(
        float x1, float y1, float w1, float h1,
        float x2, float y2, float w2, float h2)
    {
        return x1 < x2 + w2 &&
            x1 + w1 > x2 &&
            y1 < y2 + h2 &&
            y1 + h1 > y2;
    }

    void DrawDigit(
        int digit,
        float x,
        float y,
        float size,
        const ColorF& color)
    {
        // 線の番号:
        // 0=上、1=右上、2=右下、3=下、
        // 4=左下、5=左上、6=中央
        static const bool segments[10][7] = {
            { true, true, true, true, true, true, false },
            { false, true, true, false, false, false, false },
            { true, true, false, true, true, false, true },
            { true, true, true, true, false, false, true },
            { false, true, true, false, false, true, true },
            { true, false, true, true, false, true, true },
            { true, false, true, true, true, true, true },
            { true, true, true, false, false, false, false },
            { true, true, true, true, true, true, true },
            { true, true, true, true, false, true, true }
        };

        if (digit < 0 || digit > 9)
        {
            return;
        }

        const float thickness = size * 0.18f;
        const float length = size;
        const float half = size * 0.5f;

        if (segments[digit][0])
        {
            Graphics::DrawRect(x + thickness, y, length, thickness, color);
        }
        if (segments[digit][1])
        {
            Graphics::DrawRect(x + length, y + thickness, thickness, half, color);
        }
        if (segments[digit][2])
        {
            Graphics::DrawRect(x + length, y + half, thickness, half, color);
        }
        if (segments[digit][3])
        {
            Graphics::DrawRect(x + thickness, y + size, length, thickness, color);
        }
        if (segments[digit][4])
        {
            Graphics::DrawRect(x, y + half, thickness, half, color);
        }
        if (segments[digit][5])
        {
            Graphics::DrawRect(x, y + thickness, thickness, half, color);
        }
        if (segments[digit][6])
        {
            Graphics::DrawRect(
                x + thickness,
                y + half - thickness * 0.5f,
                length,
                thickness,
                color);
        }
    }

    void DrawStarCount(int collectedCount)
    {
        const float x = 24.0f;
        const float y = 24.0f;
        const float digitSize = 28.0f;
        const ColorF countColor(255, 215, 0);

        DrawDigit(collectedCount, x, y, digitSize, countColor);

        Graphics::DrawRect(
            x + 54.0f,
            y + 13.0f,
            24.0f,
            4.0f,
            Color::White);

        DrawDigit(3, x + 84.0f, y, digitSize, Color::White);
    }

    void DrawStage(
        const StageGrid& stage,
        const ComPtr<ID3D11ShaderResourceView>& texWhite,
        bool starCollected,
        const StageView& view,
        const ActiveColors& active)
    {
        const float s = view.scale;

        // ゴール
        const StageGrid::Rect goal = stage.GetGoal();
        Graphics::DrawImage(
            ScreenX(view, stage.ToWorldX(goal.x)),
            ScreenY(view, stage.ToWorldY(goal.y)),
            stage.ToWorldSize(goal.width) * s,
            stage.ToWorldSize(goal.height) * s,
            texWhite,
            Color::Green);

        // 地面
        const float groundWidth =
            (view.worldWidth > 0.0f)
            ? view.worldWidth
            : PuzzleConstants::WorldWidth;

        Graphics::DrawImage(
            ScreenX(view, 0.0f),
            ScreenY(view, 650.0f),
            groundWidth * s,
            70.0f * s,
            texWhite,
            ColorF(0.3f, 0.3f, 0.3f, 1.0f));

        // 足場
        const std::vector<StageGrid::Rect>& platforms =
            stage.GetGroundPlatforms();

        for (size_t i = 0; i < platforms.size(); ++i)
        {
            const StageGrid::Rect& platform = platforms[i];

            Graphics::DrawRect(
                ScreenX(view, stage.ToWorldX(platform.x)),
                ScreenY(view, stage.ToWorldY(platform.y)),
                stage.ToWorldSize(platform.width) * s,
                stage.ToWorldSize(platform.height) * s,
                Color::Gray);
        }

        // スター1
        if (!starCollected)
        {
            const StageGrid::Rect star = stage.GetStar();

            Graphics::DrawImage(
                ScreenX(view, stage.ToWorldX(star.x)),
                ScreenY(view, stage.ToWorldY(star.y)),
                stage.ToWorldSize(star.width) * s,
                stage.ToWorldSize(star.height) * s,
                texWhite,
                Color::Yellow);
        }

        // 色付きオブジェクト。判定中の色と同じ色のものだけ光る。
        const ColorF guideGray(0.35f, 0.35f, 0.35f, 1.0f);
        const float guideFrame = 3.0f * s;

        const std::vector<StageGrid::ColoredObject>& objects =
            stage.GetColoredObjects();

        for (size_t i = 0; i < objects.size(); ++i)
        {
            const StageGrid::ColoredObject& object = objects[i];

            ColorF borderColor = Color::White;
            bool isActive = false;

            switch (object.tile)
            {
            case StageGrid::Tile::Yellow:
                borderColor = Color::Yellow;
                isActive = active.yellow;
                break;

            case StageGrid::Tile::Red:
                borderColor = Color::Red;
                isActive = active.red;
                break;

            case StageGrid::Tile::Blue:
                borderColor = Color::Blue;
                isActive = active.blue;
                break;

            case StageGrid::Tile::Purple:
                borderColor = Color::Purple;
                isActive = active.purple;
                break;

            default:
                break;
            }

            const float x = ScreenX(view, stage.ToWorldX(object.bounds.x));
            const float y = ScreenY(view, stage.ToWorldY(object.bounds.y));
            const float width = stage.ToWorldSize(object.bounds.width) * s;
            const float height = stage.ToWorldSize(object.bounds.height) * s;

            Graphics::DrawRect(x, y, width, height, borderColor);

            Graphics::DrawRect(
                x + guideFrame,
                y + guideFrame,
                width - guideFrame * 2.0f,
                height - guideFrame * 2.0f,
                isActive ? borderColor : guideGray);
        }
    }

    void DrawColumnColors(
        const BlockCell grid[GRID_WIDTH][GRID_HEIGHT],
        const ComPtr<ID3D11ShaderResourceView>& tex,
        float startX,
        float startY,
        float boxWidth,
        float spacing,
        int activeColumn,
        float boxHeight,
        float rowGap)
    
    {
        const float subBoxHeight =
            (boxHeight > 0.0f)
            ? boxHeight
            : PuzzleConstants::CellSize / 3.0f - 2.0f;

        for (int x = 0; x < GRID_WIDTH; ++x)
        {
            const float drawX = startX + x * (boxWidth + spacing);
            const bool dim = activeColumn >= 0 && x != activeColumn;

            // その列にある色を、重複なしで集める
            FrameworkColor found[GRID_HEIGHT];
            int foundCount = 0;
            bool used[7] = {};

            for (int y = 0; y < GRID_HEIGHT; ++y)
            {
                if (!grid[x][y].hasBlock)
                {
                    continue;
                }

                const FrameworkColor color = grid[x][y].color;
                const int colorIndex = static_cast<int>(color);

                if (colorIndex < 0 || colorIndex >= 7 || used[colorIndex])
                {
                    continue;
                }

                used[colorIndex] = true;
                found[foundCount] = color;
                foundCount++;
            }

            if (foundCount == 0)
            {
                // ブロックがない列
                ColorF emptyColor = Color::Gray;

                if (dim)
                {
                    emptyColor.a = 0.35f;
                }

                Graphics::DrawImage(
                    drawX,
                    startY,
                    boxWidth,
                    (boxHeight > 0.0f) ? boxHeight : 18.0f,
                    tex,
                    emptyColor);
                continue;
            }

            for (int i = 0; i < foundCount; ++i)
            {
                ColorF boxColor = GetColorFromFramework(found[i]);

                if (dim)
                {
                    boxColor.a = 0.35f;
                }

                Graphics::DrawImage(
                    drawX,
                    startY + i * (subBoxHeight + rowGap),
                    boxWidth,
                    subBoxHeight,
                    tex,
                    boxColor);
            }
        }
    }
}