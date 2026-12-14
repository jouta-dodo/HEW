#include "PlacementSimulator.h"
#include "PlacementSimulator.h"
#include "GimmickInformation.h"
#include <iostream>
#include <cmath>

PlacementSimulator::PlacementSimulator()
    : focusedBlockIndex(-1),
      heldBlockIndex(-1),
      sourceFocusIndex(0),
      focusIsSource(true)
{
    // テスト用ブロックは作らず、stage1.csvの6個の3×3ブロックを使用する。
    //固定ギミックと壁マップを初期化
    GimmickInfomation gimmickData;
    gimmickData.StageGimmickData(1);

    // 固定ギミック・壁の配置のエリア
    for (int x = 0;x < GRID_WIDTH;x++)
    {
        for (int y = 0;y < GRID_HEIGHT;y++)
        {
            switch (gimmickData.GetGimmickInfo(x, y))
            {
            case GimmickInfomation::GimmickType::none:
                stageFixedGimmickMap[x][y] = FrameworkColor::None;
                stageWallMap[x][y] = false;
                break;
            case GimmickInfomation::GimmickType::red:
                stageFixedGimmickMap[x][y] = FrameworkColor::Red;
                stageWallMap[x][y] = false;
                break;
            case GimmickInfomation::GimmickType::blue:
                stageFixedGimmickMap[x][y] = FrameworkColor::Blue;
                stageWallMap[x][y] = false;
                break;
            case GimmickInfomation::GimmickType::yellow:
                stageFixedGimmickMap[x][y] = FrameworkColor::Yellow;
                stageWallMap[x][y] = false;
                break;
            case GimmickInfomation::GimmickType::wall:
                stageFixedGimmickMap[x][y] = FrameworkColor::None;
                stageWallMap[x][y] = true;
                break;
            default:
                stageFixedGimmickMap[x][y] = FrameworkColor::None;
                stageWallMap[x][y] = false;
                break;
            }
        }
    }

    CSVLoad csvData;
    csvData.LoadBlockCSV("assets/stage1.csv");

    for (int sourceIndex = 0; sourceIndex < 6; sourceIndex++)
    {
        PlacedBlock sourceBlock{};
        sourceBlock.id = sourceIndex + 1;
        sourceBlock.x = 0;
        sourceBlock.y = 0;
        sourceBlock.sourceIndex = sourceIndex;
        sourceBlock.isPlaced = false;

        int startX = (sourceIndex % 3) * 4;
        int startY = (sourceIndex / 3) * 4;
        FrameworkColor sourceColor = FrameworkColor::None;

        for (int y = 0; y < 3; y++)
        {
            for (int x = 0; x < 3; x++)
            {
                int value = csvData.GetBlockData(startY + y, startX + x);
                sourceBlock.shape[y][x] = (value != 0) ? 1 : 0;

                if (sourceColor == FrameworkColor::None)
                {
                    if (value == 1) sourceColor = FrameworkColor::Red;
                    else if (value == 2) sourceColor = FrameworkColor::Blue;
                    else if (value == 3) sourceColor = FrameworkColor::Yellow;
                }

            }
        }

        sourceBlock.blockColor = sourceColor;
        sourceBlocks.push_back(sourceBlock);
        sourceAvailable.push_back(true);
    }
}

bool PlacementSimulator::ReturnHeldBlockToSource()
{
    if (heldBlockIndex < 0 ||
        heldBlockIndex >= static_cast<int>(blocks.size()))
    {
        return false;
    }

    const int returnedSourceIndex =
        blocks[heldBlockIndex].sourceIndex;

    if (returnedSourceIndex < 0 || returnedSourceIndex >= 6)
    {
        return false;
    }

    blocks.erase(blocks.begin() + heldBlockIndex);
    sourceAvailable[returnedSourceIndex] = true;
    sourceFocusIndex = returnedSourceIndex;
    focusedBlockIndex = -1;
    heldBlockIndex = -1;
    focusIsSource = true;
    select = SelectPhase::lowerSelect;
    return true;
}

void PlacementSimulator::MoveSelection(int dx, int dy)
{
    int currentX = 0;
    int currentY = 0;
    int uppernextIndex = -1;
    int lowernextIndex = -1;
    bool nextIsSource = false;
    double minDistance = 9999.0;

    switch (select)
    {
    case SelectPhase::lowerSelect:

        currentX = (sourceFocusIndex % 3) * 4 + 1;
        currentY = 4 + (sourceFocusIndex / 3) * 4 + 1;

        for (size_t i = 0; i < sourceBlocks.size(); i++)
        {
            //if (!sourceAvailable[i]) continue;

            int candidateX = static_cast<int>(i % 3) * 4 + 1;
            int candidateY = 4 + static_cast<int>(i / 3) * 4 + 1;
            int diffX = candidateX - currentX;
            int diffY = candidateY - currentY;

            if ((dx != 0 && diffX * dx <= 0) ||
                (dy != 0 && diffY * dy <= 0))
            {
                continue;
            }

            double distance = std::abs(diffX) + std::abs(diffY);
            if (distance < minDistance)
            {
                minDistance = distance;
                lowernextIndex = static_cast<int>(i);
                nextIsSource = true;
            }
        }

        if (lowernextIndex == -1)
        {
            if (dy == -1 && !blocks.empty())
            {
                select = SelectPhase::upperSelect;
                focusIsSource = false;
                focusedBlockIndex = 0;
            }
            if (dx == -1)
            {
                select = SelectPhase::buttonSelect;
                focusIsSource = false;
                SelectedOption = 2;
            }
            return;
        }

        sourceFocusIndex = lowernextIndex;
        focusIsSource = true;
        break;

    case SelectPhase::upperSelect:
        if (blocks.empty())
        {
            return;
        }

        if (focusedBlockIndex < 0 ||
            focusedBlockIndex >= static_cast<int>(blocks.size()))
        {
            focusedBlockIndex = 0;
        }

        currentX = blocks[focusedBlockIndex].x + 1;
        currentY = blocks[focusedBlockIndex].y + 1;

        for (size_t i = 0; i < blocks.size(); i++)
        {
            int candidateX = blocks[i].x + 1;
            int candidateY = blocks[i].y + 1;
            int diffX = candidateX - currentX;
            int diffY = candidateY - currentY;

            if ((dx != 0 && diffX * dx <= 0) ||
                (dy != 0 && diffY * dy <= 0))
            {
                continue;
            }

            double distance = std::abs(diffX) + std::abs(diffY);
            if (distance < minDistance)
            {
                minDistance = distance;
                uppernextIndex = static_cast<int>(i);
                nextIsSource = false;
            }
        }

        if (uppernextIndex == -1)
        {
            if (dy == 1 && !sourceBlocks.empty())
            {
                select = SelectPhase::lowerSelect;
                focusIsSource = true;
                //下のどの部分に行くかを決める
                for (int i = 0;i < blocks.size();i++)
                {
                    if (blocks[i].x == 0 || blocks[i].x == 1)
                    {
                        sourceFocusIndex = 0;
                    }
                    else if (blocks[i].x == 2)
                    {
                        sourceFocusIndex = 1;
                    }
                    else
                    {
                        sourceFocusIndex = 2;
                    }
                }
            }
            return;
        }

        focusedBlockIndex = uppernextIndex;
        focusIsSource = false;

        break;
    case SelectPhase::buttonSelect:
        if (dx == 1 && SelectedOption == 2)
        {
            select = SelectPhase::lowerSelect;
            for (int i = 0;i < sourceBlocks.size();i++)
            {
                if (IsSourceBlockAvailable(i))
                {
                    sourceFocusIndex = i;
                    break;
                }
            }
            focusIsSource = true;
            break;
        }
        if (dx == 1)
        {
            SelectedOption = (SelectedOption + 1) % 3;
        }
        else if (dx == -1)
        {
            SelectedOption = (SelectedOption + 2) % 3;
        }

        //エンターを押されたときにtypeの値を変更する
        if (isPressedEnter)
        {
            switch (SelectedOption)
            {
            case 0:
                type = SelectedButtonType::StageSelect;
                break;
            case 1:
                type = SelectedButtonType::Action;
                break;
            case 2:
                type = SelectedButtonType::Reset;
                select = SelectPhase::lowerSelect;
                break;
            default:
                type = SelectedButtonType::none;
                break;
            }
        }
        break;
    default:
        break;
    }
}

//置く瞬間の重なりチェック3×3の「1」の部分だけで判定
bool PlacementSimulator::CheckCollision(int blockIndex, int testX, int testY) const
{
    const auto& target = blocks[blockIndex];

    for (int ly = 0; ly < 3; ly++)
    {
        for (int lx = 0; lx < 3; lx++)
        {
            if (target.shape[ly][lx] == 0) continue; //0の場所は当たり判定なし

            int gx = testX + lx;
            int gy = testY + ly;

            // 1. 壁との衝突チェック
            if (gx >= 0 && gx < GRID_WIDTH && gy >= 0 && gy < GRID_HEIGHT)
            {
                if (stageWallMap[gx][gy]) return true;
            }

            //他のブロックとの衝突チェック
            for (size_t i = 0; i < blocks.size(); i++)
            {
                if ((int)i == blockIndex) continue;
                const auto& other = blocks[i];

                for (int oly = 0; oly < 3; oly++)
                {
                    for (int olx = 0; olx < 3; olx++)
                    {
                        if (other.shape[oly][olx] == 0) continue;

                        int ogx = other.x + olx;
                        int ogy = other.y + oly;
                        if (gx == ogx && gy == ogy) return true;
                    }
                }
            }
        }
    }
    return false;
}

void PlacementSimulator::MoveFocus(int dx, int dy)
{
    if (heldBlockIndex != -1) return;

    double minDist = 999.0;
    int nextIndex = focusedBlockIndex;

    for (size_t i = 0; i < blocks.size(); i++)
    {
        if ((int)i == focusedBlockIndex) continue;

        int diffX = blocks[i].x - blocks[focusedBlockIndex].x;
        int diffY = blocks[i].y - blocks[focusedBlockIndex].y;

        if (dx != 0 && diffX * dx > 0) {
            double dist = std::abs(diffX) + std::abs(diffY);
            if (dist < minDist) { minDist = dist; nextIndex = i; }
        }
        else if (dy != 0 && diffY * dy > 0) {
            double dist = std::abs(diffX) + std::abs(diffY);
            if (dist < minDist) { minDist = dist; nextIndex = i; }
        }
    }
    focusedBlockIndex = nextIndex;
}

void PlacementSimulator::ToggleGrab()
{
    if (heldBlockIndex == -1)
    {
        if (focusIsSource)
        {
            select = SelectPhase::upperSelect;
            if (!sourceAvailable[sourceFocusIndex])
            {
                for (int index = 0;index < blocks.size();index++)
                {
                    if (sourceFocusIndex == blocks[index].sourceIndex)
                    {
                        focusedBlockIndex = index;
                        heldBlockIndex = index;
                        focusIsSource = false;
                        blocks[index].isPlaced = false;
                        break;
                    }
                }
            }
            else
            {
                // 右下のCSVブロックを右上へ取得する。
                if (sourceBlocks.empty() ||
                    sourceFocusIndex < 0 ||
                    sourceFocusIndex >= static_cast<int>(sourceBlocks.size()) ||
                    !sourceAvailable[sourceFocusIndex])
                {
                    return;
                }

                PlacedBlock selectedBlock = sourceBlocks[sourceFocusIndex];
                selectedBlock.id = static_cast<int>(blocks.size()) + 1;
                selectedBlock.x = 0;
                selectedBlock.y = 0;
                selectedBlock.isPlaced = false;
                blocks.push_back(selectedBlock);
                sourceAvailable[sourceFocusIndex] = false;
                focusedBlockIndex = static_cast<int>(blocks.size()) - 1;
                focusIsSource = false;
                heldBlockIndex = focusedBlockIndex;
            }
        }
        else if (focusedBlockIndex >= 0 &&
            focusedBlockIndex < static_cast<int>(blocks.size()))
        {
            heldBlockIndex = focusedBlockIndex;
        }
    }
    else {
        // 右上で移動中のブロックをSpaceで配置確定する。
        if (!CheckCollision(heldBlockIndex, blocks[heldBlockIndex].x, blocks[heldBlockIndex].y))
        {
            blocks[heldBlockIndex].isPlaced = true;
            heldBlockIndex = -1;
        }
        else
        {
            std::cout << "\n壁または他のブロックと重なっているため置けません！\n";
        }
    }
}

void PlacementSimulator::MoveHeldBlock(int dx, int dy) {
    if (heldBlockIndex == -1) return;

    int nextX = blocks[heldBlockIndex].x + dx;
    int nextY = blocks[heldBlockIndex].y + dy;

    //ブロックの実体 1 が盤面5×3からはみ出さないように制限
    bool outOfBounds = false;
    for (int ly = 0; ly < 3; ly++)
    {
        for (int lx = 0; lx < 3; lx++)
        {
            if (blocks[heldBlockIndex].shape[ly][lx] == 1)
            {
                int gx = nextX + lx;
                int gy = nextY + ly;
                if (gx < 0 || gx >= GRID_WIDTH || gy < 0 || gy >= GRID_HEIGHT)
                {
                    outOfBounds = true;
                }
            }
        }
    }

    if (!outOfBounds)
    {
        blocks[heldBlockIndex].x = nextX;
        blocks[heldBlockIndex].y = nextY;
    }
}

void PlacementSimulator::ResetBlocks()
{
    blocks.clear();
    focusedBlockIndex = -1;
    heldBlockIndex = -1;
    sourceFocusIndex = 0;
    focusIsSource = true;
    inputRepeatCounter = 0;
    for (size_t i = 0; i < sourceAvailable.size(); i++)
    {
        sourceAvailable[i] = true;
    }
}

void PlacementSimulator::DrawGrid() const
{
    char display[GRID_HEIGHT][GRID_WIDTH];

    for (int y = 0; y < GRID_HEIGHT; y++)
    {
        for (int x = 0; x < GRID_WIDTH; x++)
        {
            if (stageWallMap[x][y])
            {
                display[y][x] = '#';
            }
            else if (stageFixedGimmickMap[x][y] == FrameworkColor::Blue)
            {
                display[y][x] = 'g';
            }
            else {
                display[y][x] = '.';
            }
        }
    }

    for (size_t i = 0; i < blocks.size(); i++)
    {
        char symbol = '1' + i;
        for (int ly = 0; ly < 3; ly++)
        {
            for (int lx = 0; lx < 3; lx++)
            {
                if (blocks[i].shape[ly][lx] == 1)
                {
                    int px = blocks[i].x + lx;
                    int py = blocks[i].y + ly;
                    if (px >= 0 && px < GRID_WIDTH && py >= 0 && py < GRID_HEIGHT)
                    {
                        display[py][px] = symbol;
                    }
                }
            }
        }
    }

    std::cout << "\n  パズル配置 (1:赤, 2:黄, #:壁, g:テストで固定は青色に設定 \n";
    for (int y = 0; y < GRID_HEIGHT; y++)
    {
        std::cout << "  ";
        for (int x = 0; x < GRID_WIDTH; x++) { std::cout << display[y][x] << " "; }
        std::cout << "\n";
    }
    std::cout << " \n";

    if (heldBlockIndex != -1) {
        std::cout << " 状態:  ブロック " << (heldBlockIndex + 1) << " を移動中 壁すり抜け可能  \n";
    }
    else {
        std::cout << " 状態: ［ 選択枠: ブロック " << (focusedBlockIndex + 1) << " ］ (決定で掴む)\n";
    }
}

void PlacementSimulator::GetCurrentGridData(BlockCell outGrid[GRID_WIDTH][GRID_HEIGHT]) const
{
    for (int x = 0; x < GRID_WIDTH; x++)
    {
        for (int y = 0; y < GRID_HEIGHT; y++)
        {
            outGrid[x][y] = { FrameworkColor::None, false };
        }
    }

    FrameworkColor blockColorMap[GRID_WIDTH][GRID_HEIGHT] = { FrameworkColor::None };
    bool blockExist[GRID_WIDTH][GRID_HEIGHT] = { false };

    for (size_t i = 0; i < blocks.size(); i++) {
        FrameworkColor bColor = blocks[i].blockColor;
        for (int ly = 0; ly < 3; ly++) {
            for (int lx = 0; lx < 3; lx++) {
                if (blocks[i].shape[ly][lx] == 1) {
                    int px = blocks[i].x + lx;
                    int py = blocks[i].y + ly;
                    if (px >= 0 && px < GRID_WIDTH && py >= 0 && py < GRID_HEIGHT) {
                        blockExist[px][py] = true;
                        blockColorMap[px][py] = bColor;
                    }
                }
            }
        }
    }

    for (int x = 0; x < GRID_WIDTH; x++) {
        for (int y = 0; y < GRID_HEIGHT; y++) {
            if (!blockExist[x][y]) continue;

            outGrid[x][y].hasBlock = true;
            FrameworkColor bCol = blockColorMap[x][y];
            FrameworkColor gCol = stageFixedGimmickMap[x][y];

            if (gCol != FrameworkColor::None) {
                if ((bCol == FrameworkColor::Red && gCol == FrameworkColor::Blue) ||
                    (bCol == FrameworkColor::Blue && gCol == FrameworkColor::Red))
                {
                    outGrid[x][y].color = FrameworkColor::Purple;
                }
                else if ((bCol == FrameworkColor::Red && gCol == FrameworkColor::Yellow) ||
                    (bCol == FrameworkColor::Yellow && gCol == FrameworkColor::Red))
                {
                    outGrid[x][y].color = FrameworkColor::Orange;
                }
                else if ((bCol == FrameworkColor::Blue && gCol == FrameworkColor::Yellow) ||
                    (bCol == FrameworkColor::Yellow && gCol == FrameworkColor::Blue))
                {
                    outGrid[x][y].color = FrameworkColor::Green;
                }
                else
                {
                    outGrid[x][y].color = bCol;
                }
            }
            else
            {
                outGrid[x][y].color = bCol;
            }
        }
    }
}