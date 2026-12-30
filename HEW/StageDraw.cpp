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

    int WorldOfStage(int stageIndex)
    {
        if (stageIndex < 0)
        {
            return 0;
        }
        if (stageIndex >= 30)
        {
            return 6;
        }
        return stageIndex / 5;
    }

    void DrawPaint(
        const ComPtr<ID3D11ShaderResourceView>& texPaints,
        int world,
        bool collected,
        float x,
        float y,
        float size)
    {
        if (texPaints.Get() == nullptr)
        {
            return;
        }

        // 世界 → シートの何枚目か（赤・青・黄・緑・紫・オレンジ・虹）
        static const int worldFrame[7] = { 1, 2, 3, 6, 4, 5, 8 };
        const int sheetFrames = 9;

        int frame = 0;  // 0枚目は灰色
        if (collected)
        {
            // 範囲外の世界は赤にする
            const int w = (world >= 0 && world < 7) ? world : 0;
            frame = worldFrame[w];
        }

        const float u0 = static_cast<float>(frame) / sheetFrames;
        const float u1 = static_cast<float>(frame + 1) / sheetFrames;

        Graphics::DrawImageUV(x, y, size, size, texPaints, u0, 0.0f, u1, 1.0f);
    }

    void DrawPaintRow(
        const ComPtr<ID3D11ShaderResourceView>& texPaints,
        int world,
        bool star1,
        bool star2,
        bool star3,
        float x,
        float y,
        float size,
        float gap)
    {
        const bool collected[3] = { star1, star2, star3 };

        for (int i = 0; i < 3; i++)
        {
            DrawPaint(texPaints, world, collected[i],
                x + i * (size + gap), y, size);
        }
    }

    void DrawGate(
        const ComPtr<ID3D11ShaderResourceView>& texGates,
        int world,
        bool dark,
        float x,
        float y,
        float size)
    {
        if (texGates.Get() == nullptr)
        {
            return;
        }

        // 世界 → シートの何枚目か（赤・青・黄・緑・紫・オレンジ・虹）
        static const int worldFrame[7] = { 0, 1, 2, 5, 3, 4, 7 };
        const int sheetFrames = 8;

        int frame = 6;  // 6枚目は黒い扉
        if (!dark)
        {
            const int w = (world >= 0 && world < 7) ? world : 0;
            frame = worldFrame[w];
        }

        const float u0 = static_cast<float>(frame) / sheetFrames;
        const float u1 = static_cast<float>(frame + 1) / sheetFrames;

        Graphics::DrawImageUV(x, y, size, size, texGates, u0, 0.0f, u1, 1.0f);
    }

    void DrawLock(
        const ComPtr<ID3D11ShaderResourceView>& texLock,
        int frame,
        float x,
        float y,
        float size)
    {
        if (texLock.Get() == nullptr)
        {
            return;
        }

        const int sheetFrames = 2;
        const int f = (frame >= 0 && frame < sheetFrames) ? frame : 0;

        const float u0 = static_cast<float>(f) / sheetFrames;
        const float u1 = static_cast<float>(f + 1) / sheetFrames;

        Graphics::DrawImageUV(x, y, size, size, texLock, u0, 0.0f, u1, 1.0f);
    }

    void DrawRainbowGate(
        const ComPtr<ID3D11ShaderResourceView>& texGates,
        const ComPtr<ID3D11ShaderResourceView>& texParts,
        const bool cleared[6],
        float x,
        float y,
        float size)
    {
        int count = 0;
        for (int w = 0; w < 6; w++)
        {
            if (cleared[w])
            {
                count++;
            }
        }

        // 全部そろったら、完成した虹の扉
        if (count == 6)
        {
            DrawGate(texGates, 6, false, x, y, size);
            return;
        }

        // 黒い扉の上に、世界の順に、色の部品を重ねる
        DrawGate(texGates, 6, true, x, y, size);

        if (texParts.Get() == nullptr)
        {
            return;
        }

        for (int w = 0; w < 6; w++)
        {
            if (!cleared[w])
            {
                continue;
            }

            const float u0 = static_cast<float>(w) / 6.0f;
            const float u1 = static_cast<float>(w + 1) / 6.0f;

            Graphics::DrawImageUV(x, y, size, size, texParts, u0, 0.0f, u1, 1.0f);
        }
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

        
         // スター1：絵具の画像
        if (!starCollected)
        {
            const StageGrid::Rect star = stage.GetStar();

            const float starX = ScreenX(view, stage.ToWorldX(star.x));
            const float starY = ScreenY(view, stage.ToWorldY(star.y));
            const float starW = stage.ToWorldSize(star.width) * s;
            const float starH = stage.ToWorldSize(star.height) * s;

            if (view.texPaints.Get() != nullptr)
            {
                // 17pxの整数倍にして、スターの枠の中央に置く
                const float worldW = stage.ToWorldSize(star.width);
                const float worldH = stage.ToWorldSize(star.height);
                const float worldSide = (worldW < worldH) ? worldW : worldH;

                const int k = static_cast<int>(worldSide / 17.0f);
                const float drawSide =
                    ((k >= 1) ? 17.0f * k : worldSide) * s;

                DrawPaint(
                    view.texPaints,
                    view.world,
                    true,
                    starX + (starW - drawSide) * 0.5f,
                    starY + (starH - drawSide) * 0.5f,
                    drawSide);
            }
            else
            {
                Graphics::DrawImage(
                    starX, starY, starW, starH,
                    texWhite,
                    Color::Yellow);
            }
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